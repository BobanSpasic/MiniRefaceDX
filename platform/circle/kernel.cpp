#include "kernel.h"

#include <circle/devicenameservice.h>
#include <circle/machineinfo.h>
#include <circle/timer.h>
#include <cmath>
#include <cstdio>
#include <sys/stat.h>

using minirefacedx::platform::minidexed::RefaceDxQueuedSysExDestination;
using minirefacedx::platform::minidexed::RefaceDxSysExTxQueue;

static const unsigned kCircleSoundChunkWords = 256; // 128 stereo frames per DMA buffer
static const unsigned kSoundQueueFrames = 512;       // four DMA buffers of prebuffer

CKernel::CKernel()
: CStdlibAppStdio("MiniRefaceDX"),
  m_TxQueue(),
  m_DINDestination{&m_TxQueue, 0},
  m_Bridge(minirefacedx::platform::minidexed::enqueueRefaceDxSysEx,
           "/reface/voice"),
  m_Config(),
  m_pLCDI2C(0),
  m_pLCDSPI(0),
  m_pLCD(0),
  m_pST7789Display(0),
  m_PanelDisplay(),
  m_Panel(m_Bridge.runtime(), m_PanelDisplay),
  m_pPanelInput(0),
  m_Sound(&mInterrupt, SAMPLE_RATE, kCircleSoundChunkWords),
  m_DINSerial(0, FALSE, MINIREFACEDX_DIN_UART_DEVICE),
  m_DINMidiInput(m_Bridge, &m_DINDestination),
  m_bDINReady(false),
  m_LastInputDrops(0),
  m_LastOutputDrops(0),
  m_LastAudioDiagTicks(0),
  m_MaxRenderTimeUs(0),
  m_RenderBudgetMisses(0),
  m_QueueLowEvents(0),
  m_MinQueuedFrames(0xFFFFFFFFu)
{
    for (unsigned i = 0; i < kUSBMidiPortCount; ++i)
    {
        m_USBPorts[i].owner = this;
        m_USBPorts[i].device = 0;
        m_USBPorts[i].generation = 1;
        m_USBPorts[i].destination.queue = &m_TxQueue;
        m_USBPorts[i].destination.device = 0;
        m_USBPorts[i].destination.generation = m_USBPorts[i].generation;
        m_USBPorts[i].sysexActive = false;
        m_USBPorts[i].sysexOverflow = false;
        m_USBPorts[i].sysexLength = 0;
    }
}

CStdlibApp::TShutdownMode CKernel::Run()
{
    mLogger.Write(GetKernelName(), LogNotice,
                  "MiniRefaceDX Circle audio/MIDI application starting");

    (void) mkdir("/reface", 0777);
    (void) mkdir("/reface/voice", 0777);
    struct stat voiceDirectoryInfo;
    if (stat("/reface/voice", &voiceDirectoryInfo) != 0 ||
        !S_ISDIR(voiceDirectoryInfo.st_mode))
    {
        mLogger.Write(GetKernelName(), LogPanic,
                      "SD storage unavailable: /reface/voice is not a directory");
        return ShutdownHalt;
    }

    if (!m_Config.load())
        mLogger.Write(GetKernelName(), LogWarning,
                      "minirefacedx.ini not found/readable; using built-in defaults");
    const bool displayReady = initializePanelDisplay();
    mLogger.Write(GetKernelName(), displayReady ? LogNotice : LogWarning,
                  "Panel display: %s",
                  displayReady ? "initialized" : "console fallback");

    if (!m_Bridge.initialize())
    {
        mLogger.Write(GetKernelName(), LogPanic,
                      "Cannot initialize Reface DX runtime");
        return ShutdownHalt;
    }

    if (!m_Bridge.runtime().storageReady())
        mLogger.Write(GetKernelName(), LogWarning,
                      "Voice/system storage not writable; edits may not survive reboot");

    m_Panel.draw();
    m_pPanelInput = new minirefacedx::platform::circle::RefaceDxCircleGPIOInput(
        m_Panel,
        m_Config.panelPrevPin, m_Config.panelNextPin,
        m_Config.panelBackPin, m_Config.panelSelectPin,
        m_Config.panelHomePin, m_Config.panelProgramPrevPin,
        m_Config.panelProgramNextPin,
        m_Config.encoderEnabled ? m_Config.panelEncoderClockPin : 0,
        m_Config.encoderEnabled ? m_Config.panelEncoderDataPin : 0,
        m_Config.encoderEnabled ? m_Config.panelEncoderSwitchPin : 0,
        m_Config.longPressTimeoutMs);
    if (!m_pPanelInput->initialize())
    {
        delete m_pPanelInput;
        m_pPanelInput = 0;
        mLogger.Write(GetKernelName(), LogPanic,
                      "Invalid Reface DX panel encoder pin configuration");
        return ShutdownHalt;
    }
    mLogger.Write(GetKernelName(), LogNotice,
                  "Reface DX panel active (HD44780 I2C/console fallback; GPIO pins configurable)");

    m_DINDestination.device = &m_DINSerial;
    m_bDINReady = m_DINSerial.Initialize(
        m_Config.midiBaudRate, 8, 1, CSerialDevice::ParityNone);
    if (m_bDINReady)
        mLogger.Write(GetKernelName(), LogNotice,
                      "DIN MIDI UART active at 31250 baud");
    else
        mLogger.Write(GetKernelName(), LogWarning,
                      "DIN MIDI UART unavailable; USB MIDI remains active");

    if (!m_Sound.AllocateQueueFrames(kSoundQueueFrames))
    {
        mLogger.Write(GetKernelName(), LogPanic,
                      "Cannot allocate Circle audio queue");
        return ShutdownHalt;
    }
    m_Sound.SetWriteFormat(SoundFormatSigned16, 2);

    // Prime the sound queue before starting DMA to avoid an initial underrun.
    fillAudioQueue();
    if (!m_Sound.Start())
    {
        mLogger.Write(GetKernelName(), LogPanic,
                      "Cannot start PWM audio output");
        return ShutdownHalt;
    }

    m_LastAudioDiagTicks = CTimer::GetClockTicks64();
    mLogger.Write(GetKernelName(), LogNotice,
                  "PWM audio active; connect a class-compliant USB MIDI device");

    while (m_Sound.IsActive())
    {
        const boolean bPlugAndPlayUpdated = mUSBHCI.UpdatePlugAndPlay();
        if (bPlugAndPlayUpdated)
            connectMIDIDevices();

        const uint32_t nowUs = CTimer::GetClockTicks();
        if (m_pPanelInput != 0)
            m_pPanelInput->process(nowUs);
        const uint32_t nowMs = nowUs / 1000u;
        pollDINMidiInput(nowMs);
        m_Bridge.processPendingMidi(nowMs);
        drainSysExOutput();
        fillAudioQueue();
        reportAudioTiming();

        const uint32_t inputDrops = m_Bridge.droppedPackets();
        const uint32_t outputDrops = m_TxQueue.droppedMessages();
        if (inputDrops != m_LastInputDrops || outputDrops != m_LastOutputDrops)
        {
            mLogger.Write(GetKernelName(), LogWarning,
                          "MIDI queue drops: input=%u output=%u",
                          inputDrops, outputDrops);
            m_LastInputDrops = inputDrops;
            m_LastOutputDrops = outputDrops;
        }
    }

    m_Sound.Cancel();
    delete m_pPanelInput;
    m_pPanelInput = 0;
    releasePanelDisplay();
    return ShutdownHalt;
}


bool CKernel::initializePanelDisplay()
{
    using minirefacedx::platform::circle::DisplayType;
    unsigned columns = m_Config.lcdColumns;
    unsigned rows = m_Config.lcdRows;
    bool initialized = false;

    if (m_Config.display == DisplayType::Console)
    {
        m_PanelDisplay.setDevice(0);
        m_PanelDisplay.setReady(false);
        return true;
    }

    if (m_Config.display == DisplayType::HD44780)
    {
        if (m_Config.lcdI2cAddress != 0)
        {
            m_pLCDI2C = new CI2CMaster(
                CMachineInfo::Get()->GetDevice(DeviceI2CMaster), FALSE, 0);
            if (m_pLCDI2C != 0 && m_pLCDI2C->Initialize())
            {
                // Circle's HD44780 driver does not report PCF8574 NACKs.
                const uint8_t probe = 0x08;
                if (m_pLCDI2C->Write(
                        static_cast<u8>(m_Config.lcdI2cAddress),
                        &probe, 1) == 1)
                    m_pLCD = new CHD44780Device(
                        m_pLCDI2C, static_cast<u8>(m_Config.lcdI2cAddress),
                        columns, rows);
            }
        }
        else
        {
            m_pLCD = new CHD44780Device(
                columns, rows, m_Config.lcdPinData4,
                m_Config.lcdPinData5, m_Config.lcdPinData6,
                m_Config.lcdPinData7, m_Config.lcdPinEnable,
                m_Config.lcdPinRegisterSelect,
                m_Config.lcdPinReadWrite);
        }
        if (m_pLCD != 0)
            initialized = static_cast<CHD44780Device*>(m_pLCD)->Initialize() != FALSE;
    }
    else if (m_Config.display == DisplayType::SSD1306)
    {
        m_pLCDI2C = new CI2CMaster(
            CMachineInfo::Get()->GetDevice(DeviceI2CMaster), FALSE, 0);
        if (m_pLCDI2C != 0 && m_pLCDI2C->Initialize())
            m_pLCD = new CSSD1306Device(
                m_Config.ssd1306Width, m_Config.ssd1306Height,
                m_pLCDI2C, static_cast<u8>(m_Config.ssd1306Address),
                m_Config.ssd1306Rotate, m_Config.ssd1306Mirror);
        if (m_pLCD != 0)
            initialized = static_cast<CSSD1306Device*>(m_pLCD)->Initialize() != FALSE;
    }
    else if (m_Config.display == DisplayType::ST7789)
    {
        const unsigned charWidth = m_Config.st7789SmallFont ? 8u : 16u;
        const unsigned charHeight = m_Config.st7789SmallFont ? 16u : 32u;
        const bool quarterTurn = m_Config.st7789Rotation == 90 ||
                                 m_Config.st7789Rotation == 270;
        const unsigned effectiveWidth = quarterTurn
            ? m_Config.st7789Height : m_Config.st7789Width;
        const unsigned effectiveHeight = quarterTurn
            ? m_Config.st7789Width : m_Config.st7789Height;
        const unsigned maxColumns = effectiveWidth / charWidth;
        const unsigned maxRows = effectiveHeight / charHeight;
        if (maxColumns != 0 && columns > maxColumns) columns = maxColumns;
        if (maxRows != 0 && rows > maxRows) rows = maxRows;

        m_pLCDSPI = new CSPIMaster(
            m_Config.spiClockKHz * 1000u,
            (m_Config.spiMode >> 1) & 1u, m_Config.spiMode & 1u,
            m_Config.spiBus);
        if (m_pLCDSPI != 0 && m_pLCDSPI->Initialize())
        {
            const unsigned resetPin = m_Config.st7789Reset == 0
                ? CST7789Display::None : m_Config.st7789Reset;
            const unsigned backlightPin = m_Config.st7789Backlight == 0
                ? CST7789Display::None : m_Config.st7789Backlight;
            m_pST7789Display = new CST7789Display(
                m_pLCDSPI, m_Config.st7789Data, resetPin, backlightPin,
                m_Config.st7789Width, m_Config.st7789Height,
                (m_Config.spiMode >> 1) & 1u, m_Config.spiMode & 1u,
                m_Config.spiClockKHz * 1000u, m_Config.st7789Select);
            if (m_pST7789Display != 0)
            {
                m_pST7789Display->SetRotation(m_Config.st7789Rotation);
                if (m_pST7789Display->Initialize())
                {
                    m_pLCD = new CST7789Device(
                        m_pLCDSPI, m_pST7789Display, columns, rows,
                        Font8x16, !m_Config.st7789SmallFont,
                        !m_Config.st7789SmallFont);
                    if (m_pLCD != 0)
                        initialized = static_cast<CST7789Device*>(m_pLCD)->Initialize() != FALSE;
                }
            }
        }
    }

    m_PanelDisplay.setDevice(m_pLCD);
    m_PanelDisplay.setReady(initialized);
    return initialized;
}

void CKernel::releasePanelDisplay()
{
    m_PanelDisplay.setReady(false);
    m_PanelDisplay.setDevice(0);
    delete m_pLCD;
    m_pLCD = 0;
    delete m_pST7789Display;
    m_pST7789Display = 0;
    delete m_pLCDSPI;
    m_pLCDSPI = 0;
    delete m_pLCDI2C;
    m_pLCDI2C = 0;
}

void CKernel::connectMIDIDevices()
{
    // Circle assigns USB MIDI device names umidi1, umidi2, ... . Scan the
    // complete USB MIDI name range and attach every device, not just the
    // first interface. Eight stable slots keep callback contexts and queued
    // SysEx destinations valid for the lifetime of each connection.
    for (unsigned unit = 1; unit <= 16; ++unit)
    {
        char name[16];
        std::snprintf(name, sizeof(name), "umidi%u", unit);
        CDevice* pDevice = CDeviceNameService::Get()->GetDevice(name, FALSE);
        if (pDevice == 0)
            continue;

        CUSBMIDIDevice* midiDevice = static_cast<CUSBMIDIDevice*>(pDevice);
        bool alreadyConnected = false;
        USBMidiPort* freePort = 0;
        for (unsigned i = 0; i < kUSBMidiPortCount; ++i)
        {
            if (m_USBPorts[i].device == midiDevice)
            {
                alreadyConnected = true;
                break;
            }
            if (freePort == 0 && m_USBPorts[i].device == 0)
                freePort = &m_USBPorts[i];
        }
        if (alreadyConnected || freePort == 0)
            continue;

        freePort->device = midiDevice;
        freePort->destination.device = midiDevice;
        freePort->destination.generation = freePort->generation;
        freePort->sysexActive = false;
        freePort->sysexOverflow = false;
        freePort->sysexLength = 0;
        midiDevice->RegisterRemovedHandler(USBDeviceRemovedHandler, freePort);
        midiDevice->RegisterPacketHandler(MIDIPacketHandler, freePort);
        mLogger.Write(GetKernelName(), LogNotice,
                      "USB MIDI device connected: %s", name);
    }
}

void CKernel::MIDIPacketHandler(unsigned cable, u8* packet, unsigned length,
                                unsigned device, void* context)
{
    (void) device;
    USBMidiPort* port = static_cast<USBMidiPort*>(context);
    if (port != 0 && port->owner != 0)
        port->owner->handleMIDIPacket(*port, cable, packet, length);
}

void CKernel::USBDeviceRemovedHandler(CDevice* device, void* context)
{
    USBMidiPort* port = static_cast<USBMidiPort*>(context);
    if (port != 0 && port->owner != 0 && port->device == device)
    {
        CKernel* self = port->owner;
        port->device = 0;
        ++port->generation;
        port->destination.device = 0;
        port->destination.generation = port->generation;
        port->sysexActive = false;
        port->sysexOverflow = false;
        port->sysexLength = 0;
        self->mLogger.Write(self->GetKernelName(), LogNotice,
                            "USB MIDI device disconnected");
    }
}

void CKernel::handleMIDIPacket(USBMidiPort& port, unsigned cable,
                               const u8* packet, unsigned length)
{
    if (packet == 0 || length == 0 || length > 3)
        return;

    const uint32_t nowMs = CTimer::GetClockTicks() / 1000u;
    for (unsigned i = 0; i < length; ++i)
    {
        const uint8_t byte = packet[i];
        // Realtime messages can appear inside SysEx and must not alter its
        // framing. Dispatch them immediately while retaining this port's
        // independent SysEx assembly state.
        if (byte >= 0xF8)
        {
            (void) m_Bridge.onRealtimeByte(byte, nowMs);
            continue;
        }

        if (!port.sysexActive && byte == 0xF0)
        {
            port.sysexActive = true;
            port.sysexOverflow = false;
            port.sysexLength = 1;
            port.sysexBuffer[0] = byte;
            continue;
        }

        if (port.sysexActive)
        {
            if (byte == 0xF7)
            {
                if (!port.sysexOverflow &&
                    port.sysexLength < sizeof(port.sysexBuffer))
                {
                    port.sysexBuffer[port.sysexLength++] = byte;
                    for (size_t offset = 0; offset < port.sysexLength; )
                    {
                        const size_t remaining = port.sysexLength - offset;
                        const size_t chunk = remaining >
                            minirefacedx::platform::minidexed::RefaceDxCircleBridge::kMaxPacketBytes
                            ? minirefacedx::platform::minidexed::RefaceDxCircleBridge::kMaxPacketBytes
                            : remaining;
                        if (!m_Bridge.onMidiStreamBytes(
                                port.sysexBuffer + offset, chunk,
                                &port.destination, cable, nowMs))
                            break;
                        offset += chunk;
                    }
                }
                else
                {
                    mLogger.Write(GetKernelName(), LogWarning,
                                  "USB MIDI SysEx exceeded 4096-byte input limit");
                }
                port.sysexActive = false;
                port.sysexOverflow = false;
                port.sysexLength = 0;
                continue;
            }

            if (byte & 0x80)
            {
                // A non-realtime status inside SysEx is malformed. Abort this
                // port's message; never let it contaminate another transport.
                port.sysexActive = false;
                port.sysexOverflow = false;
                port.sysexLength = 0;
                continue;
            }

            if (!port.sysexOverflow)
            {
                if (port.sysexLength < sizeof(port.sysexBuffer))
                    port.sysexBuffer[port.sysexLength++] = byte;
                else
                    port.sysexOverflow = true;
            }
            continue;
        }

        // USB MIDI event packets normally carry a complete channel message.
        // A status packet may be followed by data bytes in the same packet.
        if (i == 0 && byte >= 0x80 && byte < 0xF0 && length >= 2)
        {
            (void) m_Bridge.onMidiMessage(
                byte, packet[1], length >= 3 ? packet[2] : 0, nowMs);
            break;
        }
    }
}

void CKernel::drainSysExOutput()
{
    uint8_t bytes[RefaceDxSysExTxQueue::kMaxMessageBytes];
    void* device = 0;
    unsigned cable = 0;
    size_t length = 0;
    uint32_t generation = 0;

    while (m_TxQueue.dequeue(device, cable, bytes, sizeof(bytes), length, generation))
    {
        if (device == 0 || length == 0)
            continue;

        if (device == &m_DINSerial)
        {
            const int written = m_DINSerial.Write(bytes, length);
            if (written != static_cast<int>(length))
                mLogger.Write(GetKernelName(), LogWarning,
                              "DIN MIDI SysEx transmit failed");
        }
        else
        {
            CUSBMIDIDevice* midiDevice = 0;
            for (unsigned i = 0; i < kUSBMidiPortCount; ++i)
            {
                if (m_USBPorts[i].device == device &&
                    m_USBPorts[i].generation == generation)
                {
                    midiDevice = m_USBPorts[i].device;
                    break;
                }
            }
            // A device may have been unplugged after its reply was queued.
            // Never send an old reply to a different device that reuses a slot.
            if (midiDevice != 0 &&
                !midiDevice->SendPlainMIDI(cable, bytes,
                                           static_cast<unsigned>(length)))
            {
                mLogger.Write(GetKernelName(), LogWarning,
                              "USB MIDI SysEx transmit failed");
            }
        }
    }
}

void CKernel::fillAudioQueue()
{
    const unsigned queueSize = m_Sound.GetQueueSizeFrames();
    if (queueSize < DMA_BUFFER_LEN)
        return;

    while (m_Sound.GetQueueFramesAvail() + DMA_BUFFER_LEN <= queueSize)
    {
        const unsigned renderStart = CTimer::GetClockTicks();
        const minirefacedx::rdx::EngineStatus status =
            m_Bridge.renderStereo(m_AudioFloat, DMA_BUFFER_LEN);
        const unsigned renderTimeUs = CTimer::GetClockTicks() - renderStart;
        const unsigned renderBudgetUs =
            (DMA_BUFFER_LEN * 1000000u + SAMPLE_RATE - 1u) / SAMPLE_RATE;
        if (renderTimeUs > m_MaxRenderTimeUs)
            m_MaxRenderTimeUs = renderTimeUs;
        if (renderTimeUs > renderBudgetUs)
            ++m_RenderBudgetMisses;
        if (status != minirefacedx::rdx::EngineStatus::Ok)
            return;

        if (m_Sound.IsActive())
        {
            const unsigned queuedFrames =
                queueSize - m_Sound.GetQueueFramesAvail();
            if (queuedFrames < m_MinQueuedFrames)
                m_MinQueuedFrames = queuedFrames;
            if (queuedFrames < DMA_BUFFER_LEN)
                ++m_QueueLowEvents;
        }

        for (unsigned i = 0; i < 2 * DMA_BUFFER_LEN; ++i)
        {
            float sample = m_AudioFloat[i];
            if (!std::isfinite(sample)) sample = 0.0f;
            if (sample > 1.0f) sample = 1.0f;
            if (sample < -1.0f) sample = -1.0f;
            m_AudioPCM[i] = static_cast<int16_t>(sample * 32767.0f);
        }

        const int written = m_Sound.Write(
            m_AudioPCM, sizeof(m_AudioPCM));
        if (written != static_cast<int>(sizeof(m_AudioPCM)))
            return;
    }
}

void CKernel::reportAudioTiming()
{
    const uint64_t now = CTimer::GetClockTicks64();
    if (now - m_LastAudioDiagTicks < 5000000u)
        return;

    const unsigned renderBudgetUs =
        (DMA_BUFFER_LEN * 1000000u + SAMPLE_RATE - 1u) / SAMPLE_RATE;
    const unsigned minQueued = m_MinQueuedFrames == 0xFFFFFFFFu
        ? 0u : m_MinQueuedFrames;
    mLogger.Write(GetKernelName(), LogNotice,
                  "Audio timing: max render=%u us budget=%u us, "
                  "over-budget=%u, low-queue=%u, min-queued=%u frames",
                  m_MaxRenderTimeUs, renderBudgetUs, m_RenderBudgetMisses,
                  m_QueueLowEvents, minQueued);

    m_LastAudioDiagTicks = now;
    m_MaxRenderTimeUs = 0;
    m_RenderBudgetMisses = 0;
    m_QueueLowEvents = 0;
    m_MinQueuedFrames = 0xFFFFFFFFu;
}

void CKernel::pollDINMidiInput(uint32_t nowMs)
{
    if (!m_bDINReady)
        return;

    u8 bytes[64];
    for (;;)
    {
        const int count = m_DINSerial.Read(bytes, sizeof(bytes));
        if (count <= 0)
        {
            if (count < 0)
                mLogger.Write(GetKernelName(), LogWarning,
                              "DIN MIDI UART receive error: %d", count);
            return;
        }

        for (int i = 0; i < count; ++i)
            (void) m_DINMidiInput.feedByte(bytes[i], nowMs);

        if (count < static_cast<int>(sizeof(bytes)))
            return;
    }
}
