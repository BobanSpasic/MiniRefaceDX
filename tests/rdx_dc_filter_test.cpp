#include "../src/engine/rdx/rdx_dc_filter.h"
#include <cmath>
#include <cstdio>

int main() {
    RdxDc a{}, b{};
    float l[64], r[64];
    for (int block=0; block<1200; ++block) {
        for (int i=0;i<64;++i) {
            const float t=(float)(block*64+i);
            l[i]=0.25f+0.5f*std::sin(t*0.01f);
            r[i]=-0.125f+0.25f*std::sin(t*0.02f);
        }
        rdx_dc_process(&a,l,r,64);
    }
    if (std::fabs(a.mean[0]-0.25f)>0.002f || std::fabs(a.mean[1]+0.125f)>0.002f) {
        std::fprintf(stderr,"DC estimate did not converge: %f %f\n",a.mean[0],a.mean[1]);
        return 1;
    }
    float x[128], y[128], x2[128], y2[128];
    for(int i=0;i<128;++i){x[i]=0.4f+0.1f*std::sin(i*0.1f);y[i]=-0.2f+0.2f*std::cos(i*0.07f);x2[i]=x[i];y2[i]=y[i];}
    rdx_dc_process(&b,x,y,128);
    RdxDc c{};
    rdx_dc_process(&c,x2,y2,64);rdx_dc_process(&c,x2+64,y2+64,64);
    for(int i=0;i<128;++i) if(std::fabs(x[i]-x2[i])>1e-7f||std::fabs(y[i]-y2[i])>1e-7f)return 2;
    float bad[2]={NAN,INFINITY}, right[2]={-INFINITY,0.0f};
    RdxDc d{};
    rdx_dc_process(&d,bad,right,2);
    if(!std::isfinite(bad[0])||!std::isfinite(bad[1])||!std::isfinite(right[0]))return 3;
    return 0;
}
