#include "vendor/pulso/common/include/pm/dsp/performance.hpp"
// SPDX-License-Identifier: MIT
#include "DistrhoUI.hpp"
#include "vendor/pulso/common/include/pm/ui/studio.hpp"
// Panel.hpp is included inside DPF below. Declare the shared pm namespaces globally.
#include "vendor/pulso/common/include/pm/midi/file.hpp"
#include "vendor/pulso/common/include/pm/ui/piano.hpp"
#include <vector>
#ifdef FOUNDRY_PORTABLE_UI
#include "Art.hpp"
#include "standalone/font.inc"
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "vendor/bgfx/3rdparty/stb/stb_truetype.h"
// Define pm::ui beside the shared controls, before entering the DPF namespace.
#include "vendor/pulso/common/include/pm/ui/software_surface.inc"
#else
#include "Scene.hpp"
#endif
#include <chrono>
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
#include "vendor/pulso/common/include/pm/ui/file_drag.hpp"
using MidiDrag = pm::ui::FileDrag;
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
struct CairoPainter final : ui::Painter {
    cairo_t* c;
    explicit CairoPainter(cairo_t* context):c(context){}
    void color(unsigned rgb){
        cairo_set_source_rgb(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.);
    }
    void tint(ui::Rect r,unsigned rgb,int opacity) override {
        cairo_set_source_rgba(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,opacity/255.);
        cairo_rectangle(c,r.x,r.y,r.w,r.h);
        cairo_fill(c);
    }
    void fill(ui::Rect r,unsigned rgb,int radius=0) override {
        if(r.w<=0||r.h<=0)return;
        color(rgb);
        if(radius<=0)cairo_rectangle(c,r.x,r.y,r.w,r.h);
        else{
            double rad=std::min(double(radius),.5*std::min(r.w,r.h));
            constexpr double halfPi=1.5707963267948966;
            cairo_new_sub_path(c);
            cairo_arc(c,r.x+r.w-rad,r.y+rad,rad,-halfPi,0);
            cairo_arc(c,r.x+r.w-rad,r.y+r.h-rad,rad,0,halfPi);
            cairo_arc(c,r.x+rad,r.y+r.h-rad,rad,halfPi,2*halfPi);
            cairo_arc(c,r.x+rad,r.y+rad,rad,2*halfPi,3*halfPi);
            cairo_close_path(c);
        }
        cairo_fill(c);
    }
    void line(int x,int y,int x2,int y2,unsigned rgb,double weight) override {
        color(rgb);cairo_set_line_width(c,weight);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
        cairo_move_to(c,x,y);cairo_line_to(c,x2,y2);cairo_stroke(c);
    }
    void arc(int x,int y,int r,double from,double to,unsigned rgb,double weight) override {
        color(rgb);cairo_set_line_width(c,weight);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
        cairo_new_sub_path(c);cairo_arc(c,x,y,r,from,to);cairo_stroke(c);
    }
    void font(ui::Type type){
        cairo_select_font_face(c,type==ui::mono?"DejaVu Sans Mono":"DejaVu Sans",CAIRO_FONT_SLANT_NORMAL,
                               type==ui::regular?CAIRO_FONT_WEIGHT_NORMAL:CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(c,ui::sizes[type]);
    }
    int measure(const char* s,ui::Type type) override {
        font(type);
        cairo_text_extents_t extents{};
        cairo_text_extents(c,s,&extents);
        return int(std::lround(extents.x_advance));
    }
    void text(int x,int y,const char* s,unsigned rgb,ui::Type type=ui::regular) override {
        font(type);color(rgb);cairo_move_to(c,x,y);cairo_show_text(c,s);
    }
    void backdrop(){
        auto r=ui::stage;
        double x=r.x+r.w*.49,y=r.y+r.h*.41;
        auto grad=cairo_pattern_create_radial(x,y,0,x,y,r.w*.6);
        cairo_pattern_add_color_stop_rgb(grad,0,17/255.,35/255.,42/255.);
        cairo_pattern_add_color_stop_rgb(grad,1,8/255.,13/255.,16/255.);
        cairo_set_source(c,grad);cairo_rectangle(c,r.x,r.y,r.w,r.h);
        cairo_fill(c);cairo_pattern_destroy(grad);
    }
};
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
    int active=-1,knob=-1,downX=0,downY=0;
    bool threeD=true,dragging=false,rotated=false,dirty=true,available=false;
    float strength=0;

    int studioEdit=-1;
    void endStudio(){
        if(studioEdit>=0)editParameter(studioEdit,false);
        studioEdit=-1;
    }
    void writeStudio(int i,float v){
        if(studioEdit!=i){endStudio();editParameter(i,true);studioEdit=i;}
        parameterChanged(i,v);setParameterValue(i,v);
        if(wk.studioPanel.drag<0)endStudio();
    }
    void parameterChanged(uint32_t i,float v) override {
        auto& model=wk.studioPanel;
        if(model.modelChange(i,v)){

            if(i<unsigned(model.options.base+pm::model::fields)||model.open){dirty=true;repaint();}
            return;
        }
        if(i>=parameterCount){
            wk.studioPanel.values.set(i-parameterCount,v,pm::dsp::studio::microphone);
            dirty=true;repaint();return;
        }
        if(i>=Depths::first){
            if(i<parameterCount){wk.a[i]=i>=Executions::first?Executions::clean(i,v):v;dirty=true;repaint();}
            return;
        }
        if(i>=total){
            if(i<total+maxSlots){
                wk.contacts[i-total]=Contact::unpack(unsigned(std::lround(v)));
                dirty=true;
            }
            return;
        }
        if(discrete(i))v=clean(i,v);
        if(wk.a[i]==v)return;
        wk.a[i]=v;
        if(i==slotsId){wk.clampSelection();values=wk.values();active=-1;preview();dirty=true;}
        if(slotOf(i)<0){
            if((i>=extension&&i<=layoutId)||i>=extraParts)dirty=true;
            if(i>=gestureStart||i<cpuMeter||i==slotsId||(i>=extraParts&&i<extraGrid)||wk.page>=12||wk.compact)repaint();
            return;
        }
        // DPF reports hit and contact meters separately. Record them together
        // after this batch of parameter callbacks has reached the editor.
        if(fieldOf(i)==5&&v)pending[slotOf(i)]=unsigned(v);
        if(slotOf(i)!=wk.bell){
            if(threeD&&wk.rack&&(fieldOf(i)!=39||wk.view==2))dirty=true;
            return;
        }
        i=fieldOf(i);
        if(i==39){if(wk.view==2&&threeD){dirty=true;repaint();}return;}
        if(i==16){foundry::applyResponse(pose,unsigned(v));return;}
        if(i==17){pose.ring(unsigned(v));return;}
        if(i==6){
            dirty=true;repaint();
        }else if(i==5){
            int code=int(std::lround(v));
            if(code && ((code>>7)&7)<5){
                animate((code>>7)&7,code&127);
                if(values[16])foundry::applyResponse(pose,unsigned(values[16]));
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
        int velocity=wk.strikes.targets[wk.bell].velocity;
        wk.announce(wk.bell*5+index);
        sendNote(0,noteForAction(wk.a,5*wk.bell+index),velocity);
        sendNote(0,noteForAction(wk.a,5*wk.bell+index),0);
        animate(index,velocity);
    }
    void playKey(int note){
        if(note<0)return;
        int midiKey=note>=128?note-128:noteForAction(wk.a,note);
        auto route=wk.book().route(midiKey);
        if(route.silent())return;
        if(route.assigned()){
            wk.bell=route.part;wk.rackSlots.reveal(wk.bell);
            int velocity=wk.strikes.targets[wk.bell].velocity;
            values=wk.values();sendNote(0,midiKey,velocity);sendNote(0,midiKey,0);
            dirty=true;return;
        }
        if(note>=phraseBase){
            int midi=noteForAction(wk.a,note);sendNote(0,midi,115);sendNote(0,midi,0);return;
        }
        wk.bell=note/5;wk.clampSelection();values=wk.values();
        active=-1;preview();play(note%5);
    }
    void commit(int i,float v){
        v=clean(i,v);
        if(wk.a[i]==v)return;
        wk.a[i]=v;editParameter(i,true);setParameterValue(i,v);editParameter(i,false);
        preview();
    }
    bool held[71]{};
    void uiFocus(bool focus,CrossingMode) override {
        if(!focus){endStudio();wk.studioPanel.blur();}
        if(focus)return;
        if(knob>=0)editParameter(knob,false);
        if(wk.micDrag>=0)for(int j:{32,33})editParameter(baseFor(wk.micDrag)+j,false);
        knob=wk.micDrag=wk.strikes.drag=-1;wk.keyEditor.drag=wk.pointPad.drag=-1;wk.pianoDrag=Workshop::idle;dragging=false;
        std::fill_n(held,std::size(held),false);
        wk.input.cancel();dirty=true;
    }
    bool onKeyboard(const KeyboardEvent& e) override {
        if(e.press&&!wk.input.active()&&wk.stripVisible()&&
           !(e.mod&(kModifierControl|kModifierAlt|kModifierSuper))&&
           wk.studioPanel.key(pose,threeD,e.key==kKeyHome,
               pm::ui::editorKey(e.key,kKeyPad0,kKeyPad1,kKeyPadEnter,kKeyPadDecimal,kKeyPadSubtract),
               [this](int i,float v){writeStudio(i,v);})){
            wk.pickerReady=false;dirty=true;repaint();return true;
        }
        if(wk.input.active()&&e.press){
            if(e.mod&(kModifierControl|kModifierAlt|kModifierSuper))return false;
            wk.type(pm::ui::editorKey(e.key,kKeyPad0,kKeyPad1,kKeyPadEnter,kKeyPadDecimal,kKeyPadSubtract),[this](int i,float v){commit(i,v);});
            dirty=true;repaint();return true;
        }
        int note=wk.letter(e.key);
        if(note<0)return false;
        if(e.press&&(e.mod&(kModifierControl|kModifierAlt|kModifierSuper)))return false;
        if(e.press&&!held[note])playKey(note);
        held[note]=e.press;
        return true;
    }
    int lastCC=0;
    unsigned pending[maxSlots]{};
    void uiIdle() override {
        if(wk.studioPanel.loadIR){wk.studioPanel.loadIR=false;requestStateFile("pulsoIR");}
        if(wk.studioPanel.inspecting()){wk.studioPanel.phase+=.13;dirty=true;repaint();}
        for(int b=0;b<maxSlots;b++)if(pending[b]){
            wk.strike(b,pending[b]);pending[b]=0;
        }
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
    void change(int y){
        float v=wk.turned(knob,y);
        wk.a[knob]=v;preview();setParameterValue(knob,v);repaint();
    }
    void audition(SurfaceStrike stroke){
        values=wk.values();active=-1;preview();
        char word[16];snprintf(word,sizeof word,"%u",stroke.pack());
        setState("surfaceStrike",word);
        wk.contacts[wk.bell]=stroke.point;
        animate(stroke.action%5,stroke.velocity);
    }
    void toggleModel(){
        threeD=!threeD;
#ifndef FOUNDRY_PORTABLE_UI
        if(threeD)renderer.open();else renderer.close(&viewport);
#endif
        dragging=false;active=-1;pose.hit=pose.vibration=pose.wavePower=pose.flash=0;
        preview();dirty=true;repaint();
    }
    bool onMouse(const MouseEvent& e) override {
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
        if(wk.studioPanel.mouse(wk.micStrip(),wk.stripVisible(),threeD,x,y,e.press,
                           e.button==kMouseButtonMiddle,e.mod&kModifierShift,e.mod&kModifierControl,
                           [this](int i,float v){writeStudio(i,v);})){
            if(e.press)wk.input.cancel();
            else endStudio();
            dirty=true;repaint();return true;
        }
        auto write=[&](int i,float v){commit(i,v);};
        if(!e.press){
            wk.keyEditor.drag=wk.pointPad.drag=-1;
            if(wk.strikes.drag>=0){wk.strikes.drag=-1;return true;}
            if(wk.pianoDrag!=Workshop::idle){
                int n=wk.endPianoDrag(x,y,write);
                if(n>=0)playKey(n);
                repaint();return true;
            }
            if(wk.micDrag>=0){
                for(int j:{32,33})editParameter(baseFor(wk.micDrag)+j,false);
                wk.micDrag=-1;return true;
            }
            if(knob>=0){editParameter(knob,false);knob=-1;}
            if(dragging&&!rotated&&ui::stage.contains(x,y)){
                auto hit=wk.pick(pose,x,y);
                if(hit.point.face)audition(wk.tap(hit,e.button==kMouseButtonRight));
            }
            dragging=false;return true;
        }
        if(wk.stageControl(pose,x,y)){
            if(!threeD&&ui::strikePanel.contains(x,y))toggleModel();
            dirty=true;repaint();return true;
        }
        if(!wk.picking&&ui::strikeButton.contains(x,y)){
            if(!threeD)toggleModel();
            audition(wk.strikes.hit(wk.bell,e.button==kMouseButtonRight));return true;
        }
        if(wk.click(x,y,threeD,write,e.button==kMouseButtonRight)){
            values=wk.values();active=-1;pose.hit=pose.flash=pose.wavePower=pose.vibration=0;
            preview();repaint();return true;
        }
        if(wk.beginPianoDrag(x,y)){repaint();return true;}
        if(int note=wk.pressPiano(x,y,write);note>=0){playKey(note);return true;}
        if(int target=wk.at(x,y);target>=0){
            knob=wk.beginTurn(target,y);editParameter(knob,true);return true;
        }
        if(ui::vibration.contains(x,y)){
            pose.vibrate=!pose.vibrate;
            pose.vibration=0;dirty=true;repaint();return true;
        }
        if(ui::model.contains(x,y)){toggleModel();return true;}
        if(!threeD){
            int pad=wk.flatPad(x,y,e.button==kMouseButtonRight);
            if(pad>=0)play(pad);
            return pad>=0;
        }
        if(ui::resetView.contains(x,y)){
            pose.resetView();dirty=true;repaint();return true;
        }
        if(ui::stage.contains(x,y)){
            int item=wk.pick(pose,x,y).item;
            if(item>=100){
                wk.bell=wk.micDrag=item-100;wk.clampSelection();values=wk.values();wk.page=9;
                for(int j:{32,33})editParameter(baseFor(wk.micDrag)+j,true);
                downX=x;downY=y;preview();repaint();return true;
            }
            downX=x;downY=y;rotated=false;dragging=true;return true;
        }
        return false;
    }
    bool onMotion(const MotionEvent& e) override {
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
        if(wk.studioPanel.move(pose,x,y,[this](int i,float v){writeStudio(i,v);})){
            wk.pickerReady=false;dirty=true;repaint();return true;
        }
        if(wk.keyEditor.move(x,y,wk.book(),[&](int i,float v){commit(i,v);})){dirty=true;repaint();return true;}
        if(wk.pointPad.drag>=0){
            wk.editPoint(x,y,false,false,[&](int i,float v){commit(i,v);});
            dirty=true;repaint();return true;
        }
        if(wk.micDrag>=0){
            for(int j:{32,33}){
                int i=baseFor(wk.micDrag)+j;wk.a[i]=clean(i,wk.a[i]+(j==32?y-downY:x-downX)*.55f);
                setParameterValue(i,wk.a[i]);
            }
            downX=x;downY=y;dirty=true;repaint();return true;
        }
        if(wk.strikes.move(y)){dirty=true;repaint();return true;}
        if(wk.movePiano(x)){repaint();return true;}
        if(wk.hover(x,y))repaint();
        if(knob>=0){change(y);return true;}
        if(!dragging){
            auto old=wk.pointer;
            if(wk.aim(pose,x,y,threeD)){
                if(old.point.face!=wk.pointer.point.face||old.item!=wk.pointer.item)dirty=true;
                repaint();return true;
            }
            return false;
        }
        if(!rotated&&abs(x-downX)+abs(y-downY)<4)return true;
        rotated=true;
        pose.yaw+=(x-downX)*.012f;
        pose.pitch=std::clamp(pose.pitch+(y-downY)*.01f,-1.45f,1.45f);
        downX=x;downY=y;dirty=true;return true;
    }
    bool onScroll(const ScrollEvent& e) override {
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
        if(wk.scrollPiano(x,y,e.delta.getX()?e.delta.getX():e.delta.getY())){repaint();return true;}
        if(!threeD||wk.picking||!ui::stage.contains(x,y))return false;
        wk.pointer={};
        pose.zoom=std::clamp(pose.zoom+float(e.delta.getY())*.07f,.55f,1.65f);
        dirty=true;return true;
    }
#ifdef FOUNDRY_PORTABLE_UI
    void onDisplay() override {
        auto canvas=view();
        if(canvas.w<2||canvas.h<2)return;
        display.paint(canvas,wk,pose,active,threeD);
        auto& screen=display.screen;
        glClearColor(17.f/255,19.f/255,21.f/255,1);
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
        if(canvas.w<2||canvas.h<2)return;
        cairo_save(c);
        CairoPainter g(c);
        g.color(ui::backgroundColor);cairo_paint(c);
        cairo_translate(c,canvas.x(),canvas.y());
        cairo_scale(c,canvas.scale(),canvas.scale());
        wk.background(g,active,threeD);
        if(threeD&&!wk.picking){
            g.backdrop();
            double sx=1,sy=1;
            cairo_surface_get_device_scale(cairo_get_target(c),&sx,&sy);
            double dx=W,dy=H;
            cairo_user_to_device_distance(c,&dx,&dy);
            int width=std::max(1,int(std::lround(dx*sx)));
            int height=std::max(1,int(std::lround(dy*sy)));
            if(dirty||viewport.w!=width||viewport.h!=height){
                wk.scene(pose);
                pixels.resize(size_t(width)*height);
                available=renderer.draw(pose,pixels.data(),width,height,&viewport);
            }
            if(available){
                auto image=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(pixels.data()),
                            CAIRO_FORMAT_ARGB32,width,height,width*4);
                cairo_surface_set_device_scale(image,double(width)/W,double(height)/H);
                cairo_set_source_surface(c,image,ui::stage.x,ui::stage.y);cairo_paint(c);cairo_surface_destroy(image);
            }else g.center(ui::stage,"3D unavailable  /  Use the piano below",ui::paper);
        }
        wk.draw(g,pose,active>=0&&active!=4,threeD);
        float alpha=wk.opacity();
        if(alpha>0){
            auto r=ui::caption;
            cairo_save(c);cairo_rectangle(c,r.x,r.y,r.w,r.h);cairo_clip(c);cairo_push_group(c);
            wk.caption(g);
            cairo_pop_group_to_source(c);cairo_paint_with_alpha(c,alpha);cairo_restore(c);
        }
        dirty=false;lastFrame=Clock::now();
        cairo_restore(c);
    }
#endif
public:
    Editor():UI(Canvas::width,Canvas::height){
        wk.studioPanel.options.multi=DISTRHO_PLUGIN_NUM_OUTPUTS>2;
        static_assert(Canvas::width==DISTRHO_UI_DEFAULT_WIDTH&&Canvas::height==DISTRHO_UI_DEFAULT_HEIGHT);
        setGeometryConstraints(Canvas::width*3/4,Canvas::height*3/4,true,false,false);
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
