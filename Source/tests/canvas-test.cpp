// Exercise the real portable editor without an audio device or a display.
#include "voice.inc"
#include <array>
#include <cassert>
#include <cstring>
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
#include "Art.hpp"
struct MidiDrag { void start(const char*){} };
#include "Panel.hpp"
#include "font.inc"
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "vendor/bgfx/3rdparty/stb/stb_truetype.h"
using namespace foundry;
#include "SoftwareCanvas.hpp"

int main(){
    SoftwareCanvas display;
    Workshop w;
    Pose p;
    for(Canvas size:{Canvas{840,600},Canvas{1344,960},Canvas{1491,923}}){
        w.page=0;
        display.paint(size,w,p,-1,true);
        assert(display.screen.w+size.x()*2<=size.w);
        assert(display.screen.h+size.y()*2<=size.h);
        auto color=[&](int x,int y){return display.screen[display.pixel(y)][display.pixel(x)];};
        assert(color(ui::tab(0).x+10,ui::tab(0).cy())==ui::teal);
        auto piano=w.keyboardLayout();
        assert(!piano.limit);
        for(int j:{0,1,6,piano.count-1}){
            auto k=piano.keys[j].rect;
            int x=size.localX(size.x()+display.pixel(k.cx()));
            int y=size.localY(size.y()+display.pixel(k.y+k.h-8));
            assert(w.pianoAt(x,y)==piano.action(j));
        }
        for(int j=0;j<7;j++){
            auto knob=ui::playDial(j).knob;
            int x=knob.cx(),y=knob.cy();
            bool amber=false;
            for(int u=knob.x;u<knob.x+knob.w;++u)
                for(int v=knob.y;v<knob.y+knob.h;++v)amber|=color(u,v)==ui::amber;
            assert(amber);
            int px=size.x()+display.pixel(x),py=size.y()+display.pixel(y);
            assert(w.at(size.localX(px),size.localY(py))==rows[j]);
        }
        for(int b=0;b<slots(w.a);b++){
            auto& hit=display.picks.data;
            assert(std::find(hit.begin(),hit.end(),5*b)!=hit.end());
            assert(std::find(hit.begin(),hit.end(),5*b+2)!=hit.end());
            assert(std::find(hit.begin(),hit.end(),100+b)!=hit.end());
        }
    }
    // Focus each area and round-trip a scaled screen pixel through the
    // same picker used by SDL, Cairo and the portable plug-in editor.
    for(auto button:{ui::frontView,ui::bendView,ui::sideView}){
        auto f=button.x==ui::frontView.x?Areas::front:button.x==ui::bendView.x?Areas::bend:Areas::side;
        assert(w.stageControl(p,button.cx(),button.cy())&&!w.rack);
        auto knob=pm::ui::auditionDial().knob;
        assert(w.stageControl(p,knob.cx(),knob.cy()));
        assert(w.strikes.move(knob.cy()-160)&&w.strikes.targets[0].velocity==127);
        w.strikes.drag=-1;
        for(Canvas size:{Canvas{840,600},Canvas{1491,923}}){
            display.paint(size,w,p,-1,true);
            Mesh mesh;mesh.prepare(p,true);
            auto v=Wall(0,p,f).at(mesh.triangles,.5f,.5f);
            int x=size.localX(size.x()+display.pixel(ui::stage.cx()+v.x));
            int y=size.localY(size.y()+display.pixel(ui::stage.cy()-v.y));
            assert(w.aim(p,x,y,true)&&w.pointer.point.face==f);
            auto hit=w.tap(w.pointer,true);
            assert(hit.action==1&&hit.velocity==127&&std::abs(hit.point.y-64)<4);
            w.contacts[0]=hit.point;
            display.paint(size,w,p,1,true);
            assert(display.mesh.marks==1&&p.target==hit.point&&p.hovered==f);
            assert(!w.pick(p,5,5).point.face);
            auto& target=w.strikes.targets[0];
            target.set(0,8);
            display.paint(size,w,p,1,true);
            assert(display.mesh.marks==2&&p.target==hit.point&&p.preview.x==8);
            auto repeat=w.strikes.hit(0,true);
            assert(repeat.point==p.preview&&repeat.velocity==127);
            display.paint(size,w,p,1,true);
            assert(display.mesh.marks==1&&!p.preview.face);
        }
    }
    w.rack=true;w.pointer={};p.resetView();
    w.a[slotsId]=maxSlots;w.bell=maxSlots-1;w.clampSelection();
    for(w.page=0;w.page<17;w.page++)display.paint({1120,800},w,p,-1,false);
    w.page=0;
    w.announce(w.bell*5);
    display.paint({1120,800},w,p,0,true);
    assert(display.under.w==ui::caption.w);
    w.picking=true;
    display.paint({1120,800},w,p,-1,true);
    assert(!w.fading);
}
