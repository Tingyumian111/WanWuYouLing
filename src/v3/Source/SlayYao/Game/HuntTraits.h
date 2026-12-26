#pragma once
#include "Trail.h"
namespace valley {
struct HuntTraits {
    double radius,tall,blood,spirit,stride;
    int gift;
};
// Collision dimensions in metres, stats in the same units as Trip.
// Gifts are carried by the original spawn, not generated again by a promotion.
inline constexpr HuntTraits huntTraits[HForms]={
    {.52,1.36,136,76,6.68,Nothing},
    {.64,1.66,350,192,7.32,Jade},
    {.78,1.94,620,260,7.65,Jade},
    {.44,1.68,120,72,3.04,Nothing},
    {.49,1.78,176,83,3.42,Iron},
    {.50,1.80,216,96,3.48,Thread},
    {.54,1.92,380,196,3.72,Jade},
    {.56,1.98,640,246,4.40,Jade}
};
// Force and spiritual costs are shared by the action masks, training and play.
inline constexpr double BeastForce[HForms]={24.,32.,42.,19.,26.,20.,24.,36.};
inline constexpr double AttackFee[HForms]={2.,3.,4.,4.,4.,6.,8.,6.};
inline constexpr double SpecialFee[HForms]={18.,22.,28.,20.,20.,26.,36.,32.};
inline double huntFee(int k,bool strong){return (strong?SpecialFee:AttackFee)[k];}
struct ContactResponse {
    double ratio,metres;
    int lock;
    explicit ContactResponse(double ratioIn):ratio(ratioIn){
        const double excess=std::max(0.,ratio-1.);
        metres=ratio>0.?std::min(3.,.2*std::min(1.,ratio)+2.*excess):0.;
        lock=std::clamp(int(std::round(excess*30.)),0,27);
    }
};
inline int restClip(int type){return type>=HHeart&&type<=HKing?HHover:HIdle;}
inline int huntGoods(const Node& n){return n.kind==Kind::Chest?n.contents.pouch:n.item;}
inline bool hunterValid(const Trip& g,int i){return i>=0&&i<int(g.hunt.actors.size())&&g.hunt.actors[i].live();}
inline bool validNode(const Trip& g,int i){return i>=0&&i<int(g.nodes.size());}
inline bool guarded(const Trip& g){
    return g.act==Guarding||g.bladeArt.defending()||(g.bladeArt.charging()&&g.kit.armed()==Astra);
}
inline bool rolling(const Trip& g){
    const int t=g.bladeArt.age(g.tick);
    return g.act==Roll||g.act==Lunge||(g.bladeArt.evade()&&t>=2&&t<=17);
}
inline void turnHunter(HuntActor& a,double desired,double maximum){
    a.face=wrapped(a.face+clip(wrapped(desired-a.face),-maximum,maximum));
}
inline void assignTraits(HuntActor& a,int type){
    const HuntTraits& s=huntTraits[type];
    a.type=type;a.radius=s.radius;a.height=s.tall;a.maxHp=s.blood;a.maxQi=s.spirit;
}
void beastDrop(Trip& g,const HuntActor& a,V near,int item,int n=1);
void huntRing(Trip& g,int index,int kind,V p,double h,double r,V axis={});
}

