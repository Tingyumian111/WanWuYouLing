// Accelerated one-second route decisions. No combat animation or weapon
// simulation here. Full game hit / loot tests run separately in Valley.cpp.
#include "Beacon.h"
#include <cstring>
using namespace valley;
using namespace valley::beacon;
namespace {
struct Runner { V p{}, v{}; double speed=0,reach=0; Fix fix{}; Frame frame{}; };
struct Match {
    Random rng;
    V prey{},velocity{},bank{},bend{};
    double pace=0,turn=0,depth=0,width=0,edge=0,hide=0;
    int tick=0,phase=0,turnAt=0,group=1;
    int windup[2]{},cool[2]{};
    bool swing=false;
    Runner pack[2]{};
    double wet(V p)const {
        return width==0?0.:clip((width-std::abs(p.dot(bank)-depth))*.6);
    }
    void begin(unsigned seed,int stage,int count){
        *this={};group=count;rng.state=seed|1u;
        swing=stage>=4;
        for(int j=0;j<7;++j)rng.next();
        const double heading=Tau*rng.unit();
        bend=dir(heading);
        const double u=rng.unit();
        pace=stage==0?rng.range(1.,4.9):u<.15?rng.range(1.,4.3):u<.8?rng.range(4.7,5.45):rng.range(5.6,7.5);
        velocity=bend*pace;
        bank=dir(Tau*rng.unit());depth=rng.range(-36.,36.);
        if(stage>=2&&rng.unit()<.54)width=rng.range(3.,15.);
        turnAt=stage<1?40:3+rng.choose(12);
        turn=stage<1?0.:rng.range(-1.75,1.75);
        if(rng.unit()<.22)turn=0.;
        if(stage>=2&&rng.unit()<.13)turn=Pi;
        phase=rng.choose(5); if(stage>0&&rng.unit()<.26){turnAt=40;phase=0;pace=5.17;velocity=bend*pace;}
        edge=stage<2?180.:rng.range(42.,172.);
        hide=stage==0?0.:stage==1?.12:rng.range(.05,.8);
        const double theta=heading+(stage>0&&rng.unit()<.48?
            (rng.unit()<.5?1.:-1.)*rng.range(1.05,2.15):rng.range(-Pi,Pi));
        for(int j=0;j<count;++j){
            auto& a=pack[j]; bool card=stage>=2&&rng.unit()<.23;
            a.speed=card?rng.range(3.04,3.77):rng.range(6.56,7.36);
            a.reach=card&&rng.unit()<.52?rng.range(15.,20.):stage==0?4.:rng.range(2.1,3.25);
            const double far=stage==0?18.:stage==1?43.:stage==2?64.:rng.range(35.,107.);
            if(swing&&!card)a.reach=1.73;
            a.p=dir(theta+(j?rng.range(-1.22,1.22):0.))*rng.range(a.reach+4.,far+a.reach);
        }
    }
    void observe(float* x,float* priv){
        for(int j=0;j<group;++j){
            auto& a=pack[j];const auto& friendA=pack[1-j];auto& f=a.frame;
            f={};
            V dp=prey-a.p;
            const bool visible=dp.len()<30.&&(dp.len()<6.||rng.unit()>=hide);
            if(visible)a.fix.see(prey,velocity,tick*60);
            else if(tick%3==0)a.fix.pulse(a.p,prey,tick*60);
            bool near=group==2&&(a.p-friendA.p).len()<28.&&rng.unit()>.18;
            f.sense(a.fix,tick*60,a.p,a.v,a.speed,a.reach,friendA.p,friendA.v,near,edge-a.p.dot(bend));
            f.fan([&](V p,V d,double r){
                const double w=(wet(p+d*(.4*r))+wet(p+d*(.7*r))+wet(p+d*r))/3.;
                return clip((a.speed<4.?.04:.85)*w+(rng.unit()<.04?.25:0.));
            });
            std::memcpy(x+j*N,f.x,N*sizeof(float));
            // Central value function only. These eight fields never reach the actor.
            float* b=priv+j*8;
            b[0]=float(dp.len()/75.);b[1]=float(velocity.dot(dp.norm())/6.);
            b[2]=float((edge-prey.dot(bend))/130.);b[3]=float(wet(prey));
            b[4]=float(tick/24.);b[5]=float(group-1);
            b[6]=group==2?float((prey-friendA.p).len()/75.):0.f;
            b[7]=group==2?float(velocity.dot((prey-friendA.p).norm())/6.):0.f;
        }
    }
    bool move(int* choice,float* out,int end){
        V path[2];bool touched[2]{};
        for(int j=0;j<group;++j)path[j]=pack[j].frame.heading(choice[j]);
        for(int s=0;s<6;++s){
            prey+=velocity*((1.-.50*wet(prey))/6.);
            for(int j=0;j<group;++j){
                auto& a=pack[j];
                if(cool[j]>0)--cool[j];
                if(windup[j]>0){
                    if(!--windup[j]){
                        touched[j]|=(prey-a.p).len2()<sq(a.reach+1.09);
                        cool[j]=4;
                    }
                    a.v={};
                }else{
                    a.v=path[j]*(a.speed*(1.-(a.speed>4.?.45:0.)*wet(a.p)));
                    a.p+=a.v/6.;
                    if(swing&&a.reach<4.){
                        if(!cool[j]&&(prey-a.p).len2()<sq(a.reach+.72))windup[j]=2;
                    }else touched[j]|=(prey-a.p).len2()<sq(a.reach);
                }
            }
        }
        ++tick;
        const bool hit=touched[0]||touched[1];
        const bool terminal=hit||tick>=end||prey.dot(bend)>edge;
        for(int j=0;j<group;++j)
            out[j]=-.008f+(hit?(group==2?.65f+.35f*float(touched[j]):1.f):terminal?-.6f:0.f);
        if(tick==turnAt)velocity=turn==0?velocity:valley::turn(velocity,turn);
        if(phase==2&&tick%4==1)velocity=valley::turn(velocity,rng.range(-.55,.55));
        if(phase==3&&tick==turnAt+2)velocity=bend*pace;
        if(phase==4&&tick==turnAt+1)velocity=velocity*.23;
        if(phase==4&&tick==turnAt+3)velocity=velocity.norm()*pace;
        return terminal;
    }
};
std::vector<Match> m;
}
extern "C" __declspec(dllexport) void reset(int n,unsigned seed,int stage,int group,float* x,float* priv){
    m.resize(n/group);
    for(int i=0;i<int(m.size());++i){
        auto& env=m[i];
        env.begin(seed+i*0x65db7137u,stage,group);
        env.observe(x+i*group*N,priv+i*group*8);
    }
}
extern "C" __declspec(dllexport) void step(int* choice,float* x,float* priv,float* reward,float* done,int end,int stage){
    for(int i=0;i<int(m.size());++i){
        auto& env=m[i];
        int k=i*env.group;
        bool stop=env.move(choice+k,reward+k,end);
        for(int j=0;j<env.group;++j)done[k+j]=float(stop);
        if(stop)env.begin(env.rng.next(),stage,env.group);
        env.observe(x+k*N,priv+k*8);
    }
}
