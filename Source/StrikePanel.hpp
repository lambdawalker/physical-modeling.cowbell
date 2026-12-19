// SPDX-License-Identifier: MIT
#pragma once
#include "EditorLayout.hpp"

// Audition settings live in the editor. They never enter the host parameter
// list, the kit file, or any of the sixteen incoming MIDI aim states.
struct StrikePanel {
    using Contact=foundry::Contact;
    using Areas=foundry::Areas;
    struct Target {
        Contact point{Areas::front,64,64};
        int velocity=112;
        bool preview=false;
        int value(int field)const{return field==0?point.x:field==1?point.y:velocity;}
        void set(int field,float v){
            int n=int(std::lround(std::clamp(v,field==2?1.f:0.f,127.f)));
            if(field==2)velocity=n;
            else{
                (field==0?point.x:point.y)=static_cast<unsigned char>(n);
                preview=true;
            }
        }
    } targets[maxSlots];

    // The two step-editor entries occupy total and total+1.
    static constexpr int firstEntry=total+2;
    int drag=-1,editingBell=0;
    pm::ui::Turn turn;
    bool press(int bell,int x,int y,pm::ui::Entry& input,bool play){
        for(int j=0;j<(play?3:2);++j){
            auto dial=ui::strikeDial(j);
            if(!dial.contains(x,y))continue;
            editingBell=bell;
            if(!dial.start(input,firstEntry+j,x,y)){
                drag=j;
                turn={y,float(targets[bell].value(j))};
            }
            return true;
        }
        return false;
    }
    bool move(int y){
        if(drag<0)return false;
        targets[editingBell].set(drag,turn.value(y,drag==2?1:0,127));
        return true;
    }
    foundry::SurfaceStrike hit(int bell,bool muted){
        auto& t=targets[bell];
        t.preview=false;
        int action=t.point.y<=6?(muted?3:0):(muted?1:2);
        return {5*bell+action,t.velocity,t.point};
    }
    void paint(ui::Painter& g,int bell,const pm::ui::Entry& input,const float* a)const{
        using namespace ui;
        const auto& t=targets[bell];
        g.frame(strikePanel,surface,10);
        g.button(frontView,"Front",t.point.face==Areas::front);
        g.button(bendView,"Bend",t.point.face==Areas::bend);
        g.button(sideView,"Side",t.point.face==Areas::side);
        g.frame(strikeButton,raised,6,amber);
        g.center(strikeButton,"Strike",amber);
        constexpr const char* names[]={"X","Y"};
        for(int j=0;j<2;++j){
            auto dial=strikeDial(j);
            g.center(pm::ui::dockLabel(j+1),names[j],paper);
            int id=Depths::id(TargetX,bell)+j;
            strikeDial(j,true).paint(g,input,id,a[id],0,100,{"%"});
            dial.paint(g,input,firstEntry+j,t.value(j),j==2?1:0,127,{});
        }
    }
};
