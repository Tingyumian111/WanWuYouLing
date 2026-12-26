#pragma once
#include "Basin.h"

namespace valley {
struct Trip;
struct HuntActor;

// Small, per-body navigation memory. No process-wide route, random state or
// observations are shared between environments running on different threads.
struct HuntNav {
    double wet=0.,slope=0.;        // local depth in m and signed grade of the last step
    V steer{},goal{},pivot{};
    double hold=0.,side=0.,trapped=0.,attempted=0.;
    // Only used if local steering fails. Encodes a short detour in the
    // small, temporary search grid around pivot, in reverse order.
    std::array<uint8_t,16> around{};
    int turns=0;
    bool caveGoal=false;
};
struct HuntSite { int type=0; V p{}; bool inside=false; };

namespace ground {
// World z in metres. The caller owns facing, identity, stats and action timing.
double height(const Trip& g,V p,bool inside,int type);
double eye(const HuntActor& a);
bool place(const Trip& g,HuntActor& a,V at,bool inside=false,double spread=0.);

bool line(const Trip& g,V a,double eyeZ,bool caveA,V b,double targetZ,bool caveB,
          bool foliage,int ignoreNode=-1);
// Swept core of a projectile. Both endpoints use absolute Z, in metres.
// Unlike sight this includes the endpoints and ignores leaves and brush.
bool projectileClear(const Trip& g,V a,double az,bool ac,V b,double bz,bool bc);
bool sees(const Trip& g,const HuntActor& a,V p,double z,bool inside,bool foliage=true,
          int ignoreNode=-1);

// Eight pairs, starting forward and rotating clockwise through the actor's
// right side. Each pair gives free travel / 5 m and grade clamped to +/-0.75
// (-1 means water). Call at policy frequency, not each animation frame.
void sense(const Trip& g,const HuntActor& a,float* out16);

// A move can steer around obstacles; push is a swept straight-line displacement.
// Both update p, h, inside, v and nav. False means no displacement this frame.
bool move(const Trip& g,HuntActor& a,V target,bool targetInside,double speed,double dt);
bool push(const Trip& g,HuntActor& a,V delta,double dt);
std::vector<HuntSite> spawn(const Trip& g,uint32_t seed);
}
}
