// SPDX-License-Identifier: GPL-3.0-or-later
// Ported from the RDX reface DX emulation for the ESP32; copyright is shared with
// its authors. See instruments/PicoFaceDX/README.md.

// RDX_Operator.h
#pragma once

#include "misc.h"
#include "RDX_Types.h"
#include "RDX_State.h"
#include "RDX_Envelope.h"
#include "RDX_Constants.h" // provides rdxGain(), RDX_GAIN[], sinTable[], sin01()

class RDX_Operator {
public:
    RDX_Operator(int idx)
        : params_(RDX_State::getState().workingPatch.ops[idx]),
          idx_(idx) {}

    inline void setParams( int note, int vel, float baseHz) {
        setFrequency(baseHz);
        scaling_ = calcScalingFactor( note, params_.scaleLD, (RDX_ScaleCurve)params_.scaleLC,  params_.scaleRD, (RDX_ScaleCurve)params_.scaleRC);
        velogain_ = velocityGain( vel, params_.velSens, 1.08f);
        outGain_  = rdxGain(params_.outLevel * velogain_ ) * scaling_;
        env_.initAEG(params_.egRate, params_.egLevel, true);
        fbRectify_ = (params_.fbType != RDX_FB_SAW) ;
        fbScale_  = FEEDBACK_K[params_.feedback]   ;
        enabled_ = params_.enable;
    }

    inline void updateParams() {
        outGain_  = rdxGain(params_.outLevel * velogain_ ) * scaling_;
        env_.initAEG(params_.egRate, params_.egLevel, false);
        fbRectify_ = (params_.fbType != RDX_FB_SAW) ;
        fbScale_  = FEEDBACK_K[params_.feedback]   ;
        enabled_ = params_.enable;
    }

    inline RDX_OpParams& params() { return params_; }
    inline const RDX_OpParams& params() const { return params_; }

    inline void reset() {
        phase_    = 0.0f; fbAcc_   = 0.0f; fbFilter_ = 0.f;  env_.reset();
    }

    inline void gate(bool on) { env_.gate(on); }

    inline float __attribute__((always_inline, hot)) RAM_HOT(compute)(float inputPhaseOffset, float phaseModSemitones = 0.f) {
        if (params_.fbType && fbAcc_ < 0.f) fbAcc_ = -fbAcc_;
        fbFilter_ += fbLpCoef_ * (fbAcc_ - fbFilter_);
        const float lookupPhase = wrap01(phase_ + inputPhaseOffset + fbFilter_ * fbScale_);
        phase_ = wrap01(phase_ + phaseInc_ * semitonesToRatio(phaseModSemitones));
        fbAcc_ = sin01(lookupPhase);
        // Always advance the envelope, even while muted/disabled. Otherwise a
        // disabled operator can remain logically active forever after note-off.
        const float envelope = env_.processAEG();
        const float sample = fbAcc_ * outGain_ * envelope;
        return params_.enable ? sample : 0.0f;
    }

    // Process a whole operator lane while retaining every sample-rate
    // state transition (phase, feedback filter and envelope). Template
    // selection hoists input routing and feedback rectification out of the
    // inner sample loop without requiring C++17 if-constexpr.
    template<bool HAS_INPUT, bool RECTIFY>
    inline void blockKernel(float* out, const float* input,
                            const float* ratio, const float* amp,
                            uint32_t count) {
        float phase = phase_;
        float feedback = fbAcc_;
        float filter = fbFilter_;
        const float increment = phaseInc_;
        const float gain = outGain_;
        const float scale = fbScale_;
        const float coefficient = fbLpCoef_;
        const bool enabled = params_.enable != 0;

        for (uint32_t i = 0; i < count; ++i) {
            if (RECTIFY && feedback < 0.0f)
                feedback = -feedback;
            filter += coefficient * (feedback - filter);
            const float offset = HAS_INPUT ? input[i] : 0.0f;
            const float lookup = wrap01(phase + offset + filter * scale);
            phase = wrap01(phase + increment * ratio[i]);
            feedback = sin01(lookup);
            const float sample = feedback * gain * env_.processAEG();
            out[i] = amp[i] * (enabled ? sample : 0.0f);
        }

        phase_ = phase;
        fbAcc_ = feedback;
        fbFilter_ = filter;
    }

    inline void blockRun(float* out, const float* input,
                         const float* ratio, const float* amp,
                         uint32_t count) {
        if (input) {
            if (fbRectify_)
                blockKernel<true, true>(out, input, ratio, amp, count);
            else
                blockKernel<true, false>(out, input, ratio, amp, count);
        } else {
            if (fbRectify_)
                blockKernel<false, true>(out, 0, ratio, amp, count);
            else
                blockKernel<false, false>(out, 0, ratio, amp, count);
        }
    }

    inline void setFrequency(float baseHz) {
        // RdxEngine::derive() precomputes ratio/fixed-mode and detune factors
        // when a patch is applied or edited. Keep powf() out of note-on setup.
        const float freqHz = params_.freqMode == RDX_FREQ_RATIO
            ? baseHz * ctl_.freqCoef[idx_]
            : ctl_.freqCoef[idx_];
        phaseInc_ = freqHz * ctl_.detuneCoef[idx_] * DIV_SAMPLE_RATE;
    }

    inline bool isAttacking() const {
        return params_.enable && params_.outLevel && env_.getStage() == RDX_Envelope::Stage::ATTACK;
    }
    inline bool isActive() const { return env_.isActive(); }
    inline float getEnvLevel() const { return env_.getLevel(); }

private:
    RDX_OpParams& params_;
    RDX_Envelope env_;
    RDX_Controls& ctl_ = RDX_State::getState().controls;
    RDX_Common& common_ = RDX_State::getState().workingPatch.common;
    float scaling_ = 1.0f; float velogain_ = 1.0f; bool  enabled_ = true;
    float fbFilter_ = 0.f; float fbLpCoef_ = 0.356f;
    int idx_ = 0;
    float phase_     = 0.0f; float phaseInc_  = 0.0f; float fbAcc_     = 0.0f;
    float outGain_   = 1.0f; float fbScale_   = 0.0f; bool  fbRectify_ = false;

	inline float __attribute__((always_inline)) RAM_HOT(linearScale)(float x) { return   x; }
	inline float __attribute__((always_inline)) RAM_HOT(expScale)(float x) { return   (1.0f - expf(-4.0f * x)); }

    inline float __attribute__((always_inline)) RAM_HOT(calcScalingFactor)(
        uint8_t note, uint8_t lDepth, RDX_ScaleCurve lCurve,
        uint8_t rDepth, RDX_ScaleCurve rCurve) {
        constexpr uint8_t BREAKPOINT = 60;
        constexpr float INV_LEFT_RANGE = 1.0f / 60.0f;
        constexpr float INV_RIGHT_RANGE = 1.0f / 67.0f;
        constexpr float MAX_LEVEL_SHIFT = 63.0f;
        constexpr float CURVE_EXPONENT = 1.0f;

        uint8_t depth = 0;
        RDX_ScaleCurve curve = RDX_SCALE_NEG_LIN;
        float distance = 0.0f;
        if (note < BREAKPOINT) {
            depth = lDepth;
            curve = lCurve;
            distance = (float)(BREAKPOINT - note) * INV_LEFT_RANGE;
        } else if (note > BREAKPOINT) {
            depth = rDepth;
            curve = rCurve;
            distance = (float)(note - BREAKPOINT) * INV_RIGHT_RANGE;
        } else {
            return 1.0f;
        }
        if (depth == 0) return 1.0f;

        const bool exponential = curve == RDX_SCALE_NEG_EXP || curve == RDX_SCALE_POS_EXP;
        const bool negative = curve == RDX_SCALE_NEG_LIN || curve == RDX_SCALE_NEG_EXP;
        float curvePosition = distance;
        if (exponential)
            curvePosition += CURVE_EXPONENT * (distance * distance - distance);

        float levelShift = ((float)depth / 127.0f) * curvePosition * MAX_LEVEL_SHIFT;
        if (negative) levelShift = -levelShift;
        const float shiftedLevel = 127.0f + levelShift;

        // Use the same extended gain curve as the envelope path. The 63-level
        // bound keeps the lookup within the 192-entry table (64..190).
        const int index = (int)shiftedLevel;
        const float fraction = shiftedLevel - (float)index;
        const float gain = levelLUT.forward[index] +
            fraction * (levelLUT.forward[index + 1] - levelLUT.forward[index]);
        return fclamp(gain / levelLUT.forward[127], 0.0f, 2.0f);
    }


    inline float __attribute__((always_inline)) RAM_HOT(velocityGain)(uint8_t vel, uint8_t sens, float max_out = 1.1f) {
        float normSens = sens / 127.0f;
        float factor = (1.0f - normSens) + VELO_SENS[vel] * normSens;
        return max_out * factor;
    }
};
