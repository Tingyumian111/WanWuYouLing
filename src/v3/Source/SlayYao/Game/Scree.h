#pragma once
#include "Basin.h"

namespace valley {
// Rock contacts are projected from the scanned geometry. Continue the exposed
// underside down to the bed, so a climber at that projection has a face to run on.
struct Stratum {
    V p;
    double height;
};
constexpr int outcrops=40,tiers=4;
using Apron=std::array<std::array<Stratum,tiers>,outcrops>;
bool foundation(const Basin& w,const Prop& a,Apron& shape);
}
