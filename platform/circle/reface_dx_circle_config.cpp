#include "reface_dx_circle_config.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cctype>

namespace minirefacedx {
namespace platform {
namespace circle {

namespace {
char* trim(char* value)
{
    while (*value && std::isspace(static_cast<unsigned char>(*value)))
        ++value;
    char* end = value + std::strlen(value);
    while (end > value && std::isspace(static_cast<unsigned char>(end[-1])))
        *--end = '\0';
    return value;
}

unsigned number(const char* value, unsigned fallback)
{
    if (value == 0 || *value == '\0')
        return fallback;
    char* end = 0;
    const unsigned long parsed = std::strtoul(value, &end, 0);
    if (end == value || *trim(end) != '\0' || parsed > 0xFFFFFFFFul)
        return fallback;
    return static_cast<unsigned>(parsed);
}

bool booleanValue(const char* value, bool fallback)
{
    return number(value, fallback ? 1u : 0u) != 0;
}

void assignNumber(const char* key, const char* value,
                  const char* wanted, unsigned& target)
{
    if (std::strcmp(key, wanted) == 0)
        target = number(value, target);
}

void assignBool(const char* key, const char* value,
                const char* wanted, bool& target)
{
    if (std::strcmp(key, wanted) == 0)
        target = booleanValue(value, target);
}
}

RefaceDxCircleConfig::RefaceDxCircleConfig()
: display(DisplayType::HD44780),
  lcdEnabled(true), lcdColumns(16), lcdRows(2), lcdI2cAddress(0x27),
  lcdPinEnable(17), lcdPinRegisterSelect(4), lcdPinReadWrite(0),
  lcdPinData4(22), lcdPinData5(23), lcdPinData6(24), lcdPinData7(25),
  ssd1306Address(0), ssd1306Width(128), ssd1306Height(32),
  ssd1306Rotate(false), ssd1306Mirror(false),
  spiBus(0), spiMode(0), spiClockKHz(15000),
  st7789Enabled(false), st7789Data(22), st7789Select(0),
  st7789Reset(23), st7789Backlight(0), st7789Width(240),
  st7789Height(240), st7789Rotation(0), st7789SmallFont(false),
  midiBaudRate(31250),
  panelPrevPin(0), panelNextPin(0), panelBackPin(0),
  panelSelectPin(0), panelHomePin(0), panelProgramPrevPin(0),
  panelProgramNextPin(0), panelEncoderClockPin(0),
  panelEncoderDataPin(0), panelEncoderSwitchPin(0), longPressTimeoutMs(800), encoderEnabled(false)
{
}

bool RefaceDxCircleConfig::load(const char* path)
{
    FILE* file = std::fopen(path, "r");
    if (file == 0)
        return false;

    char line[256];
    bool explicitDisplay = false;
    while (std::fgets(line, sizeof(line), file) != 0)
    {
        char* item = trim(line);
        if (*item == '\0' || *item == '#' || *item == ';')
            continue;
        char* equals = std::strchr(item, '=');
        if (equals == 0)
            continue;
        *equals++ = '\0';
        char* key = trim(item);
        char* value = trim(equals);
        char* comment = std::strpbrk(value, "#;");
        if (comment != 0)
        {
            *comment = '\0';
            value = trim(value);
        }

        if (std::strcmp(key, "Display") == 0)
        {
            explicitDisplay = true;
            if (std::strcmp(value, "HD44780") == 0 ||
                std::strcmp(value, "hd44780") == 0)
                display = DisplayType::HD44780;
            else if (std::strcmp(value, "SSD1306") == 0 ||
                     std::strcmp(value, "ssd1306") == 0)
                display = DisplayType::SSD1306;
            else if (std::strcmp(value, "ST7789") == 0 ||
                     std::strcmp(value, "st7789") == 0)
                display = DisplayType::ST7789;
            else if (std::strcmp(value, "Console") == 0 ||
                     std::strcmp(value, "console") == 0)
                display = DisplayType::Console;
            continue;
        }

        assignBool(key, value, "LCDEnabled", lcdEnabled);
        assignNumber(key, value, "LCDColumns", lcdColumns);
        assignNumber(key, value, "LCDRows", lcdRows);
        assignNumber(key, value, "LCDI2CAddress", lcdI2cAddress);
        assignNumber(key, value, "LCDPinEnable", lcdPinEnable);
        assignNumber(key, value, "LCDPinRegisterSelect", lcdPinRegisterSelect);
        assignNumber(key, value, "LCDPinReadWrite", lcdPinReadWrite);
        assignNumber(key, value, "LCDPinData4", lcdPinData4);
        assignNumber(key, value, "LCDPinData5", lcdPinData5);
        assignNumber(key, value, "LCDPinData6", lcdPinData6);
        assignNumber(key, value, "LCDPinData7", lcdPinData7);

        assignNumber(key, value, "SSD1306LCDI2CAddress", ssd1306Address);
        assignNumber(key, value, "SSD1306LCDWidth", ssd1306Width);
        assignNumber(key, value, "SSD1306LCDHeight", ssd1306Height);
        assignBool(key, value, "SSD1306LCDRotate", ssd1306Rotate);
        assignBool(key, value, "SSD1306LCDMirror", ssd1306Mirror);

        assignNumber(key, value, "SPIBus", spiBus);
        assignNumber(key, value, "SPIMode", spiMode);
        assignNumber(key, value, "SPIClockKHz", spiClockKHz);
        assignBool(key, value, "ST7789Enabled", st7789Enabled);
        assignNumber(key, value, "ST7789Data", st7789Data);
        assignNumber(key, value, "ST7789Select", st7789Select);
        assignNumber(key, value, "ST7789Reset", st7789Reset);
        assignNumber(key, value, "ST7789Backlight", st7789Backlight);
        assignNumber(key, value, "ST7789Width", st7789Width);
        assignNumber(key, value, "ST7789Height", st7789Height);
        assignNumber(key, value, "ST7789Rotation", st7789Rotation);
        assignBool(key, value, "ST7789SmallFont", st7789SmallFont);

        assignNumber(key, value, "MIDIBaudRate", midiBaudRate);
        assignNumber(key, value, "ButtonPinPrev", panelPrevPin);
        assignNumber(key, value, "ButtonPinNext", panelNextPin);
        assignNumber(key, value, "ButtonPinBack", panelBackPin);
        assignNumber(key, value, "ButtonPinSelect", panelSelectPin);
        assignNumber(key, value, "ButtonPinHome", panelHomePin);
        assignNumber(key, value, "ButtonPinPgmUp", panelProgramPrevPin);
        assignNumber(key, value, "ButtonPinPgmDown", panelProgramNextPin);
        assignNumber(key, value, "EncoderPinClock", panelEncoderClockPin);
        assignNumber(key, value, "EncoderPinData", panelEncoderDataPin);
        assignNumber(key, value, "EncoderPinSwitch", panelEncoderSwitchPin);
        assignNumber(key, value, "LongPressTimeout", longPressTimeoutMs);
        assignBool(key, value, "EncoderEnabled", encoderEnabled);
    }
    const bool readOK = !std::ferror(file);
    std::fclose(file);

    // MiniDexed-compatible legacy selection: ST7789Enabled selects the SPI
    // display; otherwise LCDEnabled selects a character/OLED panel. Display=
    // takes precedence and is the recommended explicit selector.
    if (!explicitDisplay)
    {
        if (st7789Enabled)
            display = DisplayType::ST7789;
        else if (ssd1306Address != 0)
            display = DisplayType::SSD1306;
        else if (!lcdEnabled)
            display = DisplayType::Console;
    }

    if (display == DisplayType::SSD1306 && ssd1306Address == 0)
        ssd1306Address = 0x3C;

    // Reject unsafe or unsupported dimensions rather than passing them into
    // Circle drivers with fixed-size framebuffers.
    if (lcdColumns < 8 || lcdColumns > 40) lcdColumns = 16;
    if (lcdRows < 1 || lcdRows > 4) lcdRows = 2;
    if (ssd1306Width != 128) ssd1306Width = 128;
    if (ssd1306Height != 32 && ssd1306Height != 64) ssd1306Height = 32;
    if (longPressTimeoutMs < 100 || longPressTimeoutMs > 10000) longPressTimeoutMs = 800;
    if (lcdI2cAddress > 0x7F) lcdI2cAddress = 0x27;
    if (ssd1306Address > 0x7F) ssd1306Address = 0x3C;
    if (midiBaudRate < 1200 || midiBaudRate > 1000000) midiBaudRate = 31250;
    if (spiBus != 0 && spiBus != 3 && spiBus != 4 && spiBus != 5 && spiBus != 6)
        spiBus = 0;
    if (st7789Select > 1) st7789Select = 0;
    if (st7789Data > 27) st7789Data = 22;
    if (st7789Reset > 27) st7789Reset = 0;
    if (st7789Backlight > 27) st7789Backlight = 0;
    if (lcdPinEnable > 27) lcdPinEnable = 17;
    if (lcdPinRegisterSelect > 27) lcdPinRegisterSelect = 4;
    if (lcdPinReadWrite > 27) lcdPinReadWrite = 0;
    if (lcdPinData4 > 27) lcdPinData4 = 22;
    if (lcdPinData5 > 27) lcdPinData5 = 23;
    if (lcdPinData6 > 27) lcdPinData6 = 24;
    if (lcdPinData7 > 27) lcdPinData7 = 25;
    if (panelPrevPin > 27) panelPrevPin = 0;
    if (panelNextPin > 27) panelNextPin = 0;
    if (panelBackPin > 27) panelBackPin = 0;
    if (panelSelectPin > 27) panelSelectPin = 0;
    if (panelHomePin > 27) panelHomePin = 0;
    if (panelProgramPrevPin > 27) panelProgramPrevPin = 0;
    if (panelProgramNextPin > 27) panelProgramNextPin = 0;
    if (panelEncoderClockPin > 27) panelEncoderClockPin = 0;
    if (panelEncoderDataPin > 27) panelEncoderDataPin = 0;
    if (panelEncoderSwitchPin > 27) panelEncoderSwitchPin = 0;
    if (spiMode > 3) spiMode = 0;
    if (spiClockKHz < 100 || spiClockKHz > 50000) spiClockKHz = 15000;
    if (st7789Width < 80 || st7789Width > 480) st7789Width = 240;
    if (st7789Height < 80 || st7789Height > 480) st7789Height = 240;
    if (st7789Rotation != 0 && st7789Rotation != 90 &&
        st7789Rotation != 180 && st7789Rotation != 270)
        st7789Rotation = 0;
    return readOK;
}

} // namespace circle
} // namespace platform
} // namespace minirefacedx
