#include "Beacon.h"

namespace valley::beacon {
namespace {
constexpr float parameters[]={
#include "BeaconWeights.inl"
};
static_assert(sizeof(parameters)/sizeof(float)==3*H*(N+H+2)+A*(H+1));
inline float dot(const float* x,const float* w,int count){
    float a=0,b=0,c=0,d=0;
    for(int j=0;j<count;j+=4){a+=x[j]*w[j];b+=x[j+1]*w[j+1];c+=x[j+2]*w[j+2];d+=x[j+3]*w[j+3];}
    return (a+b)+(c+d);
}
void run(const float* x,float* h,float* logits,const float* wi){
    const auto wh=wi+3*H*N;
    const auto bi=wh+3*H*H;
    const auto bh=bi+3*H;
    const auto w=bh+3*H;
    const auto b=w+A*H;
    float gates[2*H],next[H];
    for(int j=0;j<3*H;++j){
        const float u=bi[j]+dot(x,wi+j*N,N);
        const float r=bh[j]+dot(h,wh+j*H,H);
        if(j<2*H)gates[j]=1.f/(1.f+std::exp(-u-r));
        else{
            const int k=j-2*H;
            const float n=std::tanh(u+gates[k]*r);
            next[k]=n+gates[H+k]*(h[k]-n);
        }
    }
    std::copy_n(next,H,h);
    for(int j=0;j<A;++j)logits[j]=b[j]+dot(h,w+j*H,H);
}
}
// One shared set of weights. Reflect observations and hidden states together
// so a left/right preference cannot be introduced by initialization.
int evaluate(const Frame& f,Trail& brain,float* raw,const float* weights){
    float mirrored[N],left[A],right[A];
    std::copy_n(f.x,N,mirrored);
    for(int j:{7,9,13,15})mirrored[j]*=-1;
    for(int base:{16,24})for(int j=1;j<8;++j)mirrored[base+j]=f.x[base+8-j];
    run(f.x,brain.memory,left,weights);run(mirrored,brain.memory+H,right,weights);
    float best=-1.e8f;int choice=Still;
    for(int i=0;i<A;++i){
        const float score=.5f*(left[i]+right[i==0||i==Still?i:Still-i]);
        if(raw)raw[i]=score;
        if(score>best){best=score;choice=i;}
    }
    return choice;
}
int decide(const Frame& f,Trail& brain,float* raw){
    return evaluate(f,brain,raw,parameters);
}
}
