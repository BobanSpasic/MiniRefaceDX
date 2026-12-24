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
          editing_(false), dirty_(false), lastOperationOk_(true) {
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
            if (editing_) editing_ = false;
            else editor_.previousPage();
            break;
        case RefaceDxPanelEvent::Select:
            if (!editing_) {
                RefaceDxParameter p;
                editing_ = editor_.parameter(editor_.selectedIndex(), p) &&
                           p.length == 1 && p.minimum < p.maximum;
            } else {
                editing_ = false;
            }
            break;
        case RefaceDxPanelEvent::Home:
            editing_ = false;
            editor_.setPage(RefaceDxMenuPage::VoiceCommon);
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

        std::snprintf(line, sizeof(line), "%s%s",
                      editor_.pageName(), editing_ ? " *" : "");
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

        std::snprintf(line, sizeof(line), "%c%-10.10s %4s",
                      editing_ ? '>' : ' ',
                      parameter.label ? parameter.label : "?",
                      value);
        display_.writeLine(1, line);
    }

    bool editing() const { return editing_; }
    bool dirty() const { return dirty_; }
    bool lastOperationOk() const { return lastOperationOk_; }
    RefaceDxEditor& editor() { return editor_; }

private:
    bool adjust(int direction) {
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
        dirty_ = dirty_ || lastOperationOk_;
        draw();
        return lastOperationOk_;
    }

    bool changeProgram(int direction) {
        const int current = runtime_.currentProgram();
        const int next = (current + direction + 32) % 32;
        editing_ = false;
        lastOperationOk_ = runtime_.selectProgram(static_cast<uint8_t>(next));
        draw();
        return lastOperationOk_;
    }

    bool save() {
        bool voiceOk = true;
        if (dirty_)
            voiceOk = runtime_.saveCurrentProgram();
        const bool systemOk = runtime_.saveSystemSettings();
        lastOperationOk_ = voiceOk && systemOk;
        if (lastOperationOk_) dirty_ = false;
        draw();
        return lastOperationOk_;
    }

    platform::minidexed::RefaceDxRuntime& runtime_;
    RefaceDxEditor editor_;
    RefaceDxPanelDisplay& display_;
    bool editing_;
    bool dirty_;
    bool lastOperationOk_;
};

} // namespace ui
} // namespace minirefacedx

#endif
