// SPDX-License-Identifier: GPL-3.0-or-later
// Ported from the RDX reface DX emulation for the ESP32; copyright is shared with
// its authors. See instruments/PicoFaceDX/README.md.

// include/dx_engine/DX_FXHost.h
//
// 2-slot effect router for the reface DX effects section (Thru/Distortion/
// Touch Wah/Chorus/Flanger/Phaser/Delay/Reverb), each slot independently
// selectable. Adapted from the ESP32 reference project's FXHost (RDX_FX.h):
// that version dynamically probed heap_caps/PSRAM for scratch buffers and
// throttled polyphony based on measured per-effect CPU time; neither applies
// here -- this project already has a fixed MAX_VOICES budget, and RP2350 has
// no PSRAM tier in this build, so each slot gets one fixed static scratch
// buffer sized for the largest single effect that ever needs it (FxReverb,
// which needs 24276 floats; rounded up to 24576 for margin).
#pragma once
#include "dx_engine_config.h"
#include <cstdint>
#include <cstring>
#include "RDX_Types.h"
#include "RDX_State.h"
#include "ram_hot.h"
#include "fx_base.h"
#include "fx_distortion.h"
#include "fx_touch_wah.h"
#include "fx_chorus.h"
#include "fx_flanger.h"
#include "fx_phaser.h"
#include "fx_delay.h"
#include "fx_reverb.h"
#include "rdx_dc_filter.h"
#include "rdx_level_calibration.h"

#define FX_SLOTS 2
#define FX_SCRATCH_FLOATS 32768  // covers the upstream reverb scratch footprint at 44.1/48 kHz

// Effect type enum -- matches the real reface DX Common-block Effect Type
// byte values (0-7) exactly, confirmed against the official Yamaha Data List.
enum FX_ID : uint8_t {
    FX_THRU = 0,
    FX_DISTORTION,
    FX_TOUCHWAH,
    FX_CHORUS,
    FX_FLANGER,
    FX_PHASER,
    FX_DELAY,
    FX_REVERB,
    FX_COUNT
};

// Short display names for the front-panel FX1/FX2 pages, indexed by FX_ID.
static const char* const FX_NAMES[FX_COUNT] = {
    "Thru", "Distort", "T.Wah", "Chorus", "Flanger", "Phaser", "Delay", "Reverb"
};

// Label for the front-panel-editable Param1 value, indexed by FX_ID (confirmed
// against each fx_*.h's processBlock()). FX_THRU has no parameters, so index 0
// is unused and never displayed.
static const char* const FX_PARAM1_LABELS[FX_COUNT] = {
    "", "Drive", "Sens", "Depth", "Depth", "Depth", "Feedback", "Depth"
};

class DX_FXHost {
public:
    void init(float sampleRate) {
        sampleRate_ = sampleRate;
        for (int i = 0; i < FX_COUNT; ++i) {
            for (int s = 0; s < FX_SLOTS; ++s) {
                FXBase* fx = getInstance((FX_ID)i, s);
                fx->init(sampleRate, (uint8_t)s);
                fx->prepare(scratchStorage()[s], FX_SCRATCH_FLOATS, (int)sampleRate);
            }
        }
        setSlot(0, FX_THRU);
        setSlot(1, FX_THRU);
    }

    void reset() {
        inputDc_ = RdxDc{};
        outputDc_ = RdxDc{};
        for (int s=0;s<FX_SLOTS;++s) {
            slotDc_[s] = RdxDc{};
            levelPower_[s] = levelWetPower_[s] = 0.0f;
            levelGain_[s] = 1.0f;
        }
    }

    // Processes the interleaved-planar L/R block in place, post voice-mix.
    inline void RAM_HOT(process)(float* left, float* right, uint32_t n) {
        rdx_dc_process(&inputDc_, left, right, n);
        for (int s = 0; s < FX_SLOTS; ++s) {
            uint8_t wantId = common_.effects[s][0];
            if (wantId >= FX_COUNT) wantId = FX_THRU;
            if (fx_[s] != wantId) setSlot(s, (FX_ID)wantId);
            if (!slots_[s]) continue;
            const uint8_t id = fx_[s];
            float inputPower = 0.0f;
            float target = 1.0f;
            if (id != FX_THRU) {
                const uint8_t p1 = common_.effects[s][1], p2 = common_.effects[s][2];
                if (levelP1_[s] != p1 || levelP2_[s] != p2) {
                    levelP1_[s] = p1; levelP2_[s] = p2;
                    const uint32_t a = p1 < 96u ? p1 / 32u : 3u;
                    const uint32_t b = p2 < 96u ? p2 / 32u : 3u;
                    const float x = (float)(p1-a*32u)*(a==3u?1.0f/31.0f:1.0f/32.0f);
                    const float y = (float)(p2-b*32u)*(b==3u?1.0f/31.0f:1.0f/32.0f);
                    for (uint32_t k=0;k<4u;++k) {
                        const auto& t=effectLevelGain[id][k];
                        const float u=t[a][b]+(t[a][b+1u]-t[a][b])*y;
                        const float v=t[a+1u][b]+(t[a+1u][b+1u]-t[a+1u][b])*y;
                        levelAt_[s][k]=u+(v-u)*x;
                    }
                }
                for (uint32_t i=0;i<n;++i) inputPower+=left[i]*left[i]+right[i]*right[i];
                inputPower*=1.0f/(2.0f*(float)n);
                levelPower_[s]+=(inputPower-levelPower_[s])*0.05f;
            }
            slots_[s]->processBlock(left,right,n);
            if (id==FX_THRU) continue;
            rdx_dc_process(&slotDc_[s],left,right,n);
            uint32_t k=0;
            while(k<2u&&levelPower_[s]>effectLevelPower[k+1u])++k;
            float x=(levelPower_[s]-effectLevelPower[k])*effectLevelInvPowerSpan[k];
            if(x<0.0f) x=0.0f;
            if(x>1.0f) x=1.0f;
            target=levelAt_[s][k]+(levelAt_[s][k+1u]-levelAt_[s][k])*x;
            if(id==FX_TOUCHWAH&&inputPower>1.0e-8f&&levelPower_[s]>1.0e-8f) {
                float wetPower=0.0f;
                for(uint32_t i=0;i<n;++i)wetPower+=left[i]*left[i]+right[i]*right[i];
                wetPower*=1.0f/(2.0f*(float)n);
                levelWetPower_[s]+=(wetPower-levelWetPower_[s])*0.05f;
                float ratio=levelWetPower_[s]/levelPower_[s];
                if(ratio<0.0625f) ratio=0.0625f;
                if(ratio>16.0f) ratio=16.0f;
                target=inverseSqrt(ratio);
            } else if(id==FX_TOUCHWAH) target=levelGain_[s];
            for(uint32_t i=0;i<n;++i) {
                levelGain_[s]+=(target-levelGain_[s])*0.002f;
                left[i]*=levelGain_[s];right[i]*=levelGain_[s];
            }
        }
        // Final cleanup stage catches residual bias after the complete chain.
        rdx_dc_process(&outputDc_, left, right, n);
    }

private:
    static_assert(FX_SCRATCH_FLOATS >= 24276, "FX scratch buffer too small for FxReverb");

    float sampleRate_ = (float)SAMPLE_RATE;
    RDX_Common& common_ = RDX_State::getState().workingPatch.common;
    uint8_t fx_[FX_SLOTS] = {0, 0};
    FXBase* slots_[FX_SLOTS] = {nullptr, nullptr};
    RdxDc inputDc_{};
    RdxDc slotDc_[FX_SLOTS]{};
    RdxDc outputDc_{};
    uint8_t levelP1_[FX_SLOTS] = {255,255}, levelP2_[FX_SLOTS] = {255,255};
    float levelAt_[FX_SLOTS][4] = {{1,1,1,1},{1,1,1,1}};
    float levelPower_[FX_SLOTS] = {0,0}, levelWetPower_[FX_SLOTS] = {0,0};
    float levelGain_[FX_SLOTS] = {1,1};
    static inline float inverseSqrt(float ratio) {
        uint32_t bits; memcpy(&bits,&ratio,sizeof bits); bits=0x5f3759dfu-(bits>>1);
        float y; memcpy(&y,&bits,sizeof y); const float half=0.5f*ratio;
        y*=1.5f-half*y*y; y*=1.5f-half*y*y; return y;
    }

    static float (*scratchStorage())[FX_SCRATCH_FLOATS] {
        static float buffers[FX_SLOTS][FX_SCRATCH_FLOATS] = {};
        return buffers;
    }

    // Static pool: one instance per effect type per slot, avoids any
    // allocation when the user switches effect types live.
    FxThru       thru_[FX_SLOTS];
    FxDistortion distortion_[FX_SLOTS];
    FxTouchWah   touchwah_[FX_SLOTS];
    FxChorus     chorus_[FX_SLOTS];
    FxFlanger    flanger_[FX_SLOTS];
    FxPhaser     phaser_[FX_SLOTS];
    FxDelay      delay_[FX_SLOTS];
    FxReverb     reverb_[FX_SLOTS];

    inline void resetSlot(uint8_t slot, FXBase* incoming) {
        uint32_t n = incoming->scratchFootprintFloats();
        if (n > FX_SCRATCH_FLOATS) n = FX_SCRATCH_FLOATS;
        if (n > 0) memset(scratchStorage()[slot], 0, n * sizeof(float));
    }

    inline void setSlot(uint8_t slot, FX_ID id) {
        if (slot >= FX_SLOTS || id >= FX_COUNT) return;
        FXBase* incoming = getInstance(id, slot);
        resetSlot(slot, incoming);
        slots_[slot] = incoming;
        slots_[slot]->enable(false);
        slots_[slot]->reset();
        slots_[slot]->enable(true);
        slotDc_[slot] = RdxDc{};
        levelP1_[slot] = levelP2_[slot] = 255;
        levelPower_[slot] = levelWetPower_[slot] = 0.0f;
        levelGain_[slot] = 1.0f;
        fx_[slot] = id;
    }

    inline FXBase* getInstance(FX_ID id, uint8_t slot) {
        switch (id) {
            case FX_THRU:       return &thru_[slot];
            case FX_DISTORTION: return &distortion_[slot];
            case FX_TOUCHWAH:   return &touchwah_[slot];
            case FX_CHORUS:     return &chorus_[slot];
            case FX_FLANGER:    return &flanger_[slot];
            case FX_PHASER:     return &phaser_[slot];
            case FX_DELAY:      return &delay_[slot];
            case FX_REVERB:     return &reverb_[slot];
            default:            return &thru_[slot];
        }
    }
};
