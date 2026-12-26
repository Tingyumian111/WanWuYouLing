#include "Valley.h"
using namespace lab;
namespace {
Field world;
constexpr int T=18;
struct Rollout {
    float* x;
    const float* w;
    Random rng;
    int n=0;
};
int pick(void* context,int,const beacon::LastStep& f){
    auto& r=*static_cast<Rollout*>(context);
    float z[21];
    int j=beacon::commit(f,z,r.w);
    if(r.n==T)return j;
    const float hi=z[j];float tot=0.;
    for(auto& a:z){a=std::exp(a-hi);tot+=a;}
    float ticket=float(r.rng.unit())*tot;
    for(int i=0;i<21;++i)if((ticket-=z[i])<=0.f){j=i;break;}
    float* row=r.x+r.n++*20;
    std::copy_n(f.x,16,row);
    row[16]=float(j);row[17]=std::log(z[j]/tot);row[18]=1.f;
    row[19]=-.009f;
    return j;
}
}
extern "C" __declspec(dllexport) void init(){world.init();}
extern "C" __declspec(dllexport) void rollout(const float* w,float* buffer,int batch,unsigned seed,float* stats){
    #pragma omp parallel for num_threads(6) schedule(dynamic,3)
    for(int i=0;i<batch;++i){
        unsigned id=(seed+i*0x976295abu)|1u;
        Random rng{id};
        for(int t=0;t<5;++t)rng.next();
        Trip g=world.start;g.seed=id;
        auto& h=g.hunt;
        const V d=dir(rng.range(-Pi,Pi));
        const int type=rng.unit()<.68?HWolf:HWind;
        for(int n=0;n<16;++n){
            V p=g.vacant({rng.range(-240.,240.),rng.range(-229.,50.)},.9,1.);
            V q=p+turn(d,rng.range(-Pi,Pi))*rng.range(1.1,5.55);
            if(h.add(g,type,q,false,.8)<0)continue;
            g.p=g.safeAt=g.anchor=p;g.h=g.height(g.p);
            break;
        }
        if(h.actors.empty())continue;
        auto& a=h.actors[0];
        a.face=(g.p-a.p).angle();a.v=dir(a.face)*huntPace(a.type);
        if(rng.unit()<.25)a.special=230;
        g.face=g.aim=d.angle();g.v=d*rng.range(2.,5.3);
        Rollout series{buffer+i*T*20,w,Random{rng.next()}};
        h.lastStep=pick;h.trial=&series;
        const int change=rng.unit()<.5?rng.choose(126)+12:250;
        const V bend=turn(d,rng.range(-2.5,2.5));
        for(int k=0;k<T*HuntStride&&!g.ended()&&g.alive();++k){
            Controls c;c.wish=k<change?d:bend;c.aim=c.wish.angle();
            g.run(c);
            if(a.stats.dealt>0.)break;
        }
        if(series.n){
            float& reward=series.x[(series.n-1)*20+19];
            reward+=a.stats.dealt>0.?1.f:-.31f;
            stats[i]=a.stats.dealt>0.?1.f:0.f;
        }
    }
}
