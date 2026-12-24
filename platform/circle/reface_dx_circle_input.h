/*
 * Circle/MiniDexed front-panel event bridge.
 *
 * Keeps the panel independent of Circle's concrete GPIO, button and encoder
 * classes. Register the callbacks from CUIButtons/CKY040 (or another Circle
 * input driver) and forward their semantic events here.
 */
#ifndef MINIREFACEDX_CIRCLE_PANEL_INPUT_H
#define MINIREFACEDX_CIRCLE_PANEL_INPUT_H

#include "../../src/ui/reface_dx_panel.h"

namespace minirefacedx {
namespace platform {
namespace circle {

class RefaceDxCirclePanelInput {
public:
    explicit RefaceDxCirclePanelInput(ui::RefaceDxPanel& panel)
        : panel_(panel) {}

    bool previousButton() { return panel_.handle(ui::RefaceDxPanelEvent::Previous); }
    bool nextButton() { return panel_.handle(ui::RefaceDxPanelEvent::Next); }
    bool backButton() { return panel_.handle(ui::RefaceDxPanelEvent::Back); }
    bool selectButton() { return panel_.handle(ui::RefaceDxPanelEvent::Select); }
    bool homeButton() { return panel_.handle(ui::RefaceDxPanelEvent::Home); }
    bool programPreviousButton() {
        return panel_.handle(ui::RefaceDxPanelEvent::ProgramPrevious);
    }
    bool programNextButton() {
        return panel_.handle(ui::RefaceDxPanelEvent::ProgramNext);
    }

    // A short encoder press selects/enters the current item. A long press
    // commits pending voice and system edits.
    bool encoderPress() { return panel_.handle(ui::RefaceDxPanelEvent::Select); }
    bool encoderLongPress() { return panel_.handle(ui::RefaceDxPanelEvent::Save); }

    // Rotation is direction-only; the panel decides whether to move the
    // selection or change the currently edited value.
    bool encoderTurn(int direction) {
        if (direction == 0)
            return true;
        return panel_.handle(direction < 0
            ? ui::RefaceDxPanelEvent::Previous
            : ui::RefaceDxPanelEvent::Next);
    }

private:
    ui::RefaceDxPanel& panel_;
};

} // namespace circle
} // namespace platform
} // namespace minirefacedx

#endif
