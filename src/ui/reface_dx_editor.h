/*
 * Reface DX front-panel menu model.
 *
 * The original MiniDexed display/button code can bind to these pages and
 * descriptors without importing DX7 parameter tables or offsets.
 */
#ifndef MINIREFACEDX_REFACE_DX_EDITOR_H
#define MINIREFACEDX_REFACE_DX_EDITOR_H

#include "../platform/minidexed/reface_dx_runtime.h"

namespace minirefacedx {
namespace ui {

enum class RefaceDxMenuPage {
    VoiceCommon,
    Operator,
    Effects,
    System
};

struct RefaceDxParameter {
    const char* label;
    reface_dx::Address address;
    uint8_t length;
    uint8_t minimum;
    uint8_t maximum;
};

class RefaceDxEditor {
public:
    explicit RefaceDxEditor(platform::minidexed::RefaceDxRuntime& runtime)
        : runtime_(runtime), page_(RefaceDxMenuPage::VoiceCommon),
          operatorIndex_(0), effectSlot_(0), selectedIndex_(0) {}

    RefaceDxMenuPage page() const { return page_; }
    uint8_t operatorIndex() const { return operatorIndex_; }
    uint8_t effectSlot() const { return effectSlot_; }
    size_t selectedIndex() const { return selectedIndex_; }

    const char* pageName() const {
        static const char* names[4] = {
            "VOICE COMMON", "OPERATOR", "EFFECTS", "SYSTEM"
        };
        const uint8_t index = static_cast<uint8_t>(page_);
        return index < 4 ? names[index] : "UNKNOWN";
    }

    void nextParameter() {
        if (parameterCount() != 0)
            selectedIndex_ = (selectedIndex_ + 1) % parameterCount();
    }

    void previousParameter() {
        const size_t count = parameterCount();
        if (count != 0)
            selectedIndex_ = (selectedIndex_ + count - 1) % count;
    }

    void setPage(RefaceDxMenuPage page) {
        page_ = page;
        selectedIndex_ = 0;
    }

    void nextPage() {
        const uint8_t next = (static_cast<uint8_t>(page_) + 1) % 4;
        setPage(static_cast<RefaceDxMenuPage>(next));
    }

    void previousPage() {
        const uint8_t previous = (static_cast<uint8_t>(page_) + 3) % 4;
        setPage(static_cast<RefaceDxMenuPage>(previous));
    }

    void setOperatorIndex(uint8_t index) {
        if (index < 4) {
            operatorIndex_ = index;
            selectedIndex_ = 0;
        }
    }

    void setEffectSlot(uint8_t slot) {
        if (slot < 2) {
            effectSlot_ = slot;
            selectedIndex_ = 0;
        }
    }

    size_t parameterCount() const {
        switch (page_) {
        case RefaceDxMenuPage::VoiceCommon: return 18;
        case RefaceDxMenuPage::Operator: return 25;
        case RefaceDxMenuPage::Effects: return 3;
        case RefaceDxMenuPage::System: return 11;
        }
        return 0;
    }

    bool parameter(size_t index, RefaceDxParameter& result) const {
        if (index >= parameterCount()) return false;
        if (page_ == RefaceDxMenuPage::VoiceCommon) {
            static const RefaceDxParameter params[18] = {
                {"Transpose", {0x30,0x00,0x0C}, 1, 0x28, 0x58},
                {"Part Mode", {0x30,0x00,0x0D}, 1, 0, 2},
                {"Portamento", {0x30,0x00,0x0E}, 1, 0, 127},
                {"Pitch Bend Range", {0x30,0x00,0x0F}, 1, 0x28, 0x58},
                {"Algorithm", {0x30,0x00,0x10}, 1, 0, 11},
                {"LFO Wave", {0x30,0x00,0x11}, 1, 0, 6},
                {"LFO Speed", {0x30,0x00,0x12}, 1, 0, 127},
                {"LFO Delay", {0x30,0x00,0x13}, 1, 0, 127},
                {"LFO Pitch Depth", {0x30,0x00,0x14}, 1, 0, 127},
                {"Pitch EG Rate 1", {0x30,0x00,0x15}, 1, 0, 127},
                {"Pitch EG Rate 2", {0x30,0x00,0x16}, 1, 0, 127},
                {"Pitch EG Rate 3", {0x30,0x00,0x17}, 1, 0, 127},
                {"Pitch EG Rate 4", {0x30,0x00,0x18}, 1, 0, 127},
                {"Pitch EG Level 1", {0x30,0x00,0x19}, 1, 0x10, 0x70},
                {"Pitch EG Level 2", {0x30,0x00,0x1A}, 1, 0x10, 0x70},
                {"Pitch EG Level 3", {0x30,0x00,0x1B}, 1, 0x10, 0x70},
                {"Pitch EG Level 4", {0x30,0x00,0x1C}, 1, 0x10, 0x70},
                {"Voice Name", {0x30,0x00,0x00}, 10, 0x20, 0x7E}
            };
            result = params[index];
            return true;
        }
        if (page_ == RefaceDxMenuPage::Operator) {
            static const char* names[25] = {
                "Operator On", "EG Rate 1", "EG Rate 2", "EG Rate 3",
                "EG Rate 4", "EG Level 1", "EG Level 2", "EG Level 3",
                "EG Level 4", "Rate Scaling", "Scale Left Depth",
                "Scale Right Depth", "Scale Left Curve", "Scale Right Curve",
                "LFO AMD", "LFO PMD On", "Pitch EG On", "Velocity Sensitivity",
                "Output Level", "Feedback Level", "Feedback Type",
                "Frequency Mode", "Frequency Coarse", "Frequency Fine",
                "Detune"
            };
            static const uint8_t minimum[25] = {
                0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
            };
            static const uint8_t maximum[25] = {
                1,127,127,127,127,127,127,127,127,127,127,127,3,3,
                127,1,1,127,127,127,1,1,31,99,127
            };
            result = RefaceDxParameter{names[index],
                {0x31, operatorIndex_, static_cast<uint8_t>(index)},
                1, minimum[index], maximum[index]};
            return true;
        }
        if (page_ == RefaceDxMenuPage::Effects) {
            static const char* names[3] = {"Effect Type", "Parameter 1", "Parameter 2"};
            static const uint8_t maximum[3] = {7,127,127};
            result = RefaceDxParameter{names[index],
                {0x30,0x00,static_cast<uint8_t>(0x1D + effectSlot_ * 3 + index)},
                1, 0, maximum[index]};
            return true;
        }

        static const RefaceDxParameter systemParams[11] = {
            {"MIDI Transmit Channel", {0x00,0x00,0x00}, 1, 0, 127},
            {"MIDI Receive Channel", {0x00,0x00,0x01}, 1, 0, 16},
            {"Master Tune", {0x00,0x00,0x02}, 4, 0, 127},
            {"Local Control", {0x00,0x00,0x06}, 1, 0, 1},
            {"Master Transpose", {0x00,0x00,0x07}, 1, 0x34, 0x4C},
            {"Tempo", {0x00,0x00,0x08}, 2, 0, 127},
            {"LCD Contrast", {0x00,0x00,0x0A}, 1, 0, 63},
            {"Sustain Pedal Type", {0x00,0x00,0x0B}, 1, 0, 1},
            {"Auto Power Off", {0x00,0x00,0x0C}, 1, 0, 1},
            {"Speaker Output", {0x00,0x00,0x0D}, 1, 0, 1},
            {"MIDI Control Mode", {0x00,0x00,0x0E}, 1, 0, 1}
        };
        result = systemParams[index];
        return true;
    }

    bool read(size_t index, uint8_t* output, size_t capacity,
              size_t& length) const {
        length = 0;
        RefaceDxParameter p;
        if (output == 0 || !parameter(index, p) || capacity < p.length)
            return false;
        if (page_ == RefaceDxMenuPage::System) {
            reface_dx::SystemData system;
            if (!runtime_.copySystemSettings(system)) return false;
            for (size_t i = 0; i < p.length; ++i)
                output[i] = system.bytes[p.address.low + i];
        } else {
            reface_dx::VoiceData voice;
            if (!runtime_.copyCurrentVoice(voice)) return false;
            const uint8_t* source = p.address.high == 0x30
                ? voice.common : voice.operators[p.address.mid];
            for (size_t i = 0; i < p.length; ++i)
                output[i] = source[p.address.low + i];
        }
        length = p.length;
        return true;
    }

    bool write(size_t index, const uint8_t* data, size_t length) {
        RefaceDxParameter p;
        if (data == 0 || !parameter(index, p) || length != p.length)
            return false;
        if (page_ == RefaceDxMenuPage::System)
            return runtime_.setSystemParameter(p.address, data, length);
        return runtime_.setVoiceParameter(p.address, data, length) ==
               rdx::EngineStatus::Ok;
    }

    void selectParameter(size_t index) {
        if (index < parameterCount()) selectedIndex_ = index;
    }

private:
    platform::minidexed::RefaceDxRuntime& runtime_;
    RefaceDxMenuPage page_;
    uint8_t operatorIndex_;
    uint8_t effectSlot_;
    size_t selectedIndex_;
};

} // namespace ui
} // namespace minirefacedx

#endif
