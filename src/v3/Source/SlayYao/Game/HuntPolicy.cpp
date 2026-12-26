#include "HuntPolicy.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace valley {
namespace {
static_assert(sizeof(float)==4&&HuntInputs%4==0&&HuntMemory%4==0);
std::uint32_t littleWord(const unsigned char* p) {
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
template<int N> float inner(const float* a,const float* b) {
    float x=0.f,y=0.f,z=0.f,w=0.f;
    for(int i=0;i<N;i+=4) {
        x+=a[i]*b[i];y+=a[i+1]*b[i+1];z+=a[i+2]*b[i+2];w+=a[i+3]*b[i+3];
    }
    return (x+y)+(z+w);
}
}
bool HuntPolicy::valid()const {
    return weights.size()==HuntParameters;
}
bool HuntPolicy::load(const unsigned char* data,int bytes) {
    weights.clear();
    if(!data||bytes!=HuntPolicyBytes||std::memcmp(data,"YAO_GRU1",8)!=0)return false;
    if(littleWord(data+8)!=HuntInputs||littleWord(data+12)!=HuntActions||littleWord(data+16)!=HuntMemory
        ||littleWord(data+20)!=HuntStride||littleWord(data+24)!=HuntParameters)return false;
    // FNV-1a detects incomplete or accidentally mismatched exports.
    std::uint32_t sum=2166136261u;
    for(int i=32;i<bytes;++i)sum=(sum^data[i])*16777619u;
    if(sum!=littleWord(data+28))return false;
    weights.resize(HuntParameters);
    for(int i=0;i<HuntParameters;++i) {
        const std::uint32_t bits=littleWord(data+32+4*i);
        std::memcpy(&weights[i],&bits,4);
        if(!std::isfinite(weights[i])||std::abs(weights[i])>1000.f){weights.clear();return false;}
    }
    return true;
}
bool HuntPolicy::infer(const HuntObs& obs,HuntBrain& brain,float* logits)const {
    if(!valid()||!logits)return false;
    for(float f:obs.x)if(!std::isfinite(f))return false;
    for(float f:brain.memory)if(!std::isfinite(f))return false;
    // torch.nn.GRUCell layout: reset, update, candidate, two biases.
    constexpr int N=HuntInputs,H=HuntMemory;
    const float* wi=weights.data();
    const float* wh=wi+3*H*N;
    const float* bi=wh+3*H*H;
    const float* bh=bi+3*H;
    const float* actor=bh+3*H;
    const float* bias=actor+H*HuntActions;
    float gates[2*H], next[H];
    for(int i=0;i<3*H;++i) {
        const float in=inner<N>(obs.x,wi+i*N)+bi[i];
        const float rec=inner<H>(brain.memory,wh+i*H)+bh[i];
        if(i<2*H)gates[i]=1.f/(1.f+std::exp(-in-rec));
        else {
            const int j=i-2*H;
            const float cand=std::tanh(in+gates[j]*rec);
            next[j]=cand+gates[H+j]*(brain.memory[j]-cand);
            if(!std::isfinite(next[j]))return false;
        }
    }
    for(int i=0;i<HuntActions;++i)logits[i]=inner<H>(next,actor+i*H)+bias[i];
    std::memcpy(brain.memory,next,sizeof next);
    return true;
}
int HuntPolicy::pick(const HuntObs& obs,HuntBrain& brain,float random01,float temperature)const {
    float scores[HuntActions]{};
    // Numerical failure and the diagnostic no-model case give an unbiased
    // legal-action distribution. A normal packaged game checks valid() first.
    if(!infer(obs,brain,scores))brain={};
    int best=-1;
    for(int i=0;i<HuntActions;++i)
        if(obs.mask[i]>.5f&&(best<0||scores[i]>scores[best]))best=i;
    if(best<0)return 0;
    if(!(temperature>0.f))return best;
    const float top=scores[best];
    float sum=0.f;
    for(int i=0;i<HuntActions;++i) {
        scores[i]=obs.mask[i]>.5f?std::exp((scores[i]-top)/temperature):0.f;
        sum+=scores[i];
    }
    float ticket=std::clamp(random01,0.f,.99999994f)*sum;
    for(int i=0;i<HuntActions;++i) {
        if(ticket<scores[i])return i;
        ticket-=scores[i];
    }
    return best;
}
}  // namespace valley
