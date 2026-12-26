#pragma once
#include "Basin.h"
namespace valley {
struct Glen;
namespace ways {
// Metres, ground anchors in XY. Building tops are relative to sampled ground.
inline constexpr V summit{50.,-223.},moon{-158.,-152.},pagoda{191.,147.},posthouse{-166.,174.};
struct Span {
    double x,y0,y1,half;
    bool suspension;
    double length()const{return y1-y0;}
    double mid()const{return .5*(y0+y1);}
    double railing()const{return half-.122;}
    double deck(const Basin& b,double y)const{
        const double t=clip((y-y0)/length()),bow=4.*t*(1.-t);
        return blend(b.z({x,y0}),b.z({x,y1}),t)+.033+
               (suspension?bow*(.16-.55*bow):.92*bow);
    }
};
inline constexpr Span spans[]={{-145.,-35.,-13.,1.58,false},{175.,44.,72.,1.47,true}};
inline constexpr double platform=.408,pillar=2.035,rim=2.63;
inline constexpr double archCentre=1.40,archRadius=1.94,ring=2.34;
inline double gateOpening(double height){
    return std::sqrt(std::max(0.,sq(archRadius)-sq(height-archCentre)));
}
// Heights of individual pieces of the ruined inn, including openings left
// clear under the old lintel. The mason and the camera use this same plan.
struct Wall {
    double x0,y0,x1,y1,thickness;
    int rows;
    V centre()const{return {.5*(x0+x1),.5*(y0+y1)};}
    V half()const{return {.5*(std::abs(x1-x0)+thickness),.5*(std::abs(y1-y0)+thickness)};}
};
inline constexpr double course=.302;
inline constexpr Wall house[]={
    {-4.26,1.96,-2.40,1.96,.50,9},{-2.38,1.96,-.06,1.96,.50,7},
    {-.05,1.96,1.24,1.96,.50,4},{1.25,1.96,2.35,1.96,.50,2},
    {2.35,1.96,4.18,1.96,.50,1},{-4.26,-1.85,-4.26,1.96,.50,8},
    {-4.26,-1.85,-1.03,-1.85,.50,8},{1.04,-1.85,1.92,-1.85,.50,8},
    {1.92,-1.85,2.99,-1.85,.50,5},{2.99,-1.85,4.18,-1.85,.50,2},
    {4.18,-1.85,4.18,-.83,.50,1},{4.18,1.17,4.18,1.96,.50,1}
};
}
bool wayClear(V p,double radius=0.);
bool wayBridge(V p);
double wayFloor(const Basin& b,V p,double terrainZ);
bool wayBlocked(const Basin& b,V p,double base,double tall,double radius);
void waySlide(const Basin& b,V& p,double feet,double radius);
void buildWaymarks(Glen& scene);
}
