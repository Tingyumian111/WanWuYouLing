#pragma once
#include "Basin.h"
namespace valley::lake {
inline constexpr V centre{0.,183.},gate{0.,127.},vent{7.,185.};
inline constexpr double water=17.,base=22.,mouth=128.;
inline double shore(V p){
    V q=p-centre;
    if(std::abs(q.x)>310.||std::abs(q.y)>222.)return -100.;
    V v{q.x/231.,q.y/151.};
    const double a=v.angle();
    const double bend=.036*std::cos(3*a+.22)+.022*std::sin(6*a+.84)+.013*std::cos(11*a-.36);
    return 151.*(1.+bend*smooth(-1.,-.56,std::sin(a))-v.len());
}
inline double island(V p){
    V q=p-centre;double a=q.angle();
    return 99.+6.*std::cos(3.*a+.67)+4.*std::sin(5.*a+1.)+2.6*std::sin(9.*a)-q.len();
}
inline double level(V p){return shore(p)>-2.?water:pool(p.x);}
inline bool shaft(V p,double inset=0.){
    return std::abs(p.x-vent.x)<2.-inset&&std::abs(p.y-vent.y)<2.-inset;
}
inline bool aperture(V p){
    return (p.y>mouth&&p.y<mouth+1.&&std::abs(p.x)<3.)||shaft(p);
}
// An east-facing gallery widens into a natural chimney. Wall profiles are
// shared by the renderer, view sweep, projectiles and the walking surface.
inline double half(double y){
    return 3.+.58*std::sin((y-128.)*.33)+.29*std::sin((y-128.)*.77)
        +smooth(156.,178.,y)*(16.+1.4*std::sin(y*.48))-smooth(189.,201.,y)*13.;
}
inline double offset(double y){return smooth(128.,136.,y)*smooth(178.,153.,y)*(1.65*std::sin(.247*y)-.54);}
inline bool passage(V p,double margin=0.){
    return p.y>=mouth&&p.y<=201.-margin&&std::abs(p.x-offset(p.y))<half(p.y)-margin;
}
inline double bed(V p){
    double a=smooth(129.,145.,p.y);
    return base+a*(.78*std::sin((p.y-128.)*.165)+.14*std::cos(.5*p.x+.2*p.y)
        +.072*std::sin(.39*p.y-.81*p.x)+.62*bell((p-centre).len()/4.3));
}
inline double ceiling(V p){
    double w=(p.x-offset(p.y))/half(p.y);
    return bed(p)+6.9+12.3*smooth(158.,177.,p.y)-sq(w)*(1.45+7.*smooth(156.,176.,p.y))+
        .57*std::sin(p.y*.68+p.x*.7)+.55*std::cos(.97*p.x-.34*p.y);
}
inline V confine(V p){
    p.y=std::min(200.32,p.y);
    if(p.y>=mouth-.8){double w=half(p.y)-.61;p.x=clip(p.x,offset(p.y)-w,offset(p.y)+w);}
    return p;
}
inline V vein(int i){
    double a=Tau*(i+(i==11?.565:.23))/15.;
    return centre+dir(a)*(74.+7.*std::sin(2.36*i)+2.6*std::cos(i*5.33));
}
inline bool bare(V p,double pad){
    if(shore(p)<-1.)return false;
    double r=(p-centre).len();
    if(r<57.+pad||(p.y<=137.&&std::abs(p.x)<5.+pad&&p.y>73.)||island(p)<1.6+pad)return true;
    for(int n=0;n<15;++n)if((p-vein(n)).len2()<sq(3.25+pad))return true;
    return false;
}
}
