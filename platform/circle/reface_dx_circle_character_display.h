/*
 * Circle character-device adapter shared by HD44780, SSD1306 and ST7789.
 */
#ifndef MINIREFACEDX_CIRCLE_CHARACTER_DISPLAY_H
#define MINIREFACEDX_CIRCLE_CHARACTER_DISPLAY_H

#include "../../src/ui/reface_dx_panel.h"
#include <display/chardevice.h>
#include "reface_dx_circle_console_display.h"
#include <cstdio>
#include <cstring>

namespace minirefacedx {
namespace platform {
namespace circle {

class RefaceDxCircleCharacterDisplay : public ui::RefaceDxPanelDisplay {
public:
    RefaceDxCircleCharacterDisplay()
        : device_(0), ready_(false), consoleFallback_() {}

    void setDevice(CCharDevice* device) { device_ = device; }

    void setReady(bool ready) {
        ready_ = ready;
        if (ready_ && device_ != 0) {
            static const char setup[] = "\033d+\033[?25l";
            (void) device_->Write(setup, sizeof(setup) - 1);
        }
    }

    void writeLine(unsigned row, const char* text) override {
        if (row > 1 || text == 0)
            return;
        if (!ready_ || device_ == 0) {
            consoleFallback_.writeLine(row, text);
            return;
        }

        char buffer[CHAR_MAX_COLUMNS + 16];
        const int prefix = std::snprintf(
            buffer, sizeof(buffer), "\x1B[%u;1H", row + 1);
        if (prefix <= 0 || static_cast<size_t>(prefix) >= sizeof(buffer))
            return;

        size_t used = static_cast<size_t>(prefix);
        size_t count = std::strlen(text);
        if (count > device_->GetColumns())
            count = device_->GetColumns();
        std::memcpy(buffer + used, text, count);
        used += count;
        while (count++ < device_->GetColumns() && used < sizeof(buffer))
            buffer[used++] = ' ';
        (void) device_->Write(buffer, used);
    }

private:
    CCharDevice* device_;
    bool ready_;
    RefaceDxCircleConsoleDisplay consoleFallback_;
};

} // namespace circle
} // namespace platform
} // namespace minirefacedx

#endif
