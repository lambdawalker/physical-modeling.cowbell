// SPDX-License-Identifier: MIT
#include "DistrhoUI.hpp"
#ifdef FOUNDRY_PORTABLE_UI
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "standalone/mesh.inc"
#include "standalone/font.inc"
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "vendor/bgfx/3rdparty/stb/stb_truetype.h"
#else
#include "Scene.hpp"
#endif
#include <chrono>
#include "Storage.hpp"
#include "Drag.hpp"
#include <cstdio>

START_NAMESPACE_DISTRHO
namespace {
#include "Controls.hpp"
#include "Panel.hpp"
using namespace foundry;
using Clock=std::chrono::steady_clock;
#ifdef FOUNDRY_PORTABLE_UI
#include "SoftwareCanvas.hpp"
#else
Renderer renderer;
constexpr unsigned cream=0xf7ebd9, amber=0xffab62, muted=0xaaa69e;
void color(cairo_t* c,unsigned rgb){
    cairo_set_source_rgb(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.);
}
void box(cairo_t* c,int x,int y,int w,int h,unsigned rgb){
    color(c,rgb);cairo_rectangle(c,x,y,w,h);cairo_fill(c);
}
void text(cairo_t* c,int x,int y,const char* s,int size,unsigned rgb,bool bold=false){
    cairo_select_font_face(c,"DejaVu Sans",CAIRO_FONT_SLANT_NORMAL,
                           bold?CAIRO_FONT_WEIGHT_BOLD:CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(c,size);color(c,rgb);cairo_move_to(c,x,y);cairo_show_text(c,s);
}
#endif
class Editor final : public UI {
    Canvas view() const {return {int(getWidth()),int(getHeight())};}
    Workshop wk;
    float* values=wk.values();
    Pose pose;
#ifdef FOUNDRY_PORTABLE_UI
    SoftwareCanvas display;
#else
    std::vector<uint32_t> pixels;
    Renderer::Surface viewport;
#endif
    Clock::time_point start{},lastFrame{};
    int profile=0,active=-1,slider=-1,downX=0,downY=0;
    bool threeD=true,dragging=false,rotated=false,dirty=true,available=false;
    float strength=0;
    void parameterChanged(uint32_t i,float v) override {
        if(i>=total)return;
        if(discrete(i))v=clean(i,v);
        if(wk.a[i]==v)return;
        wk.a[i]=v;
        if(i==slotsId){wk.clampSelection();values=wk.values();profile=int(values[6]);active=-1;preview();dirty=true;}
        if(slotOf(i)<0){
            if((i>=extension&&i<=layoutId)||i>=extraParts)dirty=true;
            if(i<cpuMeter||i==slotsId||(i>=extraParts&&i<extraGrid)||wk.page>=12||wk.compact)repaint();
            return;
        }
        if(fieldOf(i)==5&&v)wk.strike(slotOf(i),unsigned(v));
        if(slotOf(i)!=wk.bell){
            if(threeD&&wk.rack&&(fieldOf(i)!=39||wk.view==2))dirty=true;
            return;
        }
        i=fieldOf(i);
        if(i==39){if(wk.view==2&&threeD){dirty=true;repaint();}return;}
        if(i==16){pose.response(unsigned(v));return;}
        if(i==17){pose.ring(unsigned(v));return;}
        if(i==6){
            profile=std::clamp(int(v+.5f),0,bellCount-1);repaint();
        }else if(i==5){
            int code=int(std::lround(v));
            if(code && ((code>>7)&7)<5){
                animate((code>>7)&7,code&127);
                if(values[16])pose.response(unsigned(values[16]));
                if(values[17])pose.ring(unsigned(values[17]));
                pose.contact(code);
            }
        } else if(i<39){
            values[i]=v;preview();repaint();
        }
    }
    void preview(){
        if(active>=0)return;
        pose.position=values[3]*.01f;pose.angle=values[9]*.017453293f;
        pose.hardness=values[2]*.01f;pose.grip=values[8]*.01f;
        pose.hz=values[0];pose.decay=values[1];pose.level=0;
        dirty=true;
    }
    void animate(int index,int velocity){
        active=index; strength=velocity/127.f;
        pose.body=index==1||index==2;
        pose.position=values[3]/100;pose.angle=values[9]*.017453293f;
        swing(pose,0,strength,index==1||index==3,index==4);
        start=Clock::now();dirty=true;repaint();
    }
    void play(int index){
        int velocity=index==1?82:112;
        wk.announce(wk.bell*5+index);
        sendNote(0,noteForAction(wk.a,5*wk.bell+index),velocity);
        sendNote(0,noteForAction(wk.a,5*wk.bell+index),0);
        animate(index,velocity);
    }
    void playKey(int note){
        if(note>=phraseBase){
            int midi=noteForAction(wk.a,note);sendNote(0,midi,115);sendNote(0,midi,0);return;
        }
        wk.bell=note/5;wk.clampSelection();values=wk.values();profile=int(values[6]);
        active=-1;preview();play(note%5);
    }
    bool held[71]{};
    bool onKeyboard(const KeyboardEvent& e) override {
        int note=wk.letter(e.key);
        if(note<0)return false;
        if(e.press&&(e.mod&(kModifierControl|kModifierAlt|kModifierSuper)))return false;
        if(e.press&&!held[note])playKey(note);
        held[note]=e.press;
        return true;
    }
    int lastCC=0;
    void uiIdle() override {
        wk.dragFile.poll();
        if(lastCC!=int(wk.a[ccMeter])){
            lastCC=int(wk.a[ccMeter]);wk.receive(lastCC,[&](int i,float v){
                wk.a[i]=v;editParameter(i,true);setParameterValue(i,v);editParameter(i,false);dirty=true;
            });
        }
        wk.shape(pose,wk.bell);
        auto now=Clock::now();
        if(now-lastFrame<std::chrono::milliseconds(17))return;
        if(active>=0){
            float t=std::chrono::duration<float>(now-start).count();

            if((!threeD||active==4)&&t<.14f)return;
            swing(pose,t,strength,active==1||active==3,active==4);
            if(!threeD||active==4||(t>(wk.view==3?1.3f:.40f)&&(!pose.vibrate||(pose.wavePower<.004f&&pose.ringEnergy<.01f)))){active=-1;preview();}
            dirty=true;
        }
        if(threeD&&wk.moving())dirty=true;
        if(dirty||wk.fading)repaint();
    }
    void change(double x){
        float v=wk.slider(slider,x);
        wk.a[slider]=v;preview();setParameterValue(slider,v);repaint();
    }
    // Pick the nearest projected triangle.
    int pick(int x,int y){
        Mesh mesh;mesh.build(pose);
        float best=1;int hit=-1;
        for(unsigned i=0;i<mesh.triangles.size();i+=3){
            auto a=mesh.triangles[i],b=mesh.triangles[i+1],c=mesh.triangles[i+2];
            float dx=x-266-a.x,dy=224-y-a.y;
            float det=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
            if(fabsf(det)<.001f)continue;
            float u=(dx*(c.y-a.y)-dy*(c.x-a.x))/det;
            float v=(dy*(b.x-a.x)-dx*(b.y-a.y))/det;
            float depth=a.z+u*(b.z-a.z)+v*(c.z-a.z);
            if(u<0||v<0||u+v>1||depth>=best)continue;
            best=depth;
            hit=mesh.articulation(i);
        }
        return hit;
    }
    bool onMouse(const MouseEvent& e) override {
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
        if(!e.press){
            if(wk.micDrag>=0){
                for(int j:{32,33})editParameter(baseFor(wk.micDrag)+j,false);
                wk.micDrag=-1;return true;
            }
            if(slider>=0){editParameter(slider,false);slider=-1;}
            if(dragging&&!rotated){
                int hit=pick(x,y);
                if(hit>=0&&hit<phraseBase){
                    if(wk.rack){
                        wk.bell=hit/5;wk.clampSelection();hit%=5;values=wk.values();profile=int(values[6]);active=-1;preview();
                    }
                    play(e.button==3?(hit==0?3:1):hit);
                }
            }
            dragging=false;return true;
        }
        if(wk.click(x,y,threeD,[&](int i,float v){
            if(wk.a[i]==v)return;
            wk.a[i]=v;editParameter(i,true);setParameterValue(i,v);editParameter(i,false);
        })){
            values=wk.values();profile=int(values[6]);active=-1;pose.hit=pose.flash=pose.wavePower=pose.vibration=0;
            preview();repaint();return true;
        }
        if(y>=446){int note=wk.pianoAt(x,y);if(note>=0)playKey(note);return true;}
        if(wk.at(x,y)>=0){
            slider=wk.at(x,y);editParameter(slider,true);change(x);return true;
        }
        if(y>=10&&y<44&&x>=153&&x<396){
            profile=(profile+(x<187||e.button==3?bellCount-1:1))%bellCount;
            int id=wk.base()+6;values[6]=profile;editParameter(id,true);setParameterValue(id,profile);editParameter(id,false);dirty=true;
            repaint();return true;
        }
        if(vibrationButton.contains(x,y)){
            pose.vibrate=!pose.vibrate;
            pose.vibration=0;dirty=true;repaint();return true;
        }
        if(modelButton.contains(x,y)){
            threeD=!threeD;
#ifndef FOUNDRY_PORTABLE_UI
            if(threeD)renderer.open();else renderer.close(&viewport);
#endif
            dragging=false;active=-1;pose.hit=pose.vibration=pose.wavePower=pose.flash=0;
            preview();dirty=true;repaint();return true;
        }
        if(!threeD){
            int pad=flatPad(x,y,e.button==3);
            if(pad>=0)play(pad);
            return pad>=0;
        }
        if(x>=422&&x<=518&&y>=55&&y<86){
            pose.yaw=.48f;pose.pitch=-.47f;pose.zoom=1;dirty=true;repaint();return true;
        }
        if(x<530&&y>=56&&y<392){
            int item=pick(x,y);
            if(item>=100){
                wk.bell=wk.micDrag=item-100;values=wk.values();profile=int(values[6]);wk.page=9;
                for(int j:{32,33})editParameter(baseFor(wk.micDrag)+j,true);
                downX=x;downY=y;preview();repaint();return true;
            }
            downX=x;downY=y;rotated=false;dragging=true;return true;
        }
        return false;
    }
    bool onMotion(const MotionEvent& e) override {
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
        if(wk.micDrag>=0){
            for(int j:{32,33}){
                int i=baseFor(wk.micDrag)+j;wk.a[i]=clean(i,wk.a[i]+(j==32?y-downY:x-downX)*.55f);
                setParameterValue(i,wk.a[i]);
            }
            downX=x;downY=y;dirty=true;repaint();return true;
        }
        if(wk.hover(x,y))repaint();
        if(slider>=0){change(x);return true;}
        if(!dragging)return false;
        if(!rotated&&abs(x-downX)+abs(y-downY)<4)return true;
        rotated=true;
        pose.yaw+=(x-downX)*.012f;
        pose.pitch=std::clamp(pose.pitch+(y-downY)*.01f,-1.45f,1.45f);
        downX=x;downY=y;dirty=true;return true;
    }
    bool onScroll(const ScrollEvent& e) override {
        if(!threeD||view().localX(e.pos.getX())>530)return false;
        pose.zoom=std::clamp(pose.zoom+float(e.delta.getY())*.07f,.55f,1.65f);
        dirty=true;return true;
    }
#ifdef FOUNDRY_PORTABLE_UI
    void onDisplay() override {
        auto canvas=view();
        if(canvas.w<2||canvas.h<2)return;
        display.paint(canvas,wk,pose,active,threeD);
        auto& screen=display.screen;
        glClearColor(.086f,.09f,.098f,1);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_BLEND);
        glMatrixMode(GL_PROJECTION);glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();
        glRasterPos2f(-1.f+2.f*canvas.x()/canvas.w,1.f-2.f*canvas.y()/canvas.h);
        glPixelZoom(1,-1);
        glDrawPixels(screen.w,screen.h,0x80E1 /* BGRA */,GL_UNSIGNED_BYTE,screen.data.data());
        glPixelZoom(1,1);
        dirty=false;lastFrame=Clock::now();
    }
#else
    void onCairoDisplay(const CairoGraphicsContext& context) override {
        auto c=context.handle;
        auto canvas=view();
        cairo_save(c);
        color(c,0x161719);cairo_paint(c);
        cairo_translate(c,canvas.x(),canvas.y());
        cairo_scale(c,canvas.scale(),canvas.scale());
        box(c,0,54,530,354,0x202225);
        box(c,530,54,430,354,0x1c1d20);
        auto grad=cairo_pattern_create_radial(237,225,15,237,225,265);
        cairo_pattern_add_color_stop_rgb(grad,0,.32,.31,.29);
        cairo_pattern_add_color_stop_rgba(grad,1,.15,.15,.15,0);
        cairo_set_source(c,grad);cairo_rectangle(c,0,54,530,354);cairo_fill(c);cairo_pattern_destroy(grad);
        wk.scene(pose);
        double sx=1,sy=1;
        cairo_surface_get_device_scale(cairo_get_target(c),&sx,&sy);
        double dx=W,dy=H;
        cairo_user_to_device_distance(c,&dx,&dy);
        int width=std::max(1,int(std::lround(dx*sx)));
        int height=std::max(1,int(std::lround(dy*sy)));
        if(threeD&&(viewport.w!=width||viewport.h!=height))dirty=true;
        if(dirty){
            if(threeD)pixels.resize(size_t(width)*height);
            available=threeD&&renderer.draw(pose,pixels.data(),width,height,&viewport);
            dirty=false;lastFrame=Clock::now();
        }
        if(!threeD){
            for(int i=0;i<2;i++){
                int x=22+i*250;
                bool lit=active==2*i||active==(i?1:3);
                box(c,x,104,236,238,lit?amber:0x343639);
                box(c,x,104,236,3,amber);
                text(c,x+22,213,i?"BODY":"MOUTH",17,lit?0x161719:cream,true);
                text(c,x+22,245,i?"High tap":"Low accent",14,lit?0x161719:muted);
            }
        }else if(available){
            auto image=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(pixels.data()),
                        CAIRO_FORMAT_ARGB32,width,height,width*4);
            cairo_surface_set_device_scale(image,double(width)/W,double(height)/H);
            cairo_set_source_surface(c,image,10,56);cairo_paint(c);cairo_surface_destroy(image);
        }else text(c,120,220,"3D unavailable  /  Use the piano below",14,cream);
        text(c,22,35,"FOUNDRY",22,cream,true);
        box(c,153,10,243,34,0x303135);
        text(c,162,33,"<",16,amber,true);
        text(c,189,32,bells[profile].name,14,cream,true);
        text(c,373,33,">",16,amber,true);

        if(threeD)text(c,442,77,"Reset view",12,cream);
        text(c,20,395,threeD?"Drag to rotate     /     Scroll to zoom     /     Right-click to mute":"Click to play     /     Right-click to mute",12,muted);
        wk.draw(
              [&](int x,int y,int w,int h,unsigned rgb){box(c,x,y,w,h,rgb);},
              [&](int x,int y,const char* s,unsigned rgb,bool bold){text(c,x,y,s,14,rgb,bold);},
              pose,active>=0&&active!=4,threeD);
        float alpha=wk.opacity();
        if(alpha>0){
            cairo_save(c);cairo_rectangle(c,145,Workshop::captionY,240,32);cairo_clip(c);cairo_push_group(c);
            wk.caption([&](int x,int y,int w,int h,unsigned rgb){box(c,x,y,w,h,rgb);},
                       [&](int x,int y,const char* s,unsigned rgb,bool bold){text(c,x,y,s,15,rgb,bold);});
            cairo_pop_group_to_source(c);cairo_paint_with_alpha(c,alpha);cairo_restore(c);
        }
        lastFrame=Clock::now();
        cairo_restore(c);
    }
#endif
public:
    Editor():UI(960,580){
        setGeometryConstraints(768,464,true,false,false);
        preview();
#ifndef FOUNDRY_PORTABLE_UI
        renderer.open();
#endif
    }
#ifndef FOUNDRY_PORTABLE_UI
    ~Editor() override {if(threeD)renderer.close(&viewport);}
#endif
};
}
UI* createUI(){return new Editor;}
END_NAMESPACE_DISTRHO
