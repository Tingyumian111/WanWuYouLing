#include "Waymarks.h"
namespace valley {
// No structures on this watershed. Legacy rehearsal routes still link these queries.
bool wayClear(V,double){return false;}
bool wayBridge(V){return false;}
double wayFloor(const Basin&,V,double ground){return ground;}
bool wayBlocked(const Basin&,V,double,double,double){return false;}
void waySlide(const Basin&,V&,double,double){}
}
