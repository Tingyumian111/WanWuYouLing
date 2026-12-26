#include "Beacon.h"

namespace valley::beacon {
int commit(const LastStep& state,float* scores,const float* net){
    static constexpr float weights[]={
#include "StepWeights.inl"
    };
    static_assert(sizeof(weights)/sizeof(float)==(Inputs+1)*Width+(Width+1)*Options);
    if(!net)net=weights;
    const float* bias=net+Width*Inputs;
    const float* head=bias+Width;
    const float* last=head+Options*Width;
    float result[Options]{};
    for(int flip=0;flip<2;++flip){
        float nodes[Width];
        for(int i=0;i<Width;++i){
            float s=bias[i];
            for(int j=0;j<Inputs;++j){
                float x=state.x[j];
                if(flip&&(j==2||j==4||j==12))x=-x;
                s+=x*net[i*Inputs+j];
            }
            nodes[i]=std::tanh(s);
        }
        for(int i=0;i<Options;++i){
            float s=last[i];
            for(int j=0;j<Width;++j)s+=nodes[j]*head[i*Width+j];
            result[flip?i+6-2*(i%7):i]+=.5f*s;
        }
    }
    int best=0;
    for(int j=0;j<Options;++j){
        if((j/7==1&&state.x[5]<.5f)||(j/7==2&&state.x[6]<.5f))result[j]=-1.e8f;
        if(result[j]>result[best])best=j;
        if(scores)scores[j]=result[j];
    }
    return best;
}
}
