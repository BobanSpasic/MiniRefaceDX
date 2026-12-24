#ifndef MINIREFACEDX_CIRCLE_KERNEL_H
#define MINIREFACEDX_CIRCLE_KERNEL_H

#include <cstdint>

#include <circle_stdlib_app.h>
#include <circle/sound/pwmsoundbasedevice.h>
#include <circle/usb/usbmidi.h>
#include <circle/serial.h>

#include "../../src/platform/minidexed/reface_dx_circle_bridge.h"
#include "../../src/platform/minidexed/reface_dx_din_midi_input.h"
#include "../../src/platform/minidexed/reface_dx_sysex_tx_queue.h"

#ifndef MINIREFACEDX_DIN_UART_DEVICE
#define MINIREFACEDX_DIN_UART_DEVICE 0
#endif

class CKernel : public CStdlibAppStdio
{
public:
    CKernel();
    CStdlibApp::TShutdownMode Run();

private:
    static void MIDIPacketHandler(unsigned cable, u8* packet, unsigned length,
                                  unsigned device, void* context);
    static void USBDeviceRemovedHandler(CDevice* device, void* context);

    void handleMIDIPacket(unsigned cable, const u8* packet, unsigned length);
    void connectMIDIDevice();
    void drainSysExOutput();
    void fillAudioQueue();
    void reportAudioTiming();
    void pollDINMidiInput(uint32_t nowMs);

    minirefacedx::platform::minidexed::RefaceDxSysExTxQueue m_TxQueue;
    minirefacedx::platform::minidexed::RefaceDxQueuedSysExDestination m_MIDIDestination;
    minirefacedx::platform::minidexed::RefaceDxQueuedSysExDestination m_DINDestination;
    minirefacedx::platform::minidexed::RefaceDxCircleBridge m_Bridge;
    CPWMSoundBaseDevice m_Sound;
    CSerialDevice m_DINSerial;
    minirefacedx::platform::minidexed::RefaceDxDinMidiInput<minirefacedx::platform::minidexed::RefaceDxCircleBridge> m_DINMidiInput;
    CUSBMIDIDevice* m_pMIDIDevice;
    bool m_bSysExActive;
    bool m_bDINReady;
    uint32_t m_LastInputDrops;
    uint32_t m_LastOutputDrops;
    uint64_t m_LastAudioDiagTicks;
    uint32_t m_MaxRenderTimeUs;
    uint32_t m_RenderBudgetMisses;
    uint32_t m_QueueLowEvents;
    uint32_t m_MinQueuedFrames;
    float m_AudioFloat[2 * DMA_BUFFER_LEN];
    int16_t m_AudioPCM[2 * DMA_BUFFER_LEN];
};

#endif
