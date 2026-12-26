#pragma once
#include "Basin.h"

namespace valley {
// Metres throughout. These two angles are degrees for FRotator(Pitch,Yaw,Roll).
struct ContactTilt { double pitch=0, roll=0; };
ContactTilt contactTilt(const Basin&,const Prop&);

// Resolve after placement / scaling, before binning. Never raises buried stone.
void settleWood(const Basin&,Prop&);
void settleStone(const Basin&,Prop&);
double contactSpan(const Basin&,const Prop&);

// Highest surface under a vertical line or circular pad. Does not include terrain.
double rockFloor(const Basin&,V p,double pad=0);
bool propBlocked(const Basin&,const Prop&,V p,double base,double tall,double r);
void slideTrunks(const Basin&,V& p,double foot,double r);
}

