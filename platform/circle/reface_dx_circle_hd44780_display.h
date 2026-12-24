/*
 * Circle HD44780 LCD adapter for the Reface DX two-line panel.
 *
 * Uses Circle's CHD44780Device I2C-backpack implementation (PCF8574
 * convention: RS=P0, RW=P1, EN=P2, backlight=P3, D4..D7=P4..P7).
 * The adapter writes exactly 16 padded characters per row.
 */
#ifndef MINIREFACEDX_CIRCLE_HD44780_I2C_DISPLAY_H
#define MINIREFACEDX_CIRCLE_HD44780_I2C_DISPLAY_H

#include "../../src/ui/reface_dx_panel.h"
#include <display/hd44780device.h>
#include "reface_dx_circle_console_display.h"
#include <cstdio>
#include <cstring>

namespace minirefacedx {
namespace platform {
namespace circle {

class RefaceDxCircleHD44780Display : public ui::RefaceDxPanelDisplay {
public:
    explicit RefaceDxCircleHD44780Display(CHD44780Device& device)
        : device_(device), lcdReady_(false), consoleFallback_() {}

    void setLCDReady(bool ready) {
        lcdReady_ = ready;
        if (lcdReady_) {
            // Circle's CCharDevice otherwise scrolls when the last cell of
            // the bottom row is written. Auto-page wraps the cursor without
            // scrolling, preserving all 16 visible characters.
            static const char setup[] = "\\x1Bd+\\x1B[?25l";
            (void) device_.Write(setup, sizeof(setup) - 1);
        }
    }

    void writeLine(unsigned row, const char* text) override {
        if (row > 1 || text == 0)
            return;
        if (!lcdReady_) {
            consoleFallback_.writeLine(row, text);
            return;
        }

        char buffer[24];
        const int prefix = std::snprintf(
            buffer, sizeof(buffer), "\x1B[%u;1H", row + 1);
        if (prefix <= 0 || static_cast<size_t>(prefix) >= sizeof(buffer))
            return;

        size_t used = static_cast<size_t>(prefix);
        size_t count = std::strlen(text);
        if (count > 16)
            count = 16;
        std::memcpy(buffer + used, text, count);
        used += count;
        while (count++ < 16)
            buffer[used++] = ' ';

        (void) device_.Write(buffer, used);
    }

private:
    CHD44780Device& device_;
    bool lcdReady_;
    RefaceDxCircleConsoleDisplay consoleFallback_;
};

} // namespace circle
} // namespace platform
} // namespace minirefacedx

#endif
