#pragma once
#include "Basin.h"
namespace valley {
// The trail follows the left bank until the wide gravel ford, then climbs up
// the far bank towards the cirque. All distances are metres.
inline double towpath(double x){
    const double a=riverY(x)-width(x)-3.12+.88*std::sin(.258*x)-1.94*bell((x+49.)/5.);
    const double b=riverY(x)+width(x)+2.74+1.04*std::sin(.227*x);
    return blend(a,b,smooth(-16.,5.8,x));
}
inline V walkline(double x){return {x,towpath(x)};}
inline double trackBearing(double x){return std::atan((towpath(x+1.65)-towpath(x-1.65))/3.3);}
inline double bankDist(V p){return std::abs(p.y-riverY(p.x))-width(p.x);}
inline double roadDist(V p){return (p.y-towpath(p.x))*std::cos(trackBearing(p.x));}
inline V roadSide(double x,double d){return walkline(x)+dir(trackBearing(x)).side()*d;}
// A compact, switchback-like detour under the high canopy, rejoining just before the ford.
// Cardinal spline parameter, independent of the frame rate. The path is sampled in world space.
inline V glade(double t){
    const V k[]={walkline(-30.8),{-27.5,-12.3},{-27.3,-17.6},{-29.3,-22.1},
        {-27.6,-27.7},{-23.1,-30.35},{-17.6,-31.1},{-10.9,-29.55},
        {-7.3,-24.65},{-8.95,-20.25},{-12.4,-15.86},{-12.7,-11.75},walkline(-10.2)};
    t=clip(t,0.,12.);
    const int i=std::min(11,int(t)); const double f=t-i;
    V a=k[std::max(0,i-1)],b=k[i],c=k[i+1],d=k[std::min(12,i+2)];
    return b+((c-a)+(a*2.-b*5.+c*4.-d)*f+(-a+b*3.-c*3.+d)*(f*f))*(f*.5);
}
inline double gladeBearing(double t){return (glade(t+.19)-glade(t-.19)).angle();}
inline double detour(V p,double* where=nullptr){
    if(p.x < -44. || p.x > 10. || p.y < -48. || p.y > 3.)return 100.;
    static const auto nodes=[](){
        std::array<V,97> pts{};
        for(int i=0;i<=96;++i)pts[i]=glade(i*.125);
        return pts;
    }();
    double best=1.e8,t=0.;
    for(int i=0;i<96;++i){
        const V d=nodes[i+1]-nodes[i],v=p-nodes[i];
        const double along=clip(v.dot(d)/d.len2());
        const double e=(v-d*along).len2();
        if(e<best){best=e;t=(i+along)*.125;}
    }
    if(where)*where=t;
    return std::sqrt(best);
}
inline double trailDist(V p){return std::min(std::abs(roadDist(p)),detour(p));}
// Reserve a small clearing for the apple tree and its fallen fruit.
// The trunk itself grows closer to the water than the clearing centre.
inline V orchardClearing(){return roadSide(-50.3,2.22);}
inline V orchard(){return roadSide(-50.3,3.08);}
inline V lode(){return roadSide(-34.8,-2.5);}
}



