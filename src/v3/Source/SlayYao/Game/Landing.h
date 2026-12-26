#pragma once
#include "Trail.h"

namespace valley {
// Search the same physical floor that will support the player.
inline bool landingSite(const Trip& g,V requested,V& result){
    const Basin& world=*g.terrain;
    requested=limit(requested,2.25);
    auto clear=[&](V p,double grade,double pad,bool shrubs){
        if(border(p)<1.3)return false;
        if(g.inside?!lake::passage(p,pad+.28):lake::shaft(p,-.55))return false;
        const double h=g.height(p);
        if(g.fieldTrip)for(const auto& n:g.nodes)
            if(g.local(n)&&n.solid()&&(n.p-p).len2()<sq(n.rad+pad+.19))return false;
        if(!crossing(p)&&world.wet(p)>.04&&lake::level(p)-h>.15)return false;
        if(world.blocked(p,h+.04,1.87,pad,shrubs))return false;
        for(V d:{V{.36,0.},V{-.36,0.},V{0.,.36},V{0.,-.36}}){
            if(std::abs(g.height(p+d)-h)>.36*grade)return false;
        }
        return true;
    };
    // The golden angle keeps samples isotropic. Down-weight exposed cliff
    // shelves by preferring a level patch before trying a steeper fallback.
    if(clear(requested,.69,.52,true)){result=requested;return true;}
    for(int pass=0;pass<2;pass++){
        const double spacing=pass==0?.57:1.04;
        const int samples=pass==0?284:2840;
        for(int k=1;k<=samples;k++){
            V p=requested+dir(k*2.3999632297)*(spacing*std::sqrt(double(k)));
            if(clear(p,pass==0?.73:1.19,pass==0?.55:.4,pass==0)){
                result=p;return true;
            }
        }
    }
    return false;
}
}


