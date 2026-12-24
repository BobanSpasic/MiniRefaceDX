#include "../src/ui/reface_dx_panel.h"
#include "../platform/circle/reface_dx_circle_display.h"

#include <cassert>
#include <cstring>
#include <string>
#include <cstdio>
#include <sys/stat.h>
#include <unistd.h>

using namespace minirefacedx;
using namespace minirefacedx::ui;

class PanelTestOutput : public reface_dx::SysExOutput {
public:
    bool writeSysEx(const uint8_t*, size_t) { return true; }
};

class FakeCharDevice {
public:
    int Write(const void* data, size_t length) {
        output.append(static_cast<const char*>(data), length);
        return static_cast<int>(length);
    }
    std::string output;
};

class PanelTestDisplay : public RefaceDxPanelDisplay {
public:
    PanelTestDisplay() { lines[0][0] = lines[1][0] = 0; }
    void writeLine(unsigned row, const char* text) {
        if (row < 2) {
            std::snprintf(lines[row], sizeof(lines[row]), "%s", text);
        }
    }
    char lines[2][32];
};

int main() {
    const char* root = "/tmp/minirefacedx-panel-test";
    mkdir(root, 0777);
    PanelTestOutput output;
    platform::minidexed::RefaceDxRuntime runtime(output, root);
    assert(runtime.initialize());
    PanelTestDisplay display;
    RefaceDxPanel panel(runtime, display);

    assert(std::strcmp(display.lines[0], "VOICE COMMON P00") == 0);
    assert(panel.editor().selectedIndex() == 0);

    assert(panel.handle(RefaceDxPanelEvent::Next));
    assert(panel.editor().selectedIndex() == 1);
    assert(panel.handle(RefaceDxPanelEvent::Back));
    assert(panel.editor().page() == RefaceDxMenuPage::System);
    assert(panel.handle(RefaceDxPanelEvent::Back));
    assert(panel.editor().page() == RefaceDxMenuPage::Effects);
    assert(panel.handle(RefaceDxPanelEvent::Home));
    assert(panel.editor().effectSlot() == 1);
    assert(panel.handle(RefaceDxPanelEvent::Back));
    assert(panel.editor().page() == RefaceDxMenuPage::Operator);
    assert(panel.handle(RefaceDxPanelEvent::Home));
    assert(panel.editor().operatorIndex() == 1);
    assert(panel.handle(RefaceDxPanelEvent::Home));
    assert(panel.editor().operatorIndex() == 2);
    assert(panel.handle(RefaceDxPanelEvent::Back));
    assert(panel.editor().page() == RefaceDxMenuPage::VoiceCommon);
    assert(panel.handle(RefaceDxPanelEvent::Home));
    assert(panel.editor().page() == RefaceDxMenuPage::VoiceCommon);

    // Multi-byte system values are edited as bounded 7-bit bytes. Select
    // advances the byte cursor and Back exits without losing other bytes.
    assert(panel.handle(RefaceDxPanelEvent::Back));
    assert(panel.editor().page() == RefaceDxMenuPage::System);
    panel.editor().selectParameter(2); // four-byte Master Tune field
    uint8_t oldTune[16] = {};
    size_t tuneLength = 0;
    assert(panel.editor().read(2, oldTune, sizeof(oldTune), tuneLength));
    assert(tuneLength == 4);
    assert(panel.handle(RefaceDxPanelEvent::Select));
    assert(panel.editing());
    // Byte 0 is fixed at zero by Yamaha's system-data table. The next
    // two bytes have legal ranges 0..7 and 0..15 respectively.
    assert(panel.handle(RefaceDxPanelEvent::Select));
    assert(panel.handle(RefaceDxPanelEvent::Next));
    assert(panel.handle(RefaceDxPanelEvent::Select));
    assert(panel.handle(RefaceDxPanelEvent::Next));
    uint8_t newTune[16] = {};
    assert(panel.editor().read(2, newTune, sizeof(newTune), tuneLength));
    assert(tuneLength == 4 && newTune[0] == oldTune[0] &&
           newTune[1] != oldTune[1] && newTune[2] != oldTune[2] &&
           newTune[3] == oldTune[3]);
    assert(panel.handle(RefaceDxPanelEvent::Back));
    assert(!panel.editing());
    assert(panel.dirty());
    assert(panel.handle(RefaceDxPanelEvent::Save));
    assert(!panel.dirty() && panel.lastOperationOk());
    assert(panel.handle(RefaceDxPanelEvent::Home));
    assert(panel.editor().page() == RefaceDxMenuPage::VoiceCommon);

    // Algorithm parameter is item 4 and has the legal range 0..11.
    for (unsigned i = 0; i < 4; ++i)
        assert(panel.handle(RefaceDxPanelEvent::Next));
    assert(panel.handle(RefaceDxPanelEvent::Select));
    assert(panel.editing());
    for (unsigned i = 0; i < 20; ++i)
        assert(panel.handle(RefaceDxPanelEvent::Next));
    uint8_t value[4] = {};
    size_t length = 0;
    assert(panel.editor().read(4, value, sizeof(value), length));
    assert(length == 1 && value[0] == 11);
    assert(panel.dirty());
    assert(panel.handle(RefaceDxPanelEvent::Select));
    assert(!panel.editing());
    assert(panel.handle(RefaceDxPanelEvent::Save));
    assert(!panel.dirty() && panel.lastOperationOk());

    // The ten-character Reface DX voice name is editable one character at
    // a time; Select advances the cursor and Back exits name editing.
    panel.editor().selectParameter(17);
    uint8_t oldName[16] = {};
    assert(panel.editor().read(17, oldName, sizeof(oldName), length));
    assert(length == 10);
    assert(panel.handle(RefaceDxPanelEvent::Select));
    assert(panel.editing());
    assert(panel.handle(RefaceDxPanelEvent::Next));
    uint8_t editedName[16] = {};
    assert(panel.editor().read(17, editedName, sizeof(editedName), length));
    assert(length == 10 && editedName[0] != oldName[0]);
    assert(panel.handle(RefaceDxPanelEvent::Select));
    assert(panel.handle(RefaceDxPanelEvent::Previous));
    assert(panel.editor().read(17, editedName, sizeof(editedName), length));
    assert(editedName[1] != oldName[1]);
    assert(panel.handle(RefaceDxPanelEvent::Back));
    assert(!panel.editing());
    assert(panel.dirty());
    assert(panel.handle(RefaceDxPanelEvent::Save));
    assert(!panel.dirty() && panel.lastOperationOk());

    panel.editor().selectParameter(4);
    assert(panel.handle(RefaceDxPanelEvent::ProgramNext));
    assert(runtime.currentProgram() == 1);
    // Empty slots must be selectable and initialized with a default voice.
    assert(panel.editor().page() == RefaceDxMenuPage::VoiceCommon);
    assert(panel.handle(RefaceDxPanelEvent::ProgramPrevious));
    assert(runtime.currentProgram() == 0);

    // Switching programs auto-saves pending voice edits instead of losing them.
    assert(panel.handle(RefaceDxPanelEvent::Select));
    assert(panel.editing());
    assert(panel.handle(RefaceDxPanelEvent::Previous));
    assert(panel.dirty());
    assert(panel.handle(RefaceDxPanelEvent::ProgramNext));
    assert(!panel.dirty());
    assert(panel.handle(RefaceDxPanelEvent::ProgramPrevious));
    assert(panel.editor().read(4, value, sizeof(value), length));
    assert(value[0] == 10);

    // Circle display adapter emits MiniDexed-compatible ANSI row positioning.
    FakeCharDevice characterDevice;
    platform::circle::RefaceDxCircleDisplayAdapter<FakeCharDevice> lcd(characterDevice, 16);
    lcd.writeLine(0, "VOICE COMMON P00");
    lcd.writeLine(1, "Algorithm  11");
    assert(characterDevice.output.find("\x1B[1;1HVOICE COMMON P00") == 0);
    assert(characterDevice.output.find("\x1B[2;1HAlgorithm  11   ") != std::string::npos);

    std::remove("/tmp/minirefacedx-panel-test/B0P0.rdxv");
    std::remove("/tmp/minirefacedx-panel-test/B0P0.rdxv.tmp");
    std::remove("/tmp/minirefacedx-panel-test/B0P1.rdxv");
    std::remove("/tmp/minirefacedx-panel-test/B0P1.rdxv.tmp");
    std::remove("/tmp/minirefacedx-panel-test/system.rdxs");
    std::remove("/tmp/minirefacedx-panel-test/system.rdxs.tmp");
    rmdir(root);
    return 0;
}
