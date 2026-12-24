#ifndef MINIREFACEDX_CIRCLE_KERNEL_H
#define MINIREFACEDX_CIRCLE_KERNEL_H

#include <cstddef>
#include <cstdint>

#include <circle_stdlib_app.h>
#include <circle/sound/pwmsoundbasedevice.h>
#include <circle/usb/usbmidi.h>
#include <circle/serial.h>
#include <circle/i2cmaster.h>
#include <circle/spimaster.h>
#include <circle/font.h>
#include <display/chardevice.h>
#include <display/hd44780device.h>
#include <display/ssd1306device.h>
#include <display/st7789device.h>
#include <display/st7789display.h>

#include "reface_dx_circle_config.h"
#include "reface_dx_circle_character_display.h"
#include "reface_dx_circle_gpio_input.h"
#include "../../src/ui/reface_dx_panel.h"

#include "../../src/platform/minidexed/reface_dx_circle_bridge.h"
#include "../../src/platform/minidexed/reface_dx_din_midi_input.h"
#include "../../src/platform/minidexed/reface_dx_sysex_tx_queue.h"


#ifndef MINIREFACEDX_DIN_UART_DEVICE
#define MINIREFACEDX_DIN_UART_DEVICE 0
#endif
#ifndef MINIREFACEDX_PANEL_PREV_PIN
#define MINIREFACEDX_PANEL_PREV_PIN 0
#endif
#ifndef MINIREFACEDX_PANEL_NEXT_PIN
#define MINIREFACEDX_PANEL_NEXT_PIN 0
#endif
#ifndef MINIREFACEDX_PANEL_BACK_PIN
#define MINIREFACEDX_PANEL_BACK_PIN 0
#endif
#ifndef MINIREFACEDX_PANEL_SELECT_PIN
#define MINIREFACEDX_PANEL_SELECT_PIN 0
#endif
#ifndef MINIREFACEDX_PANEL_HOME_PIN
#define MINIREFACEDX_PANEL_HOME_PIN 0
#endif
#ifndef MINIREFACEDX_PANEL_PROGRAM_PREV_PIN
#define MINIREFACEDX_PANEL_PROGRAM_PREV_PIN 0
#endif
#ifndef MINIREFACEDX_PANEL_PROGRAM_NEXT_PIN
#define MINIREFACEDX_PANEL_PROGRAM_NEXT_PIN 0
#endif
#ifndef MINIREFACEDX_PANEL_ENCODER_CLK_PIN
#define MINIREFACEDX_PANEL_ENCODER_CLK_PIN 0
#endif
#ifndef MINIREFACEDX_PANEL_ENCODER_DT_PIN
#define MINIREFACEDX_PANEL_ENCODER_DT_PIN 0
#endif
#ifndef MINIREFACEDX_PANEL_ENCODER_SW_PIN
#define MINIREFACEDX_PANEL_ENCODER_SW_PIN 0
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

    static const unsigned kUSBMidiPortCount = 8;
    struct USBMidiPort
    {
        CKernel* owner;
        CUSBMIDIDevice* device;
        uint32_t generation;
        minirefacedx::platform::minidexed::RefaceDxQueuedSysExDestination destination;
        bool sysexActive;
        bool sysexOverflow;
        size_t sysexLength;
        uint8_t sysexBuffer[4096];
    };

    void handleMIDIPacket(USBMidiPort& port, unsigned cable,
                          const u8* packet, unsigned length);
    void connectMIDIDevices();
    void drainSysExOutput();
    void fillAudioQueue();
    void reportAudioTiming();
    void pollDINMidiInput(uint32_t nowMs);
    bool initializePanelDisplay();
    void releasePanelDisplay();

    minirefacedx::platform::minidexed::RefaceDxSysExTxQueue m_TxQueue;
    minirefacedx::platform::minidexed::RefaceDxQueuedSysExDestination m_DINDestination;
    minirefacedx::platform::minidexed::RefaceDxCircleBridge m_Bridge;
    minirefacedx::platform::circle::RefaceDxCircleConfig m_Config;
    CI2CMaster* m_pLCDI2C;
    CSPIMaster* m_pLCDSPI;
    CCharDevice* m_pLCD;
    CST7789Display* m_pST7789Display;
    minirefacedx::platform::circle::RefaceDxCircleCharacterDisplay m_PanelDisplay;
    minirefacedx::ui::RefaceDxPanel m_Panel;
    minirefacedx::platform::circle::RefaceDxCircleGPIOInput* m_pPanelInput;
    CPWMSoundBaseDevice m_Sound;
    CSerialDevice m_DINSerial;
    minirefacedx::platform::minidexed::RefaceDxDinMidiInput<minirefacedx::platform::minidexed::RefaceDxCircleBridge> m_DINMidiInput;
    USBMidiPort m_USBPorts[kUSBMidiPortCount];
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
