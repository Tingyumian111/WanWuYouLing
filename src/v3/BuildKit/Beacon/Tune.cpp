// On-policy continuation on the actual 60 Hz game, both combat networks
// and the real inventory. The route actor is the only trainable component.
#include "Valley.h"
#include <cstring>
using namespace lab;
namespace {
Field world;
constexpr int T=24;
struct Track {
    const float* w;
    float* bank;
    Random rng;
    int n=0;
    float* record(int k){return bank+k*46;}
};
struct JourneyRoll {
    Track member[2];
    Case test;
};
int sample(void* context,int who,const beacon::Frame& f,beacon::Trail& r){
    auto& episode=*static_cast<JourneyRoll*>(context);
    Track& tr=episode.member[who];
    if(tr.n>=T)return beacon::decide(f,r);
    float logits[beacon::A];
    int best=beacon::evaluate(f,r,logits,tr.w);
    float hi=logits[best],sum=0;
    for(auto& z:logits){z=std::exp(z-hi);sum+=z;}
    float q=float(tr.rng.unit())*sum;int chosen=best;
    for(int k=0;k<beacon::A;++k)if((q-=logits[k])<=0.f){chosen=k;break;}
    const auto& c=episode.test;const auto& g=c.g;
    const V ray=g.p-f.body;
    auto* x=tr.record(tr.n++);
    std::memcpy(x,f.x,32*sizeof(float));
    x[32]=float(ray.len()/75.);x[33]=float(g.v.dot(ray.norm())/6.);
    x[34]=float(border(g.p)/130.);x[35]=float(clip(g.depth()));
    x[36]=float(g.tick/(24.*Hz));x[37]=float(c.party-1);
    if(c.party==2){
        const V delta=g.p-g.hunt.actors[1-who].p;
        x[38]=float(delta.len()/75.);x[39]=float(g.v.dot(delta.norm())/6.);
    }
    x[40]=float(chosen);x[41]=std::log(logits[chosen]/sum);x[42]=1.f;
    x[43]=-.006f;x[44]=float(g.tick);x[45]=float(r.decisions==0);
    return chosen;
}
}
extern "C" __declspec(dllexport) void setup(){world.init();}
extern "C" __declspec(dllexport) void parity(const float* w,const float* x,float* result,int n){
    beacon::Trail r{};
    for(int j=0;j<n;++j){
        beacon::Frame f;std::copy_n(x+32*j,32,f.x);
        beacon::evaluate(f,r,result+j*25,w);
    }
}
extern "C" __declspec(dllexport) void play(const float* w,float* buffer,int count,unsigned seed,float* results){
    #pragma omp parallel for num_threads(6) schedule(dynamic)
    for(int i=0;i<count;++i){
        JourneyRoll session;auto& c=session.test;
        unsigned key=seed+i*17431u;
        c.begin(world,key,(key/7)%7,0,true);
        auto& g=c.g;auto& h=g.hunt;
        if(c.style!=5&&c.style!=6&&key%4==0){
            auto& a=h.actors[0];assignTraits(a,HWind);a.sealed=1;a.hp=a.maxHp;a.qi=a.maxQi;
            ground::place(g,a,a.p,false,2.);
        }
        h.chooseRoute=sample;h.trial=&session;
        for(int j=0;j<c.party;++j)session.member[j]={w,buffer+(2*i+j)*T*46,Random{key*531341u+unsigned(j)*31u+17u},0};
        int hit=-1,holding=0;
        for(int t=0;t<c.until&&!g.ended();++t){
            g.run(c.control(t));
            if(hit<0&&h.damageAt>=0)hit=t;
            if(h.prismHolder()>=0)++holding;else holding=0;
            if(holding>=120||(!g.alive()&&t>hit+300))break;
        }
        results[4*i]=float(hit>=0);results[4*i+1]=float(holding>=120);
        results[4*i+2]=float(g.ended());results[4*i+3]=float(g.falls>0);
        for(int j=0;j<c.party;++j){
            auto& tr=session.member[j];if(!tr.n)continue;
            const float credit=c.party>1&&h.actors[j].stats.dealt==0?.66f:1.f;
            float* end=tr.record(tr.n-1);
            end[43]+=credit*((hit>=0?.8f:0.f)+(g.falls&&hit>=0?.3f:0.f)+(holding>=120?1.f:0.f))
                -(g.ended()?.85f:hit<0?.32f:0.f)-(h.actors[j].live()?0.f:.42f);
        }
    }
}
