#include "../src/ui/reface_dx_panel.h"
#include "../platform/circle/reface_dx_circle_input.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>

using namespace minirefacedx;

class InputTestOutput : public reface_dx::SysExOutput {
public:
    bool writeSysEx(const uint8_t*, size_t) { return true; }
};

class InputTestDisplay : public ui::RefaceDxPanelDisplay {
public:
    void writeLine(unsigned row, const char* text) {
        if (row < 2)
            std::snprintf(lines[row], sizeof(lines[row]), "%s", text);
    }
    char lines[2][32] = {};
};

int main() {
    const char* root = "/tmp/minirefacedx-circle-input-test";
    mkdir(root, 0777);
    InputTestOutput output;
    platform::minidexed::RefaceDxRuntime runtime(output, root);
    assert(runtime.initialize());
    InputTestDisplay display;
    ui::RefaceDxPanel panel(runtime, display);
    platform::circle::RefaceDxCirclePanelInput input(panel);

    assert(input.nextButton());
    assert(panel.editor().selectedIndex() == 1);
    assert(input.backButton());
    assert(panel.editor().page() == ui::RefaceDxMenuPage::System);
    assert(input.homeButton());
    assert(panel.editor().page() == ui::RefaceDxMenuPage::VoiceCommon);

    assert(input.programNextButton());
    assert(runtime.currentProgram() == 1);
    assert(input.programPreviousButton());
    assert(runtime.currentProgram() == 0);

    assert(input.encoderTurn(0));
    assert(panel.editor().selectedIndex() == 0);
    assert(input.encoderTurn(1));
    assert(panel.editor().selectedIndex() == 1);
    assert(input.encoderPress());
    assert(panel.editing());
    assert(input.encoderTurn(-1));
    assert(panel.dirty());
    assert(input.encoderPress());
    assert(!panel.editing());
    assert(input.encoderLongPress());
    assert(!panel.dirty() && panel.lastOperationOk());

    std::remove("/tmp/minirefacedx-circle-input-test/B0P0.rdxv");
    std::remove("/tmp/minirefacedx-circle-input-test/B0P0.rdxv.tmp");
    std::remove("/tmp/minirefacedx-circle-input-test/B0P1.rdxv");
    std::remove("/tmp/minirefacedx-circle-input-test/B0P1.rdxv.tmp");
    std::remove("/tmp/minirefacedx-circle-input-test/system.rdxs");
    std::remove("/tmp/minirefacedx-circle-input-test/system.rdxs.tmp");
    rmdir(root);
    return 0;
}
