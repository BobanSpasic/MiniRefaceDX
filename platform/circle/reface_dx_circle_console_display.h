/*
 * UART/stdio fallback display for the Reface DX panel.
 * A physical LCD can replace this adapter without changing RefaceDxPanel.
 */
#ifndef MINIREFACEDX_CIRCLE_CONSOLE_DISPLAY_H
#define MINIREFACEDX_CIRCLE_CONSOLE_DISPLAY_H

#include "../../src/ui/reface_dx_panel.h"
#include <cstdio>
#include <cstring>

namespace minirefacedx {
namespace platform {
namespace circle {

class RefaceDxCircleConsoleDisplay : public ui::RefaceDxPanelDisplay {
public:
    void writeLine(unsigned row, const char* text) {
        if (row > 1 || text == 0) return;
        char line[17];
        std::memset(line, ' ', 16);
        line[16] = 0;
        const size_t n = std::strlen(text) < 16 ? std::strlen(text) : 16;
        std::memcpy(line, text, n);
        std::printf("\033[%u;1H%s", row + 1, line);
        std::fflush(stdout);
    }
};

} // namespace circle
} // namespace platform
} // namespace minirefacedx

#endif
