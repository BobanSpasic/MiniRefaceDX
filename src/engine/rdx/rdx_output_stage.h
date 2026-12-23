#pragma once
#include <cmath>
#include <cstdint>
#include "dx_engine_config.h"
#include "RDX_Constants.h"

// Fixed 128-frame stereo-linked lookahead limiter. Called once per DMA block.
class RdxOutputStage {
public:
    void reset() {
        for (uint32_t b=0;b<3;++b)
            for (uint32_t i=0;i<DMA_BUFFER_LEN;++i)
                delayL_[b][i]=delayR_[b][i]=0.0f;
        write_=0; primed_=0; gain_=1.0f;
    }

    void process(float* left,float* right,uint32_t n) {
        if (!left || !right || n!=DMA_BUFFER_LEN) return;
        for(uint32_t i=0;i<n;++i) {
            delayL_[write_][i]=finite(left[i])?left[i]*0.90f:0.0f;
            delayR_[write_][i]=finite(right[i])?right[i]*0.90f:0.0f;
        }
        float peak=0.0f;
        for(uint32_t b=0;b<3;++b) for(uint32_t i=0;i<n;++i) {
            const float al=std::fabs(delayL_[b][i]), ar=std::fabs(delayR_[b][i]);
            if(al>peak) peak=al;
            if(ar>peak) peak=ar;
        }
        float target=peak>ceiling_?ceiling_/peak:1.0f;
        const uint32_t oldest=(write_+1u)%3u;
        if(primed_<2u) {
            for(uint32_t i=0;i<n;++i)left[i]=right[i]=0.0f;
            ++primed_;
        } else {
            for(uint32_t i=0;i<n;++i) {
                if(target<gain_)gain_=target; // lookahead permits immediate attack
                else gain_+=(target-gain_)*releaseCoeff_;
                left[i]=delayL_[oldest][i]*gain_;
                right[i]=delayR_[oldest][i]*gain_;
            }
        }
        write_=(write_+1u)%3u;
    }

private:
    static constexpr float ceiling_=0.8912509f; // -1 dBFS sample peak
    static constexpr float releaseCoeff_=0.00011337f; // ~200 ms at 44.1 kHz
    float delayL_[3][DMA_BUFFER_LEN]{};
    float delayR_[3][DMA_BUFFER_LEN]{};
    uint32_t write_=0,primed_=0;
    float gain_=1.0f;
    static bool finite(float x) { return x==x && x<=3.4028234e38f && x>=-3.4028234e38f; }
};
