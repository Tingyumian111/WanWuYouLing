#pragma once
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <array>
#include <vector>
#include <string>
namespace valley {
constexpr double Pi=3.14159265358979323846,Tau=Pi*2;
inline double clip(double t,double a=0,double b=1){return std::min(b,std::max(a,t));}
inline double ease(double t){t=clip(t);return t*t*(3.-2.*t);}
inline double smooth(double a,double b,double t){return ease((t-a)/(b-a));}
inline double blend(double a,double b,double k){return a+(b-a)*k;}
inline double sq(double a){return a*a;}
struct V {
    double x=0,y=0;
    V operator+(V b)const{return {x+b.x,y+b.y};}
    V operator-(V b)const{return {x-b.x,y-b.y};}
    V operator-()const{return {-x,-y};}
    V operator*(double v)const{return {x*v,y*v};}
    V operator/(double v)const{return {x/v,y/v};}
    V& operator+=(V b){x+=b.x;y+=b.y;return *this;}
    V& operator-=(V b){x-=b.x;y-=b.y;return *this;}
    V side()const{return {-y,x};}
    double len2()const{return x*x+y*y;}
    double len()const{return std::sqrt(len2());}
    double dot(V q)const{return x*q.x+y*q.y;}
    V norm()const{return (*this)/std::max(.000001,len());}
    double angle()const{return std::atan2(y,x);}
};
inline V dir(double a){return {std::cos(a),std::sin(a)};}
inline V turn(V p,double a){auto d=dir(a);return d*p.x+d.side()*p.y;}
inline double wrapped(double a){return std::remainder(a,Tau);}
struct Random {
    uint32_t state=124532;
    uint32_t next(){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
    double unit(){return double(next()>>8)/16777216.;}
    double range(double a,double b){return blend(a,b,unit());}
    V disc(double r){const V d=dir(Tau*unit());return d*(r*std::sqrt(unit()));}
    int choose(int n){return next()%n;}
};
// The playable watershed ends at a broken rim. Land and water continue past it.
constexpr double Edge=462.;
inline double rim(double a){
    return 413.+22.*std::sin(3.*a+.73)+17.*std::sin(5.*a-.92)+8.*std::cos(8.*a+1.1)
            +5.75*std::sin(13.*a+.144)+2.*std::sin(27.*a+1.2);
}
inline double border(V p){return rim(p.angle())-p.len();}
inline V limit(V p,double inset=0){return p.len2()<sq(340.-inset)?p:p.norm()*std::min(p.len(),rim(p.angle())-inset);}
inline double bell(double x){return std::exp(-x*x);}
inline double mound(V p,double x,double y,double sx,double sy){
    return std::exp(-sq((p.x-x)/sx)-sq((p.y-y)/sy));
}
inline double scatter(int ix,int iy){
    uint32_t h=unsigned(ix)*0x75198cefU+unsigned(iy)*0x986aa54fU;
    h^=h>>15;h*=0x83bcfc71U;h^=h>>14;h*=0xe644f521U;h^=h>>19;
    return double(h&0xffffff)/8388608.-1.;
}
double noise(double x,double y);
double fbm(double x,double y,int octaves=4);
double riverY(double x);
double width(double x);
// Leave enough below the bank for erosion and wave crests. Avoid spilling
// the inclined water mesh onto a switchback cut below a rapid.
constexpr double FloodMargin=1.72;
double pool(double x);
// Common surface on the boundary of the fine grid and the distant mesh.
double foothills(V p);
// Arch of the plank crossing on the east ford. The floor, camera and footfalls use
// this same surface. The river and contour map continue underneath.
constexpr double FerryX=-14.,FerryY=76.5,FerryHalf=19.5,FerryW=1.916;
bool wayBridge(V p);
inline bool crossing(V p){return wayBridge(p);}
inline double timberTop(double y){
    double u=clip(std::abs(y-FerryY)/FerryHalf);
    return 10.733+1.63*sq(1.-u*u)+.24*std::cos(u*Pi*.5);
}
enum Zone {Spires,Spring,West,Orchard,Pines,Ford,Shale,Meadow};
enum class Form:int {Fir,Elm,Hedge,Crag,Stone,Stump,Timber,Marker,Post};
struct Prop {
    V pos;double z=0,yaw=0,sx=1,sy=1,sz=1;
    Form kind=Form::Fir;
    int shape=0;
    double radius=0,high=0;
};
struct Soil {
    float h=0,patch=0,path=0,shade=1,gap=18.f;
};
struct Basin {
    // Trail signs are sited after the stand is sampled. They must not
    // change the random sequence selecting trees or river stones.
    bool planting=false;
    // +X is north, +Y east. The physical and rendered surfaces share this metre grid.
    static constexpr int R=520,N=R*2+1,Bin=8,Bins=2*R/Bin+1;
    std::vector<Soil> grid;
    std::vector<Prop> prop;
    std::vector<std::vector<int>> cells=std::vector<std::vector<int>>(Bins*Bins);
    bool preparing=false;
    std::vector<std::vector<V>> roads;
    Soil& at(int x,int y){return grid[(y+R)*N+x+R];}
    const Soil& at(int x,int y)const{return grid[(y+R)*N+x+R];}
    const Soil& nearest(V p)const{return at(int(clip(std::round(p.x),-R,R)),int(clip(std::round(p.y),-R,R)));}
    int index(V p)const{return int(clip((p.x+R)/Bin,0,Bins-1))+Bins*int(clip((p.y+R)/Bin,0,Bins-1));}
    double z(V p)const;
    V gradient(V p,double delta=.65)const;
    double wet(V p)const;
    double floor(V p,double pad=0.)const;
    double roadGap(V p)const;
    void highForest();
    void highlands();
    void caldera();
    void trails();
    Zone zone(V p)const;
    double cover(V p)const;
    bool blocked(V p,double base,double tall,double r,bool foliage=false)const;
    bool visible(V a,double eye,V b,double top,bool foliage=true)const;
    void slide(V& p,double height,double r)const;
    void generate();
    void plant(Prop tree);
    void grove();
    void upperTrail();
    void road(std::initializer_list<V> knots,double size);
    void land();
};
}



