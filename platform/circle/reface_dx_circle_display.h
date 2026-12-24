/*
 * Character-device adapter for RefaceDxPanel.
 *
 * Works with Circle CCharDevice/CWriteBufferDevice instances, including the
 * character displays initialized by MiniDexed. It uses the same ANSI cursor
 * positioning convention as MiniDexed's existing user-interface renderer.
 */
#ifndef MINIREFACEDX_CIRCLE_PANEL_DISPLAY_H
#define MINIREFACEDX_CIRCLE_PANEL_DISPLAY_H

#include "../../src/ui/reface_dx_panel.h"
#include <cstdio>
#include <cstring>

namespace minirefacedx {
namespace platform {
namespace circle {

template <typename TCharDevice>
class RefaceDxCircleDisplayAdapter : public ui::RefaceDxPanelDisplay {
public:
    explicit RefaceDxCircleDisplayAdapter(TCharDevice& device,
                                          unsigned columns = 16)
        : device_(device), columns_(columns < 1 ? 1 :
                                   (columns > 32 ? 32 : columns)) {}

    void writeLine(unsigned row, const char* text) {
        if (row > 1 || text == 0)
            return;

        char buffer[48];
        const int prefix = std::snprintf(
            buffer, sizeof(buffer), "\x1B[%u;1H", row + 1);
        if (prefix <= 0 || static_cast<size_t>(prefix) >= sizeof(buffer))
            return;

        size_t used = static_cast<size_t>(prefix);
        size_t count = std::strlen(text);
        if (count > columns_)
            count = columns_;
        std::memcpy(buffer + used, text, count);
        used += count;
        while (count++ < columns_)
            buffer[used++] = ' ';

        (void) device_.Write(buffer, used);
    }

private:
    TCharDevice& device_;
    unsigned columns_;
};

} // namespace circle
} // namespace platform
} // namespace minirefacedx

#endif
