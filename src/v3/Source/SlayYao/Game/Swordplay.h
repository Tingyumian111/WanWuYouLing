#pragma once
#include "Basin.h"
namespace valley {
struct Trip;
struct Controls;
enum class FormSword : uint8_t {
    Idle, Downstroke, Backhand, Point, Sweep, Chase, Cross, Rising, Cleave,
    SkyCut, Plunge, Reversal, SlipCut, Guarding, Coil, Evade, Recoil, Hew, Crush, Gale,
    StreamOut, StreamBack, Orbit, Count
};
enum class RequestSword : uint8_t { None, Light, Heavy, Evade, Leap };
struct SwordPose {
    // Wrist goals (player space in m), blade azimuth/elevation, blade bank,
    // torso rotation/lean/side in degrees, pelvis compression & lead foot shift.
    double x=.104,y=.291,z=.962,az=60,el=-27,bank=4;
    double lx=.218,ly=-.256,lz=1.13;
    double twist=11,lean=5,tilt=0,sink=.026,step=-.087;
};
struct SwordMove {
    const char* label;
    int load,hit,pass,link,total;
    double reach,multiplier;
    SwordPose prep,meet,finish;
};
struct BladePoint {
    V xy;double z=0;
};
struct BladeLine {
    BladePoint grip,tip;
};
// A live rig can supply the actual centre of the grip and tip for each
// fixed simulation tick. Headless logic tests can still run without UE.
struct BladeSampler {
    virtual BladeLine measureBlade(const Trip& state)=0;
    virtual ~BladeSampler()=default;
};
struct Swordplay {
    bool enabled=false,drawn=false,pinned=false,lock=false,training=false,returnFire=false;
    bool scored=false,perfect=false,airSpent=false,secondStep=false,charged=false,swift=false;
    int entry=-200,until=-100,linkUntil=-100,counterUntil=-100,evaded=-200,jumpAt=-200;
    int readyJump=-200,groundTick=-200,sinceTakeoff=-200,evadeReady=-200,unsheathe=-200;
    int leafAt=-500;
    bool leafUsed=false;
    int postIndex=-1,sentryAt=-1,sentryStrike=-200,stunUntil=0,flash=-200,sting=-200,guardAt=-200;
    int cleanBlocks=0,cleanSteps=0,received=0,chain=0,series=0,lastSuccess=-500;
    double heavyPower=0,lastSpeed=0,accel=0,desiredYaw=0,focusYaw=0;
    double sentryReach=1.61;
    V dodgeAxis{},sentryAim{},strideDir{1.,0.};
    FormSword form=FormSword::Idle;
    RequestSword next=RequestSword::None;
    int bufferEnd=-1;
    SwordPose from{},pose{};
    BladeLine edge{},lastEdge{};
    static constexpr double BladeScale=.85,Tip=1.185926*BladeScale,HeavyTip=1.49*.83;
    static constexpr double TrainingClearance=1.075;
    const SwordMove& move()const;
    double clipTime(double tick)const;
    bool swing()const{return move().multiplier>0.;}
    bool stream()const{return form==FormSword::StreamOut||form==FormSword::StreamBack;}
    bool orbit()const{return form==FormSword::Orbit;}
    bool sustained()const{return stream()||orbit();}
    double orbitAngle(double elapsed)const{return Tau*(move().hit-elapsed)/move().total;}
    bool orbitContact(int now,double bearing)const;
    bool weighty()const{return form==FormSword::Hew||move().multiplier>=1.4;}
    bool busy()const{return form!=FormSword::Idle;}
    bool evade()const{return form==FormSword::Evade;}
    bool defending()const{return form==FormSword::Guarding;}
    bool charging()const{return form==FormSword::Coil;}
    bool hurt()const{return form==FormSword::Recoil;}
    bool inArc(int tick)const{return swing()&&tick-entry>=move().load&&tick-entry<=move().pass;}
    double attackWeight(int tick)const;
    double anticipation(int tick)const;
    double warn(const Trip& g)const;
    bool target(const Trip& g)const;
    int age(int tick)const{return tick-entry;}
    SwordPose sample(const Trip& g,double age)const;
    void enter(Trip& g,FormSword m);
    void trainingPost(Trip& g,bool enabled);
    void clear(Trip& g);
    void tick(Trip& g,const Controls& c,BladeSampler* sampler=nullptr);
    void locomotion(Trip& g,const Controls& c);
    void resolve(Trip& g);
};
const SwordMove& technique(FormSword form);
BladeLine swordLine(const SwordPose& pose,V p,double height,double face,double length=Swordplay::Tip);
double stepSpan(double speed,bool duck,double sideways);
}
