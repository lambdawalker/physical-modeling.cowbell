// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/ui/painter.hpp"

using Canvas = pm::ui::Canvas<1120, 800>;
namespace ui {
using pm::ui::Rect;
using pm::ui::Track;
using pm::ui::Type;
using enum pm::ui::Type;
using pm::ui::sizes;

constexpr unsigned background=0x111315,surface=0x1b1c1e,well=0x0c0e11,raised=0x282a2c,
                   edge=0x3e3a36,ink=0x132023,paper=0xededf1,sand=0xe0cdb6,
                   teal=0x46dfca,amber=0xffbf6c,muted=0x99918a;

constexpr Rect profile{115,12,204,33},profileName= {140,12,154,33};
constexpr Rect minusBell{323,13,31,31},plusBell{358,13,31,31};
constexpr Rect gestureTab(int i){return i==0?Rect{401,13,96,31}:Rect{503+70*(i-1),13,65,31};}
constexpr Rect gestureSelect{902,73,202,27};
constexpr Rect slot(int i){return {653+35*i,13,31,31};}
constexpr Rect viewport{16,73,628,486},stage{28,135,foundry::W,foundry::H};
constexpr Rect model{32,90,35,31},vibration{71,90,35,31},mode{110,90,35,31};
constexpr Rect frontView{157,93,57,25},sideView{220,93,52,25},velocityArea{337,90,85,31};
constexpr Track velocityTrack{346,414};
constexpr Rect focus{430,93,106,25},resetView{544,93,88,25};
constexpr Rect flatPad(int i){return {stage.x+308*i,stage.y,296,stage.h};}
constexpr Rect caption{stage.cx()-112,stage.y+stage.h-48,224,32};
constexpr Rect tabs{16,590,1088,40};
constexpr Rect tab(int j){return {21+j*135,595,132,30};}
constexpr Rect articulation{16,642,260,142},articulationSlider{26,716,240,52};
constexpr Rect articulationStep(int i){return {30+202*i,677,30,30};}
constexpr Rect keyboard{292,642,812,142},keys=keyboard.inset(8);
constexpr Rect keyboardScroll{keys.x,keys.y+keys.h-15,keys.w,16};
constexpr Rect side{660,108,444,451},sideAction{956,73,148,26};
constexpr Rect row(int j){return {672,122+61*j,420,48};}
constexpr Rect rowButton(int j){return {672,row(j).y+4,420,40};}
constexpr Rect restore{672,126,420,36},transport{672,509,420,36};
constexpr Rect gridCell(int col,int row){return {702+col*24,122+row*37,21,32};}
constexpr Rect stroke{672,280,154,36},velocity{832,280,126,36},timing{964,280,128,36};
constexpr Rect chain(int j){return {672+j%4*106,362+j/4*44,102,38};}
constexpr Rect copyPreset{672,466,124,36},play{802,466,124,36},exportMidi{932,466,160,36};
constexpr Rect systemRow(int j){return {672,220+j*47,420,40};}

constexpr Track articulationTrack{44,248};
constexpr Track valueTrack{678,942},variationTrack{978,1086},wideTrack{678,1086};
constexpr int playY[]={169,208,297,336,375,414,477};
constexpr Rect variationSwitch(int j){return {972,playY[j]-23,28,12};}
inline int playRow(int y){
    for(int j=0;j<7;j++)if(y>=playY[j]-27&&y<playY[j]+10)return j;
    return -1;
}

inline constexpr pm::ui::Palette palette{well,raised,edge,ink,paper,teal};
using Painter = pm::ui::Painter<palette>;
} // namespace ui
