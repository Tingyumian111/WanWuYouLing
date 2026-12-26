#pragma once
#include "Trail.h"

// Locations, input timing and lengths for a deterministic offscreen tour.
// Simulation, animation and audio are those of a normal ground session.
namespace valley::highlandTake {
struct Scene {int frames; V at; double angle;};
inline constexpr Scene path[]={
    {144,{274.,-20.},-1.814},                      // lake
    {270,{175.,46.75},Pi*.5},                      // suspension bridge
    {248,{-161.,-152.},Pi},                        // moon gate
    {210,{207.50,-267.36},2.75762021815},           // rock and steep bank
    {288,{50.,-229.},Pi*.5},                        // sparring under the eaves
    {238,{221.65,-194.55},.64},                     // ridge
    {162,{212.2773,-184.2997},-2.128}               // overlooking the pass
};
inline Controls keys(const Trip& g,int scene,int k){
    Controls c{};
    const auto& f=g.bladeArt;
    c.aim=path[scene].angle;c.walk=true;
    auto held=[&](int lo,int hi){return lo<=k&&k<hi;};
    auto taps=[&](std::initializer_list<int> seq){
        for(int n:seq)if(n==k)return true;
        return false;
    };
    switch(scene){
        case 0:break;
        case 1:
            if(held(7,239))c.wish={0.,1.};
            c.walk=k<34||k>=218;
            c.jump=taps({76,97});c.press=k==111;c.draw=k==236;
            break;
        case 2:
            c.draw=k==3;
            c.press=taps({39,58,76,98,151,172,193});
            c.power=k==205;c.powerHeld=held(205,210);break;
        case 3:
            c.walk=false;
            if(k>=6)c.wish=dir(c.aim);
            break;
        case 4:
            c.training=k==0;
            c.spar=k==1;
            c.guard=held(78,94);c.press=k==97;
            if(f.returnFire&&k>132&&k<249&&f.sentryAt-g.tick==6){
                c.dash=true;c.wish=dir(c.aim).side();
            }
            if(k>156&&f.cleanSteps>0&&g.tick-f.flash==12)c.press=true;
            break;
        case 5:
            c.draw=k==8;
            c.jump=k==31;c.power=taps({54,139});c.powerHeld=held(139,184);break;
        case 6:
            c.draw=taps({2,54});break;
    }
    return c;
}
}
