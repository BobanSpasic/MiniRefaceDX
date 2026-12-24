#include "../platform/circle/reface_dx_circle_config.h"

#include <cassert>
#include <cstdio>

using minirefacedx::platform::circle::DisplayType;
using minirefacedx::platform::circle::RefaceDxCircleConfig;

static void writeConfig(const char* contents)
{
    FILE* file = std::fopen("reface_dx_circle_test.ini", "w");
    assert(file != 0);
    std::fputs(contents, file);
    std::fclose(file);
}

int main()
{
    RefaceDxCircleConfig defaults;
    assert(defaults.display == DisplayType::HD44780);
    assert(defaults.lcdI2cAddress == 0x27);
    assert(defaults.lcdColumns == 16 && defaults.lcdRows == 2);

    writeConfig(
        "# SSD1306 OLED configuration\n"
        "Display=SSD1306\n"
        "SSD1306LCDI2CAddress=0x3D\n"
        "SSD1306LCDWidth=128\n"
        "SSD1306LCDHeight=64\n"
        "SSD1306LCDRotate=1\n"
        "SSD1306LCDMirror=1\n"
        "ButtonPinBack=5\n"
        "EncoderEnabled=1\n"
        "EncoderPinClock=17\n"
        "EncoderPinData=18\n"
        "EncoderPinSwitch=19\n"
        "LongPressTimeout=1200\n");
    RefaceDxCircleConfig oled;
    assert(oled.load("reface_dx_circle_test.ini"));
    assert(oled.display == DisplayType::SSD1306);
    assert(oled.ssd1306Address == 0x3D);
    assert(oled.ssd1306Width == 128 && oled.ssd1306Height == 64);
    assert(oled.ssd1306Rotate && oled.ssd1306Mirror);
    assert(oled.panelBackPin == 5);
    assert(oled.encoderEnabled);
    assert(oled.panelEncoderClockPin == 17 && oled.panelEncoderDataPin == 18);
    assert(oled.panelEncoderSwitchPin == 19 && oled.longPressTimeoutMs == 1200);

    writeConfig(
        "Display=ST7789\n"
        "SPIBus=4\n"
        "SPIMode=3\n"
        "SPIClockKHz=12000\n"
        "ST7789Data=22\n"
        "ST7789Select=1\n"
        "ST7789Reset=23\n"
        "ST7789Backlight=24\n"
        "ST7789Width=240\n"
        "ST7789Height=320\n"
        "ST7789Rotation=90\n"
        "ST7789SmallFont=1\n"
        "LCDColumns=30\n"
        "LCDRows=4\n");
    RefaceDxCircleConfig tft;
    assert(tft.load("reface_dx_circle_test.ini"));
    assert(tft.display == DisplayType::ST7789);
    assert(tft.spiBus == 4 && tft.spiMode == 3 && tft.spiClockKHz == 12000);
    assert(tft.st7789Data == 22 && tft.st7789Select == 1);
    assert(tft.st7789Width == 240 && tft.st7789Height == 320);
    assert(tft.st7789Rotation == 90 && tft.st7789SmallFont);
    assert(tft.lcdColumns == 30 && tft.lcdRows == 4);

    writeConfig(
        "Display=HD44780\n"
        "LCDI2CAddress=0\n"
        "LCDPinEnable=17\n"
        "LCDPinRegisterSelect=4\n"
        "LCDPinData4=22\n"
        "LCDPinData5=23\n"
        "LCDPinData6=24\n"
        "LCDPinData7=25\n"
        "MIDIBaudRate=31250\n");
    RefaceDxCircleConfig gpio;
    assert(gpio.load("reface_dx_circle_test.ini"));
    assert(gpio.display == DisplayType::HD44780);
    assert(gpio.lcdI2cAddress == 0);
    assert(gpio.lcdPinEnable == 17 && gpio.lcdPinRegisterSelect == 4);
    assert(gpio.lcdPinData4 == 22 && gpio.lcdPinData7 == 25);
    assert(gpio.midiBaudRate == 31250);

    writeConfig(
        "Display=ST7789\n"
        "SPIMode=9\n"
        "SPIBus=99\n"
        "SPIClockKHz=0\n"
        "ST7789Select=3\n"
        "ST7789Data=99\n"
        "LCDI2CAddress=256\n"
        "LCDPinEnable=99\n"
        "ButtonPinSelect=99\n"
        "MIDIBaudRate=1\n"
        "ST7789Width=999\n"
        "ST7789Height=1\n"
        "ST7789Rotation=45\n"
        "LCDRows=99\n");
    RefaceDxCircleConfig invalid;
    assert(invalid.load("reface_dx_circle_test.ini"));
    assert(invalid.display == DisplayType::ST7789);
    assert(invalid.spiMode == 0 && invalid.spiBus == 0);
    assert(invalid.spiClockKHz == 15000 && invalid.st7789Select == 0);
    assert(invalid.st7789Data == 22 && invalid.lcdPinEnable == 17);
    assert(invalid.panelSelectPin == 0);
    assert(invalid.lcdI2cAddress == 0x27 && invalid.midiBaudRate == 31250);
    assert(invalid.st7789Width == 240 && invalid.st7789Height == 240);
    assert(invalid.st7789Rotation == 0);
    assert(invalid.lcdRows == 2);

    // Legacy MiniDexed property sets select the same display without
    // requiring the optional Display= selector.
    writeConfig(
        "LCDEnabled=0\n"
        "SSD1306LCDI2CAddress=0x3D\n");
    RefaceDxCircleConfig legacyOLED;
    assert(legacyOLED.load("reface_dx_circle_test.ini"));
    assert(legacyOLED.display == DisplayType::SSD1306);
    assert(legacyOLED.ssd1306Address == 0x3D);

    writeConfig("ST7789Enabled=1\n");
    RefaceDxCircleConfig legacyTFT;
    assert(legacyTFT.load("reface_dx_circle_test.ini"));
    assert(legacyTFT.display == DisplayType::ST7789);

    writeConfig("LCDEnabled=0\n");
    RefaceDxCircleConfig disabled;
    assert(disabled.load("reface_dx_circle_test.ini"));
    assert(disabled.display == DisplayType::Console);

    std::remove("reface_dx_circle_test.ini");
    return 0;
}
