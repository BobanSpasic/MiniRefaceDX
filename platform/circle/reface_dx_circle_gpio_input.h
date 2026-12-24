/*
 * GPIO scanner for the Reface DX panel on Circle.
 *
 * Pins are supplied by the board configuration. Zero disables an input.
 * This deliberately polls in the application loop (never from an IRQ), so
 * panel edits cannot race the FM render path.
 */
#ifndef MINIREFACEDX_CIRCLE_GPIO_INPUT_H
#define MINIREFACEDX_CIRCLE_GPIO_INPUT_H

#include "../../src/ui/reface_dx_panel.h"
#include <circle/gpiopin.h>
#include <cstdint>

namespace minirefacedx {
namespace platform {
namespace circle {

class RefaceDxCircleGPIOInput {
public:
    RefaceDxCircleGPIOInput(ui::RefaceDxPanel& panel,
                            unsigned previousPin, unsigned nextPin,
                            unsigned backPin, unsigned selectPin,
                            unsigned homePin, unsigned programPreviousPin,
                            unsigned programNextPin, unsigned encoderClockPin,
                            unsigned encoderDataPin, unsigned encoderSwitchPin,
                            unsigned longPressTimeoutMs = 800)
        : panel_(panel), encoderClock_(0), encoderData_(0), encoderSwitch_(0),
          encoderState_(0), encoderSteps_(0), switchPressed_(false),
          switchLongSent_(false), switchDownAt_(0), switchStable_(1),
          switchCandidate_(1), switchCandidateSince_(0),
          longPressTimeoutUs_(longPressTimeoutMs * 1000u) {
        const unsigned pins[7] = {previousPin, nextPin, backPin, selectPin,
            homePin, programPreviousPin, programNextPin};
        const ui::RefaceDxPanelEvent events[7] = {
            ui::RefaceDxPanelEvent::Previous, ui::RefaceDxPanelEvent::Next,
            ui::RefaceDxPanelEvent::Back, ui::RefaceDxPanelEvent::Select,
            ui::RefaceDxPanelEvent::Home, ui::RefaceDxPanelEvent::ProgramPrevious,
            ui::RefaceDxPanelEvent::ProgramNext
        };
        for (unsigned i = 0; i < 7; ++i) {
            buttons_[i].pin = pins[i] ? new CGPIOPin(pins[i], GPIOModeInputPullUp) : 0;
            buttons_[i].event = events[i];
            buttons_[i].stable = 1;
            buttons_[i].candidate = 1;
            buttons_[i].candidateSince = 0;
        }
        encoderClock_ = encoderClockPin ? new CGPIOPin(encoderClockPin, GPIOModeInputPullUp) : 0;
        encoderData_ = encoderDataPin ? new CGPIOPin(encoderDataPin, GPIOModeInputPullUp) : 0;
        encoderSwitch_ = encoderSwitchPin ? new CGPIOPin(encoderSwitchPin, GPIOModeInputPullUp) : 0;
    }

    ~RefaceDxCircleGPIOInput() {
        for (unsigned i = 0; i < 7; ++i) delete buttons_[i].pin;
        delete encoderClock_;
        delete encoderData_;
        delete encoderSwitch_;
    }

    bool initialize() {
        if ((encoderClock_ == 0) != (encoderData_ == 0)) return false;
        if (encoderClock_ && encoderData_)
            encoderState_ = static_cast<unsigned char>(
                (encoderClock_->Read() << 1) | encoderData_->Read());
        // Treat a switch held during boot as a fresh press on the first
        // poll, so its long-press timer starts from a real timestamp.
        switchPressed_ = false;
        switchLongSent_ = false;
        switchStable_ = 1;
        switchCandidate_ = 1;
        switchCandidateSince_ = 0;
        return true;
    }

    void process(uint32_t nowUs) {
        for (unsigned i = 0; i < 7; ++i) {
            Button& b = buttons_[i];
            if (!b.pin) continue;
            const unsigned sample = b.pin->Read();
            if (sample != b.candidate) {
                b.candidate = sample;
                b.candidateSince = nowUs;
            } else if (sample != b.stable &&
                       static_cast<uint32_t>(nowUs - b.candidateSince) >= 20000u) {
                b.stable = sample;
                if (b.stable == 0) panel_.handle(b.event);
            }
        }

        if (encoderClock_ && encoderData_) {
            const unsigned char state = static_cast<unsigned char>(
                (encoderClock_->Read() << 1) | encoderData_->Read());
            static const int8_t transitions[16] = {
                 0, -1,  1,  0,  1,  0,  0, -1,
                -1,  0,  0,  1,  0,  1, -1,  0
            };
            encoderSteps_ += transitions[(encoderState_ << 2) | state];
            encoderState_ = state;
            if (encoderSteps_ >= 4) {
                panel_.handle(ui::RefaceDxPanelEvent::Next);
                encoderSteps_ = 0;
            } else if (encoderSteps_ <= -4) {
                panel_.handle(ui::RefaceDxPanelEvent::Previous);
                encoderSteps_ = 0;
            }
        }

        if (encoderSwitch_) {
            const unsigned sample = encoderSwitch_->Read();
            if (sample != switchCandidate_) {
                switchCandidate_ = sample;
                switchCandidateSince_ = nowUs;
            } else if (sample != switchStable_ &&
                       static_cast<uint32_t>(nowUs - switchCandidateSince_) >= 20000u) {
                switchStable_ = sample;
                if (switchStable_ == 0) {
                    switchPressed_ = true;
                    switchLongSent_ = false;
                    switchDownAt_ = nowUs;
                } else if (switchPressed_) {
                    switchPressed_ = false;
                    if (!switchLongSent_)
                        panel_.handle(ui::RefaceDxPanelEvent::Select);
                }
            }

            if (switchPressed_ && !switchLongSent_ &&
                static_cast<uint32_t>(nowUs - switchDownAt_) >= longPressTimeoutUs_) {
                switchLongSent_ = true;
                panel_.handle(ui::RefaceDxPanelEvent::Save);
            }
        }
    }

private:
    struct Button {
        CGPIOPin* pin;
        ui::RefaceDxPanelEvent event;
        unsigned stable;
        unsigned candidate;
        uint32_t candidateSince;
    };

    ui::RefaceDxPanel& panel_;
    Button buttons_[7];
    CGPIOPin* encoderClock_;
    CGPIOPin* encoderData_;
    CGPIOPin* encoderSwitch_;
    unsigned char encoderState_;
    int encoderSteps_;
    bool switchPressed_;
    bool switchLongSent_;
    uint32_t switchDownAt_;
    unsigned switchStable_;
    unsigned switchCandidate_;
    uint32_t switchCandidateSince_;
    uint32_t longPressTimeoutUs_;
};

} // namespace circle
} // namespace platform
} // namespace minirefacedx

#endif
