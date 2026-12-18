// SPDX-License-Identifier: MIT
#pragma once
// Both hosts paint and hit-test in these logical coordinates.
struct Canvas {
    static constexpr int width=1120,height=800;
    int w,h;
    double scale()const{return std::min(double(w)/width,double(h)/height);}
    int x()const{return (w-int(std::lround(width*scale())))/2;}
    int y()const{return (h-int(std::lround(height*scale())))/2;}
    int localX(double px)const{return int(std::floor((px-x())/scale()));}
    int localY(double py)const{return int(std::floor((py-y())/scale()));}
};

namespace ui {
struct Rect {
    int x,y,w,h;
    constexpr bool contains(int px,int py)const{return px>=x&&px<x+w&&py>=y&&py<y+h;}
    constexpr int cx()const{return x+w/2;}
    constexpr int cy()const{return y+h/2;}
    constexpr Rect inset(int d)const{return {x+d,y+d,w-2*d,h-2*d};}
};

constexpr unsigned background=0x111315,surface=0x1b1c1e,well=0x0c0e11,raised=0x282a2c,
                   edge=0x3e3a36,ink=0x132023,paper=0xededf1,sand=0xe0cdb6,
                   teal=0x46dfca,amber=0xffbf6c,muted=0x99918a;
enum Type { regular, bold, mono, title, smallBold };
constexpr int sizes[]={12,13,13,16,12};

constexpr Rect profile{115,12,204,33},profileName= {140,12,154,33};
constexpr Rect minusBell{323,13,31,31},plusBell{358,13,31,31};
constexpr Rect gestureTab(int i){return i==0?Rect{401,13,96,31}:Rect{503+70*(i-1),13,65,31};}
constexpr Rect gestureSelect{902,73,202,27};
constexpr Rect slot(int i){return {653+35*i,13,31,31};}
constexpr Rect viewport{16,73,628,486},stage{28,135,foundry::W,foundry::H};
constexpr Rect model{32,90,35,31},vibration{71,90,35,31},mode{110,90,35,31};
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

struct Track {
    int left,right;
    int pixel(double fraction)const{
        return left+int(std::lround((right-left)*std::clamp(fraction,0.,1.)));
    }
    double fraction(int x)const{
        return std::clamp(double(x-left)/(right-left),0.,1.);
    }
};
constexpr Track articulationTrack{44,248};
constexpr Track valueTrack{678,942},variationTrack{978,1086},wideTrack{678,1086};
constexpr int playY[]={169,208,297,336,375,414,477};
constexpr Rect variationSwitch(int j){return {972,playY[j]-23,28,12};}
inline int playRow(int y){
    for(int j=0;j<7;j++)if(y>=playY[j]-27&&y<playY[j]+10)return j;
    return -1;
}

// Keep native text measurement and rasterization in the two backends. All
// alignment, colour and hit geometry belong to the shared editor.
struct Painter {
    virtual void fill(Rect r,unsigned color,int radius=0)=0;
    virtual void line(int x,int y,int x2,int y2,unsigned color,double weight=1.5)=0;
    virtual int measure(const char* s,Type type)=0;
    virtual void text(int x,int y,const char* s,unsigned color,Type type=regular)=0;
    void center(Rect r,const char* s,unsigned color,Type type=smallBold){
        text(r.cx()-measure(s,type)/2,r.cy()+(sizes[type]+1)/3,s,color,type);
    }
    void right(int x,int y,const char* s,unsigned color,Type type=mono){
        text(x-measure(s,type),y,s,color,type);
    }
    void frame(Rect r,unsigned color,int radius=8,unsigned border=edge){
        fill(r,border,radius);
        fill(r.inset(1),color,radius-1);
    }
    void button(Rect r,const char* s,bool on=false){
        frame(r,on?teal:raised,6,on?teal:edge);
        center(r,s,on?ink:paper);
    }
    void track(Track span,int y,int x,unsigned color){
        fill({span.left-6,y-3,span.right-span.left+12,6},well,3);
        fill({x-7,y-7,14,14},well,7);
        fill({x-5,y-5,10,10},color,5);
    }
protected:
    ~Painter()=default;
};
}
