// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/audio/event_queue.hpp"
#include "vendor/pulso/common/include/pm/engines/strike/surface.hpp"
#include "vendor/pulso/common/include/pm/engines/strike/excitation.hpp"

namespace foundry {
// Preserve the existing meter and editor codes. Physical order around the
// shell is Front -> Bend -> Side, independent of storage order.
struct Areas {
    enum Face : unsigned char { classic, front, side, bend };
};
using Contact=pm::engines::strike::Point<Areas::Face,3>;
using SurfaceStrike=pm::engines::strike::Strike<Contact>;
using Auditions=pm::audio::EventQueue<SurfaceStrike,32>;

constexpr int areaCC(Areas::Face face){
    return face==Areas::side?127:face==Areas::bend?64:0;
}
inline void aimControl(Contact& p,int cc,unsigned char value){
    if(cc==20||cc==121){p={};return;}
    if(cc==104)p.face=value<43?Areas::front:value<85?Areas::bend:Areas::side;
    if(cc==102||cc==103){
        if(p.face==Areas::classic)p.face=Areas::front;
        (cc==102?p.x:p.y)=value;
    }
}

// The playable sheet spans 1.81 of the shell's 1.99 model units.
// Its first .09 units are the rolled lip, continuous across all three areas.
inline double lipOverlap(Contact p,double lengthMm,double diameterMm,double radiusMm,double angle){
    if(p.face==Areas::classic)return 0.;
    double clearance=(1.81*p.y/127.-.09)*lengthMm/1.99;
    double reach=radiusMm+.5*diameterMm/std::max(.35,std::cos(angle));
    return pm::engines::strike::edgeOverlap(clearance,reach);
}
} // namespace foundry
