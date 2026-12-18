// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/ui/piano.hpp"

using Canvas = pm::ui::Canvas<1120, 800>;
namespace ui {
using pm::ui::Rect;
using pm::ui::Track;
using pm::ui::Type;
using enum pm::ui::Type;
using pm::ui::sizes;

using namespace pm::ui::theme;
using pm::ui::profile;
using pm::ui::profileName;
using pm::ui::playDial;
using pm::ui::variationSwitch;
using pm::ui::rowDial;
using pm::ui::stepDial;
using Painter=pm::ui::theme::Brush;
constexpr Rect minusBell{357,15,32,35},plusBell{394,15,32,35};
constexpr Rect gestureTab(int i){return i==0?Rect{158,90,101,31}:Rect{264+79*(i-1),90,74,31};}
constexpr Rect gestureSelect{902,73,202,27},gestureBadge{823,75,66,23};
constexpr Rect viewport{16,73,628,499},stage{28,135,foundry::W,foundry::H};
constexpr Rect model{32,90,35,31},vibration{71,90,35,31},mode{110,90,35,31};
constexpr Rect focus{430,93,106,25},resetView{544,93,88,25};
constexpr Rect flatPad(int i){return {stage.x+308*i,stage.y,296,stage.h};}
constexpr Rect caption{stage.cx()-112,stage.y+stage.h-48,224,32};
constexpr Rect tabs{16,590,1088,40};
constexpr Rect tab(int j){return {21+j*135,595,132,30};}
using pm::ui::Piano;
constexpr Rect strikePanel{16,638,260,146};
constexpr Rect frontView{28,650,54,29},bendView{87,650,54,29},sideView{146,650,50,29},
               strikeButton{201,650,63,29};
constexpr pm::ui::Dial strikeDial(int i){
    int x=65+80*i;
    return {{x-24,706,48,48},{x-35,754,70,23},{}};
}
constexpr Rect keyboard=Piano::frame,keys=Piano::area,rail=Piano::rail;
constexpr Rect side{660,108,444,464},sideAction{956,73,148,26};
constexpr Rect row(int j){return {672,122+61*j,420,48};}
constexpr Rect rowButton(int j){return {672,row(j).y+4,420,40};}
constexpr Rect choiceCC(int j){return {1026,row(j).cy()-11,63,22};}
constexpr Rect restore{672,126,420,36},transport{672,509,420,36};
constexpr Rect gridCell(int col,int row){return {702+col*24,122+row*37,21,32};}
constexpr Rect stroke{672,286,114,38},velocity{797,285,137,42},timing{949,285,140,42};
constexpr Rect chain(int j){return {672+j%4*106,362+j/4*44,102,38};}
constexpr Rect copyPreset{672,466,124,36},play{802,466,124,36},exportMidi{932,466,160,36};
constexpr Rect systemRow(int j){return {672,220+j*47,420,40};}


// Display codes follow stored profile IDs, independently of menu ordering.
constexpr const char* codes[]={
    "ORIG","206A","205 TIM","229 MAM","204A BB","228 SR",
    "GLACIER","BLU HR","PORC","IRONWD","SUNSET","SILVER",
    "COBRE","N STAR","ES-15","ES-13","PCB6","206AVH",
    "TC-4","CMS 5","CMS 6","CMS 7","HRCH 5","HRCH 7",
    "HRCH 9","ROSA 4","ROSA 5","ROSA 7","ES-12","ES-3",
    "ES-8","ES-14","ES-10","ES-11","ES-17",
};
static_assert(std::size(codes)==bellCount);
constexpr pm::ui::Slots strip{{446,10,659,46},maxSlots,6};
} // namespace ui
