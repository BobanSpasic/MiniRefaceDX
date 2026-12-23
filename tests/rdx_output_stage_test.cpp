#include "../src/engine/rdx/rdx_output_stage.h"
#include <cmath>
#include <limits>

int main() {
    RdxOutputStage stage;
    float l[DMA_BUFFER_LEN]{},r[DMA_BUFFER_LEN]{};
    l[0]=2.0f;r[0]=1.0f;
    stage.process(l,r,DMA_BUFFER_LEN);
    for(unsigned i=0;i<DMA_BUFFER_LEN;++i)if(l[i]!=0.0f||r[i]!=0.0f)return 1;
    for(unsigned i=0;i<DMA_BUFFER_LEN;++i)l[i]=r[i]=0.0f;
    stage.process(l,r,DMA_BUFFER_LEN);
    for(unsigned i=0;i<DMA_BUFFER_LEN;++i)if(l[i]!=0.0f||r[i]!=0.0f)return 2;
    stage.process(l,r,DMA_BUFFER_LEN);
    if(std::fabs(l[0]-0.8912509f)>0.0001f)return 3;
    if(std::fabs(r[0]-0.44562545f)>0.0001f)return 4;
    float peak=0.0f;
    for(unsigned i=0;i<DMA_BUFFER_LEN;++i) {
        if(std::fabs(l[i])>peak)peak=std::fabs(l[i]);
        if(std::fabs(r[i])>peak)peak=std::fabs(r[i]);
    }
    if(peak>0.8913f)return 5;
    stage.reset();
    for(unsigned i=0;i<DMA_BUFFER_LEN;++i)l[i]=r[i]=0.0f;
    l[4]=std::numeric_limits<float>::quiet_NaN();
    stage.process(l,r,DMA_BUFFER_LEN);
    return 0;
}
