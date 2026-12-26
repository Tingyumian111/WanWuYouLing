#pragma once
#include "Trail.h"
#include "Waymarks.h"
namespace valley {
inline V supportGrade(const Trip& g,V p,double d){
    if(!g.inside)return g.terrain->gradient(p,d);
    V x{d,0},y{0,d};
    return V{g.h0(p+x)-g.h0(p-x),g.h0(p+y)-g.h0(p-y)}*(.5/d);
}
// Height change already contributes to distance. Don't shorten steps again.
// At a lip the toe can move vertically without a stride of horizontal travel.
inline double advanceFeet(const Trip& g,double travelled,double stepLength){
    const double grade=smooth(.16,1.2,std::abs(g.incline));
    const double rate=blend(3.27,g.scaling?2.82:3.03,grade);
    return std::min(travelled/stepLength,rate*Step);
}
}
