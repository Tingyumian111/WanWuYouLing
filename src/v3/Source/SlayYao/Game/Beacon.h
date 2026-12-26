#pragma once
#include "Basin.h"

// Bearing-relative observations are shared by the offline runner and game.
// No player intent, next turn, predicted position or suggested cutoff point.
namespace valley::beacon {
constexpr int N=32,H=32,A=25,Still=24,Period=180;
struct Fix {
    V spot{},motion{};
    int at=-10000,previous=-10000;
    bool eyes=false;
    // A single sample, binned at the receiver, never a reference to a carrier.
    void pulse(V from,V source,int now){
        V u=source-from;
        double range=u.len();
        double bin=range>80.?8.:4.,turns=range>80.?48.:64.;
        V q=from+dir(std::round(u.angle()*turns/Tau)*(Tau/turns))*
            ((std::floor(range/bin)+.5)*bin);
        int dt=now-at;
        motion=dt>=60&&dt<=Period+42?(q-spot)*(60./dt):V{};
        previous=at;spot=q;at=now;eyes=false;
    }
    void see(V source,V speed,int now){
        previous=at;spot=source;motion=speed;eyes=true;at=now;
    }
};
struct Frame {
    V body{},axis{};
    float x[N]{};
    void sense(const Fix& fix,int now,V p,V v,double speed,double reach,
               V mate,V mateSpeed,bool ally,double edge,bool blank=false){
        body=p;
        const V ray=fix.spot-p;
        const double d=ray.len();
        axis=d<.01?V{1.,0.}:ray/d;
        const V side=axis.side();
        auto put=[this](int i,double z){x[i]=float(clip(z,-1.,1.));};
        put(0,d/80.);put(1,d/24.);put(2,(now-fix.at)/180.);
        put(3,fix.eyes&&now==fix.at);put(4,(speed-5.)/2.5);put(5,reach/20.);
        // A pulse's motion estimate is supplied once. Retention is learned.
        const bool fresh=now-fix.at<60&&(!blank||(now==fix.at&&fix.eyes));
        if(fresh){put(6,fix.motion.dot(axis)/6.);put(7,fix.motion.dot(side)/6.);}
        put(8,v.dot(axis)/7.);put(9,v.dot(side)/7.);put(10,edge/60.);put(11,ally);
        if(ally){
            put(12,(mate-p).dot(axis)/25.);put(13,(mate-p).dot(side)/25.);
            put(14,mateSpeed.dot(axis)/7.);put(15,mateSpeed.dot(side)/7.);
        }
    }
    // Probe short and long runs in 8 directions without inspecting units.
    template<class Terrain> void fan(Terrain cost){
        V d=axis;
        for(int i=0;i<8;++i){
            x[16+i]=float(cost(body,d,10.));
            x[24+i]=float(cost(body,d,25.));
            d=(d+d.side())*.7071067811865475;
        }
    }
    V heading(int action)const{
        return action<0||action>=Still?V{}:turn(axis,action*(Tau/Still));
    }
};
struct Trail {
    Fix fix{};
    float memory[H*2]{};
    V goal{};
    int next=0,choice=-1,until=-1;
    int sampled=-10000;
    bool following=false;
    double aimOffset=0.;
    int decisions=0;
};
int decide(const Frame& f,Trail& brain,float* raw=nullptr);
// Last stride. Seven angular bins for each legal family of movement,
// bite or pounce. Neither the aiming nor the move has a live target lock.
constexpr int Inputs=16,Width=32,Options=21;
struct LastStep {float x[Inputs]{};};
int commit(const LastStep& state,float* scores=nullptr,const float* net=nullptr);
#if defined(BEACON_LAB)
int evaluate(const Frame& f,Trail& brain,float* raw,const float* weights);
#endif
}
