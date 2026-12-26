#pragma once
#include <vector>

namespace valley {
inline constexpr int HuntInputs=168, HuntActions=18, HuntMemory=32, HuntStride=12;
inline constexpr int HuntParameters=3*HuntMemory*(HuntInputs+HuntMemory+2)+HuntActions*(HuntMemory+1);
inline constexpr int HuntPolicyBytes=32+4*HuntParameters;

// One set of immutable weights is shared by all actors of a family.
// Recurrent state belongs to the individual and is reset at spawn.
struct HuntObs {
    float x[HuntInputs]{}, mask[HuntActions]{};
};
struct HuntBrain {
    float memory[HuntMemory]{};
};
struct HuntPolicy {
    bool load(const unsigned char* data,int bytes);
    bool valid()const;
    // Raw logits, before the legal-action mask and temperature are applied.
    bool infer(const HuntObs& obs,HuntBrain& brain,float* logits)const;
    int pick(const HuntObs& obs,HuntBrain& brain,float random01,float temperature=.72f)const;
private:
    std::vector<float> weights;
};
}
