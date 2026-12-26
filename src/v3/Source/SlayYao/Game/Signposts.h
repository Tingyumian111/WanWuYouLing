#pragma once
#include "Basin.h"

namespace valley::ways {
// An arm points along the outgoing trail, not the straight line to the landmark.
// Bearings are clockwise from +X (north), in degrees. Both faces share the cut.
struct Finger {
    const char16_t* name;
    double bearing;
    int count()const{int n=0;while(name[n])++n;return n;}
    V axis()const{return dir(bearing*Pi/180.);}
    static constexpr double pitch=.219,tail=.177,depth=.036,half=.151,point=.151;
    double neck()const{return .151+pitch*count();}
};
struct Signpost {
    V p;
    Finger upper,lower;
    static constexpr double top=1.921,low=1.525,cap=2.286;
};
inline constexpr Signpost signs[]={
    // The creek and ridge routes split just round the first bend.
    {{-58.16,-5.77},{u"望岚亭",-99.},{u"飞白滩",9.}},
    // Windward ridge and the upper saddle.
    {{-79.52,-112.83},{u"望岚亭",-29.},{u"半月关",-137.}},
    {{92.28,-154.69},{u"悬索桥",53.},{u"望岚亭",-164.}},
    // Lower timber bridge, west and east abutment forks.
    {{-146.05,-41.94},{u"半月关",-56.},{u"芦花汀",-163.}},
    {{-143.24,-6.63},{u"残驿",100.},{u"雾林溪谷",-31.}},
    // The inn road and the eastern trail through the limestone needles.
    {{-168.27,170.11},{u"杏岭草甸",-172.},{u"枕溪桥",-68.}},
    {{-74.57,130.43},{u"石笋林",71.},{u"残驿",132.}},
    {{14.08,180.17},{u"石笋林",104.},{u"栖云塔",18.}},
    // The northern bridge has routes to the island along either bank.
    {{177.03,41.56},{u"镜湖心",6.},{u"雪脊口",-76.}},
    {{176.95,78.67},{u"栖云塔",95.},{u"镜湖心",-37.}}
};
}

