#include "kernel.h"

#include <circle/devicenameservice.h>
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
  m_MIDIDestination{&m_TxQueue, 0},
  m_DINDestination{&m_TxQueue, 0},
  m_Bridge(minirefacedx::platform::minidexed::enqueueRefaceDxSysEx,
           "/reface/voice"),
  m_PanelDisplay(),
  m_Panel(m_Bridge.runtime(), m_PanelDisplay),
  m_pPanelInput(0),
  m_Sound(&mInterrupt, SAMPLE_RATE, kCircleSoundChunkWords),
  m_DINSerial(0, FALSE, MINIREFACEDX_DIN_UART_DEVICE),
  m_DINMidiInput(m_Bridge, &m_DINDestination),
  m_pMIDIDevice(0),
  m_bSysExActive(false),
  m_bDINReady(false),
  m_LastInputDrops(0),
  m_LastOutputDrops(0),
  m_LastAudioDiagTicks(0),
  m_MaxRenderTimeUs(0),
  m_RenderBudgetMisses(0),
  m_QueueLowEvents(0),
  m_MinQueuedFrames(0xFFFFFFFFu)
{
}

CStdlibApp::TShutdownMode CKernel::Run()
{
    mLogger.Write(GetKernelName(), LogNotice,
                  "MiniRefaceDX Circle audio/MIDI application starting");

    (void) mkdir("/reface", 0777);
    (void) mkdir("/reface/voice", 0777);

    if (!m_Bridge.initialize())
    {
        mLogger.Write(GetKernelName(), LogPanic,
                      "Cannot initialize Reface DX runtime");
        return ShutdownHalt;
    }

    m_Panel.draw();
    m_pPanelInput = new minirefacedx::platform::circle::RefaceDxCircleGPIOInput(
        m_Panel,
        MINIREFACEDX_PANEL_PREV_PIN, MINIREFACEDX_PANEL_NEXT_PIN,
        MINIREFACEDX_PANEL_BACK_PIN, MINIREFACEDX_PANEL_SELECT_PIN,
        MINIREFACEDX_PANEL_HOME_PIN, MINIREFACEDX_PANEL_PROGRAM_PREV_PIN,
        MINIREFACEDX_PANEL_PROGRAM_NEXT_PIN, MINIREFACEDX_PANEL_ENCODER_CLK_PIN,
        MINIREFACEDX_PANEL_ENCODER_DT_PIN, MINIREFACEDX_PANEL_ENCODER_SW_PIN);
    if (!m_pPanelInput->initialize())
    {
        delete m_pPanelInput;
        m_pPanelInput = 0;
        mLogger.Write(GetKernelName(), LogPanic,
                      "Invalid Reface DX panel encoder pin configuration");
        return ShutdownHalt;
    }
    mLogger.Write(GetKernelName(), LogNotice,
                  "Reface DX panel active (stdio display; GPIO pins configurable)");

    m_DINDestination.device = &m_DINSerial;
    m_bDINReady = m_DINSerial.Initialize(
        31250, 8, 1, CSerialDevice::ParityNone);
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
            connectMIDIDevice();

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
    return ShutdownHalt;
}

void CKernel::connectMIDIDevice()
{
    if (m_pMIDIDevice != 0)
        return;

    CDevice* pDevice =
        CDeviceNameService::Get()->GetDevice("umidi1", FALSE);
    if (pDevice == 0)
        return;

    m_pMIDIDevice = static_cast<CUSBMIDIDevice*>(pDevice);
    m_MIDIDestination.device = m_pMIDIDevice;
    m_pMIDIDevice->RegisterRemovedHandler(USBDeviceRemovedHandler, this);
    m_pMIDIDevice->RegisterPacketHandler(MIDIPacketHandler, this);

    mLogger.Write(GetKernelName(), LogNotice,
                  "USB MIDI device connected");
}

void CKernel::MIDIPacketHandler(unsigned cable, u8* packet, unsigned length,
                                unsigned device, void* context)
{
    (void) device;
    CKernel* self = static_cast<CKernel*>(context);
    if (self != 0)
        self->handleMIDIPacket(cable, packet, length);
}

void CKernel::USBDeviceRemovedHandler(CDevice* device, void* context)
{
    CKernel* self = static_cast<CKernel*>(context);
    if (self != 0 && self->m_pMIDIDevice == device)
    {
        self->m_pMIDIDevice = 0;
        self->m_MIDIDestination.device = 0;
        self->m_bSysExActive = false;
        self->mLogger.Write(self->GetKernelName(), LogNotice,
                            "USB MIDI device disconnected");
    }
}

void CKernel::handleMIDIPacket(unsigned cable, const u8* packet,
                               unsigned length)
{
    if (packet == 0 || length == 0 || length > 3)
        return;

    const uint32_t nowMs = CTimer::GetClockTicks() / 1000u;
    const bool startsSysEx = packet[0] == 0xF0;
    if (m_bSysExActive || startsSysEx)
    {
        (void) m_Bridge.onMidiStreamBytes(
            packet, length, &m_MIDIDestination, cable, nowMs);

        for (unsigned i = 0; i < length; ++i)
        {
            if (packet[i] == 0xF0)
                m_bSysExActive = true;
            else if (packet[i] == 0xF7)
                m_bSysExActive = false;
        }
        return;
    }

    if (packet[0] >= 0xF8)
    {
        (void) m_Bridge.onRealtimeByte(packet[0], nowMs);
        return;
    }

    if (packet[0] >= 0x80 && packet[0] < 0xF0 && length >= 2)
    {
        (void) m_Bridge.onMidiMessage(
            packet[0], packet[1], length >= 3 ? packet[2] : 0, nowMs);
    }
}

void CKernel::drainSysExOutput()
{
    uint8_t bytes[RefaceDxSysExTxQueue::kMaxMessageBytes];
    void* device = 0;
    unsigned cable = 0;
    size_t length = 0;

    while (m_TxQueue.dequeue(device, cable, bytes, sizeof(bytes), length))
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
        else if (device == m_pMIDIDevice)
        {
            CUSBMIDIDevice* midiDevice = static_cast<CUSBMIDIDevice*>(device);
            if (!midiDevice->SendPlainMIDI(cable, bytes,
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
