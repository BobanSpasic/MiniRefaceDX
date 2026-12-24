/*
 * MiniRefaceDX hardware configuration.
 *
 * Reads minirefacedx.ini using MiniDexed's key=value property convention.
 * Unknown keys are ignored so configuration files remain forward compatible.
 */
#ifndef MINIREFACEDX_CIRCLE_CONFIG_H
#define MINIREFACEDX_CIRCLE_CONFIG_H

#include <cstdint>

namespace minirefacedx {
namespace platform {
namespace circle {

enum class DisplayType : uint8_t { Console, HD44780, SSD1306, ST7789 };

struct RefaceDxCircleConfig {
    DisplayType display;
    bool lcdEnabled;
    unsigned lcdColumns, lcdRows;
    unsigned lcdI2cAddress;
    unsigned lcdPinEnable, lcdPinRegisterSelect, lcdPinReadWrite;
    unsigned lcdPinData4, lcdPinData5, lcdPinData6, lcdPinData7;

    unsigned ssd1306Address, ssd1306Width, ssd1306Height;
    bool ssd1306Rotate, ssd1306Mirror;

    unsigned spiBus, spiMode, spiClockKHz;
    bool st7789Enabled;
    unsigned st7789Data, st7789Select, st7789Reset, st7789Backlight;
    unsigned st7789Width, st7789Height, st7789Rotation;
    bool st7789SmallFont;

    unsigned midiBaudRate;
    unsigned panelPrevPin, panelNextPin, panelBackPin, panelSelectPin;
    unsigned panelHomePin, panelProgramPrevPin, panelProgramNextPin;
    unsigned panelEncoderClockPin, panelEncoderDataPin, panelEncoderSwitchPin;
    unsigned longPressTimeoutMs;
    bool encoderEnabled;

    RefaceDxCircleConfig();
    bool load(const char* path = "minirefacedx.ini");
};

} // namespace circle
} // namespace platform
} // namespace minirefacedx

#endif
