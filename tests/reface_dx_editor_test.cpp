#include "../src/ui/reface_dx_editor.h"

#include <cassert>
#include <cstring>
#include <cstdint>
#include <vector>
#include <cstdio>
#include <sys/stat.h>
#include <unistd.h>

using namespace minirefacedx;
using namespace minirefacedx::ui;

class TestOutput : public reface_dx::SysExOutput {
public:
    bool writeSysEx(const uint8_t*, size_t) { return true; }
};

int main() {
    const char* root = "/tmp/minirefacedx-editor-test";
    mkdir(root, 0777);
    TestOutput output;
    platform::minidexed::RefaceDxRuntime runtime(output, root);
    assert(runtime.initialize());
    RefaceDxEditor editor(runtime);

    assert(editor.page() == RefaceDxMenuPage::VoiceCommon);
    assert(editor.parameterCount() == 18);
    assert(std::strcmp(editor.pageName(), "VOICE COMMON") == 0);
    editor.nextParameter();
    assert(editor.selectedIndex() == 1);
    editor.previousParameter();
    assert(editor.selectedIndex() == 0);
    RefaceDxParameter parameter{};
    assert(editor.parameter(4, parameter));
    assert(parameter.address.low == 0x10 && parameter.maximum == 11);
    const uint8_t algorithm[] = {7};
    assert(editor.write(4, algorithm, 1));
    uint8_t value[4] = {};
    size_t length = 0;
    assert(editor.read(4, value, sizeof(value), length));
    assert(length == 1 && value[0] == 7);
    const uint8_t name[10] = {'E','D','I','T','O','R',' ','T','E','S'};
    assert(editor.write(17, name, sizeof(name)));
    assert(editor.read(17, value, sizeof(value), length) == false);
    uint8_t nameRead[10] = {};
    assert(editor.read(17, nameRead, sizeof(nameRead), length));
    assert(length == 10 && nameRead[0] == 'E' && nameRead[9] == 'S');

    editor.setPage(RefaceDxMenuPage::Operator);
    editor.setOperatorIndex(2);
    assert(editor.parameterCount() == 25);
    assert(editor.parameter(18, parameter));
    assert(parameter.address.high == 0x31 && parameter.address.mid == 2 &&
           parameter.address.low == 0x12);
    const uint8_t level[] = {88};
    assert(editor.write(18, level, 1));
    assert(editor.read(18, value, sizeof(value), length));
    assert(value[0] == 88);

    editor.setPage(RefaceDxMenuPage::Effects);
    editor.setEffectSlot(1);
    assert(editor.parameter(0, parameter));
    assert(parameter.address.low == 0x20);
    const uint8_t reverb[] = {7};
    assert(editor.write(0, reverb, 1));

    editor.setPage(RefaceDxMenuPage::System);
    assert(editor.parameterCount() == 11);
    assert(editor.parameter(1, parameter));
    const uint8_t omni[] = {16};
    assert(editor.write(1, omni, 1));
    assert(editor.read(1, value, sizeof(value), length));
    assert(value[0] == 16);
    assert(editor.parameter(2, parameter) && parameter.length == 4);

    editor.nextPage();
    assert(editor.page() == RefaceDxMenuPage::VoiceCommon);
    std::remove("/tmp/minirefacedx-editor-test/B0P0.rdxv");
    std::remove("/tmp/minirefacedx-editor-test/B0P0.rdxv.tmp");
    std::remove("/tmp/minirefacedx-editor-test/system.rdxs");
    std::remove("/tmp/minirefacedx-editor-test/system.rdxs.tmp");
    rmdir(root);
    return 0;
}
