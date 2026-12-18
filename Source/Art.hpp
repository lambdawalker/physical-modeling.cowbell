// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/art/include/pulso/art/cowbells.hpp"

namespace foundry {
using pulso::art::W;
using pulso::art::H;
using pulso::art::Vertex;
using pulso::art::cowbells::Pose;
using pulso::art::cowbells::Mesh;
using pulso::art::cowbells::swing;
// The output meter encodes a signed delta spanning the full 54 dB range.
inline void applyResponse(Pose& pose,unsigned code){
    pose.response(code);
    pose.level=(int(code>>16)-128)*(54.f/127);
}
} // namespace foundry
