/*
 * Reface DX front-panel controller.
 *
 * This deliberately depends only on the portable editor/runtime, not on
 * MiniDexed's DX7-specific CUIMenu or CMiniDexed class. A platform display
 * adapter implements writeLine(); GPIO buttons and rotary encoder events
 * are translated to PanelEvent by the platform application.
 */
#ifndef MINIREFACEDX_REFACE_DX_PANEL_H
#define MINIREFACEDX_REFACE_DX_PANEL_H

#include "reface_dx_editor.h"
#include <cstdio>
#include <cstring>

namespace minirefacedx {
namespace ui {

class RefaceDxPanelDisplay {
public:
    virtual ~RefaceDxPanelDisplay() {}
    virtual void writeLine(unsigned row, const char* text) = 0;
};

enum class RefaceDxPanelEvent {
    Previous,
    Next,
    Back,
    Select,
    Home,
    ProgramPrevious,
    ProgramNext,
    Save
};

class RefaceDxPanel {
public:
    RefaceDxPanel(platform::minidexed::RefaceDxRuntime& runtime,
                  RefaceDxPanelDisplay& display)
        : runtime_(runtime), editor_(runtime), display_(display),
          editing_(false), editingName_(false), editingBytes_(false), nameCursor_(0), byteCursor_(0), voiceDirty_(false), systemDirty_(false), lastOperationOk_(true) {
        draw();
    }

    bool handle(RefaceDxPanelEvent event) {
        switch (event) {
        case RefaceDxPanelEvent::Previous:
            if (editing_) return adjust(-1);
            editor_.previousParameter();
            break;
        case RefaceDxPanelEvent::Next:
            if (editing_) return adjust(1);
            editor_.nextParameter();
            break;
        case RefaceDxPanelEvent::Back:
            if (editing_) { editing_ = false; editingName_ = false; editingBytes_ = false; }
            else editor_.previousPage();
            break;
        case RefaceDxPanelEvent::Select:
            if (!editing_) {
                RefaceDxParameter p;
                if (editor_.parameter(editor_.selectedIndex(), p) &&
                    p.length == 10 && p.address.high == 0x30 &&
                    p.address.low == 0x00) {
                    editing_ = true;
                    editingName_ = true;
                    nameCursor_ = 0;
                } else if (editor_.parameter(editor_.selectedIndex(), p) &&
                           p.length > 1 && p.length <= 16) {
                    editing_ = true;
                    editingBytes_ = true;
                    byteCursor_ = 0;
                } else {
                    editing_ = editor_.parameter(editor_.selectedIndex(), p) &&
                               p.length == 1 && p.minimum < p.maximum;
                }
            } else if (editingName_) {
                if (++nameCursor_ >= 10) {
                    nameCursor_ = 0;
                    editingName_ = false;
                    editing_ = false;
                }
            } else if (editingBytes_) {
                RefaceDxParameter p;
                if (editor_.parameter(editor_.selectedIndex(), p) &&
                    ++byteCursor_ >= p.length) {
                    byteCursor_ = 0;
                    editingBytes_ = false;
                    editing_ = false;
                }
            } else {
                editing_ = false;
            }
            break;
        case RefaceDxPanelEvent::Home:
            editing_ = false;
            editingName_ = false;
            editingBytes_ = false;
            if (editor_.page() == RefaceDxMenuPage::Operator) {
                editor_.setOperatorIndex(
                    static_cast<uint8_t>((editor_.operatorIndex() + 1) % 4));
            } else if (editor_.page() == RefaceDxMenuPage::Effects) {
                editor_.setEffectSlot(
                    static_cast<uint8_t>((editor_.effectSlot() + 1) % 2));
            } else {
                editor_.setPage(RefaceDxMenuPage::VoiceCommon);
            }
            break;
        case RefaceDxPanelEvent::ProgramPrevious:
            return changeProgram(-1);
        case RefaceDxPanelEvent::ProgramNext:
            return changeProgram(1);
        case RefaceDxPanelEvent::Save:
            return save();
        }
        draw();
        return true;
    }

    void draw() {
        char line[32];
        char value[16];
        RefaceDxParameter parameter;
        uint8_t bytes[16] = {};
        size_t length = 0;

        if (editor_.page() == RefaceDxMenuPage::Operator) {
            std::snprintf(line, sizeof(line), "OP%u P%02u%s",
                          static_cast<unsigned>(editor_.operatorIndex() + 1),
                          runtime_.currentProgram(),
                          (editing_ || dirty()) ? "*" : "");
        } else if (editor_.page() == RefaceDxMenuPage::Effects) {
            std::snprintf(line, sizeof(line), "FX%u P%02u%s",
                          static_cast<unsigned>(editor_.effectSlot() + 1),
                          runtime_.currentProgram(),
                          (editing_ || dirty()) ? "*" : "");
        } else {
            std::snprintf(line, sizeof(line), "%-12.12s P%02u%s",
                          editor_.pageName(), runtime_.currentProgram(),
                          (editing_ || dirty()) ? "*" : "");
        }
        display_.writeLine(0, line);

        if (!editor_.parameter(editor_.selectedIndex(), parameter) ||
            !editor_.read(editor_.selectedIndex(), bytes, sizeof(bytes), length)) {
            display_.writeLine(1, "Parameter read err");
            return;
        }

        if (parameter.length == 1) {
            std::snprintf(value, sizeof(value), "%u", bytes[0]);
        } else if (parameter.length == 10 &&
                   parameter.address.high == 0x30 &&
                   parameter.address.low == 0x00) {
            size_t n = 0;
            for (; n < 10 && n < sizeof(value) - 1; ++n) {
                const char c = static_cast<char>(bytes[n]);
                value[n] = (c >= 32 && c <= 126) ? c : ' ';
            }
            value[n] = 0;
        } else {
            std::snprintf(value, sizeof(value), "DATA");
        }

        if (editingName_) {
            const char selected = static_cast<char>(bytes[nameCursor_]);
            std::snprintf(line, sizeof(line), ">NAME %02u: %c",
                          static_cast<unsigned>(nameCursor_ + 1),
                          selected >= 32 && selected <= 126 ? selected : ' ');
        } else if (editingBytes_) {
            std::snprintf(line, sizeof(line), ">B%u/%u: %u",
                          static_cast<unsigned>(byteCursor_ + 1),
                          static_cast<unsigned>(parameter.length),
                          static_cast<unsigned>(bytes[byteCursor_]));
        } else {
            std::snprintf(line, sizeof(line), "%c%-10.10s %4s",
                          editing_ ? '>' : ' ',
                          parameter.label ? parameter.label : "?",
                          value);
        }
        display_.writeLine(1, line);
    }

    bool editing() const { return editing_; }
    bool dirty() const { return voiceDirty_ || systemDirty_; }
    bool lastOperationOk() const { return lastOperationOk_; }
    RefaceDxEditor& editor() { return editor_; }

private:
    bool adjust(int direction) {
        if (editingName_)
            return adjustVoiceName(direction);
        if (editingBytes_)
            return adjustParameterByte(direction);
        RefaceDxParameter p;
        uint8_t data[16] = {};
        size_t length = 0;
        if (!editor_.parameter(editor_.selectedIndex(), p) ||
            p.length != 1 ||
            !editor_.read(editor_.selectedIndex(), data, sizeof(data), length) ||
            length != 1) {
            lastOperationOk_ = false;
            draw();
            return false;
        }

        int value = static_cast<int>(data[0]) + direction;
        if (value < p.minimum) value = p.minimum;
        if (value > p.maximum) value = p.maximum;
        data[0] = static_cast<uint8_t>(value);
        lastOperationOk_ = editor_.write(editor_.selectedIndex(), data, 1);
        if (lastOperationOk_) {
            if (editor_.page() == RefaceDxMenuPage::System)
                systemDirty_ = true;
            else
                voiceDirty_ = true;
        }
        draw();
        return lastOperationOk_;
    }

    bool adjustVoiceName(int direction) {
        uint8_t data[16] = {};
        size_t length = 0;
        if (!editor_.read(editor_.selectedIndex(), data, sizeof(data), length) ||
            length != 10) {
            lastOperationOk_ = false;
            draw();
            return false;
        }
        int value = static_cast<int>(data[nameCursor_]);
        if (value < 32 || value > 126) value = 32;
        value += direction;
        if (value < 32) value = 126;
        if (value > 126) value = 32;
        data[nameCursor_] = static_cast<uint8_t>(value);
        lastOperationOk_ = editor_.write(editor_.selectedIndex(), data, length);
        if (lastOperationOk_) voiceDirty_ = true;
        draw();
        return lastOperationOk_;
    }

    bool adjustParameterByte(int direction) {
        RefaceDxParameter p;
        uint8_t data[16] = {};
        size_t length = 0;
        if (!editor_.parameter(editor_.selectedIndex(), p) ||
            p.length <= 1 || p.length > sizeof(data) ||
            !editor_.read(editor_.selectedIndex(), data, sizeof(data), length) ||
            length != p.length || byteCursor_ >= length) {
            lastOperationOk_ = false;
            draw();
            return false;
        }
        int minimum = 0;
        int maximum = 127;
        if (editor_.page() == RefaceDxMenuPage::System) {
            const unsigned offset =
                static_cast<unsigned>(p.address.low) + byteCursor_;
            if (offset == 0x02) maximum = 0;       // Master Tune byte 1
            else if (offset == 0x03) maximum = 7;  // Master Tune byte 2
            else if (offset == 0x04 || offset == 0x05) maximum = 15;
            else if (offset == 0x08) maximum = 2;  // Tempo MSB
            else if (offset == 0x09) maximum = 127;
            else {
                minimum = p.minimum;
                maximum = p.maximum;
            }
        }
        int value = static_cast<int>(data[byteCursor_]) + direction;
        if (value < minimum) value = minimum;
        if (value > maximum) value = maximum;
        data[byteCursor_] = static_cast<uint8_t>(value);
        lastOperationOk_ = editor_.write(editor_.selectedIndex(), data, length);
        if (lastOperationOk_) {
            if (editor_.page() == RefaceDxMenuPage::System)
                systemDirty_ = true;
            else
                voiceDirty_ = true;
        }
        draw();
        return lastOperationOk_;
    }

    bool changeProgram(int direction) {
        const int current = runtime_.currentProgram();
        const int next = (current + direction + 32) % 32;
        if (voiceDirty_ && !runtime_.saveCurrentProgram()) {
            lastOperationOk_ = false;
            draw();
            return false;
        }
        voiceDirty_ = false;
        editing_ = false;
        editingName_ = false;
        editingBytes_ = false;
        lastOperationOk_ = runtime_.selectProgram(static_cast<uint8_t>(next));
        draw();
        return lastOperationOk_;
    }

    bool save() {
        const bool voiceOk = !voiceDirty_ || runtime_.saveCurrentProgram();
        const bool systemOk = !systemDirty_ || runtime_.saveSystemSettings();
        lastOperationOk_ = voiceOk && systemOk;
        if (voiceOk) voiceDirty_ = false;
        if (systemOk) systemDirty_ = false;
        draw();
        return lastOperationOk_;
    }

    platform::minidexed::RefaceDxRuntime& runtime_;
    RefaceDxEditor editor_;
    RefaceDxPanelDisplay& display_;
    bool editing_;
    bool editingName_;
    bool editingBytes_;
    uint8_t nameCursor_;
    uint8_t byteCursor_;
    bool voiceDirty_;
    bool systemDirty_;
    bool lastOperationOk_;
};

} // namespace ui
} // namespace minirefacedx

#endif
