// SPDX-License-Identifier: MIT
#define SDL_MAIN_HANDLED
#define NOMINMAX
#include <SDL.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <vector>
#include <cstring>
#include <cstdio>
#include "voice.inc"
#include "../Art.hpp"
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
#include "vendor/pulso/common/include/pm/ui/file_drag.hpp"
using MidiDrag = pm::ui::FileDrag;
#include "Panel.hpp"
static Workshop wk;
#include "font.inc"
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "vendor/bgfx/3rdparty/stb/stb_truetype.h"
#include "midi.hpp"
using namespace foundry;
static Foundry synth;
static SDL_AudioDeviceID device;
static MidiEvent queue[128];
static unsigned queued;
static float level;
static void audio(void*,Uint8* data,int bytes){
    float* out=(float*)data;
    int frames=bytes/sizeof(float)/2;
    for(int offset=0;offset<frames;offset+=512){
        float left[512],right[512];float* stereo[]={left,right};
        int n=std::min(512,frames-offset);
        synth.run(nullptr,stereo,n,queue,queued);queued=0;
        for(int i=0;i<n;i++){
            *out++=left[i];*out++=right[i];
            level=std::max(level,std::abs(left[i]));
        }
    }
}
#include "SoftwareCanvas.hpp"
static SoftwareCanvas display;
static Pose pose;
static bool threeD=true;
static float strength;
static SDL_Window* window;
static int active=-1;
static Uint32 hitTime;
void trigger(int note,int velocity,int channel=0){
    SDL_LockAudioDevice(device);
    if(queued<128)queue[queued++]={0,3,{(uint8_t)(144|channel),(uint8_t)note,(uint8_t)velocity}};
    SDL_UnlockAudioDevice(device);
}
void draw(){
    auto surface=SDL_GetWindowSurface(window);
    if(!surface||surface->w<2||surface->h<2)return;
    Canvas canvas{surface->w,surface->h};
    wk.shape(pose,wk.bell);
    unsigned t=SDL_GetTicks()-hitTime;
    if((!threeD||active==4)&&t>=140)active=-1;

    if(threeD){
        if(active>=0){
            SDL_LockAudioDevice(device);
            unsigned code=unsigned(wk.values()[5]);
            foundry::applyResponse(pose,unsigned(wk.values()[16]));
            pose.ring(unsigned(wk.values()[17]));
            SDL_UnlockAudioDevice(device);
            if(code)pose.contact(code);

            swing(pose,t*.001f,strength,active==1||active==3,active==4);
            if(t>=(wk.view==3?1300:400)&&(!pose.vibrate||(pose.wavePower<.004f&&pose.ringEnergy<.01f)))active=-1;
        }
        if(active<0){
            pose.position=wk.values()[3]*.01f;
            pose.angle=wk.values()[9]*.017453293f;pose.grip=wk.values()[8]*.01f;
            pose.hit=pose.flash=pose.wavePower=pose.vibration=0;
        }
    }
    display.paint(canvas,wk,pose,active,threeD);
    auto& screen=display.screen;
    SDL_Rect dst{canvas.x(),canvas.y(),screen.w,screen.h};
    if(screen.w!=surface->w||screen.h!=surface->h)SDL_FillRect(surface,nullptr,0);
    auto src=SDL_CreateRGBSurfaceWithFormatFrom(screen.data.data(),screen.w,screen.h,32,screen.w*4,SDL_PIXELFORMAT_RGB888);
    if(!src)return;
    SDL_BlitSurface(src,nullptr,surface,&dst);
    SDL_FreeSurface(src);
    SDL_UpdateWindowSurface(window);
}
int main(int argc,char** argv){
    bool test=argc>1&&!strcmp(argv[1],"--test");
    SDL_SetMainReady();
#ifdef _WIN32
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_SCALING,"1");
#endif
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_TIMER))return 1;
    window=SDL_CreateWindow("Foundry   /   Campana",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,Canvas::width,Canvas::height,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
    if(!window)return 2;
    SDL_SetWindowMinimumSize(window,Canvas::width*3/4,Canvas::height*3/4);
    SDL_AudioSpec format{};format.freq=48000;format.channels=2;format.format=AUDIO_F32SYS;format.samples=256;format.callback=audio;
    synth.studio.options.setup(pm::model::bell,parameterCount+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::extension(maxSlots)));
    synth.activate();
    device=SDL_OpenAudioDevice(nullptr,0,&format,nullptr,0);
    if(!device){SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Audio unavailable",SDL_GetError(),window);return 3;}
    openMidi();SDL_PauseAudioDevice(device,0);
    bool running=true,dirty=true,drag=false,moved=false;
    int knob=-1,x0=0,y0=0,testIndex=0;
    Uint32 next=0;
    auto cycle=[&](int direction){
        SDL_LockAudioDevice(device);
        int index=stepProfile(int(wk.values()[6]),direction);
        wk.values()[6]=index;synth.setParameterValue(wk.base()+6,float(index));
        SDL_UnlockAudioDevice(device);
        dirty=true;
    };
    auto change=[&](int y){
        float v=wk.turned(knob,y);wk.a[knob]=v;
        SDL_LockAudioDevice(device);synth.setParameterValue(knob,v);SDL_UnlockAudioDevice(device);
        dirty=true;
    };
    auto playKey=[&](int note){
        if(note<0)return;
        int midiKey=note>=128?note-128:noteForAction(wk.a,note);
        auto route=wk.book().route(midiKey);
        if(route.silent())return;
        if(route.assigned()){
            wk.bell=route.part;wk.rackSlots.reveal(wk.bell);
            int velocity=wk.strikes.targets[wk.bell].velocity;
            trigger(midiKey,velocity);
            dirty=true;return;
        }
        if(note<0)return;
        if(note>=phraseBase){trigger(noteForAction(wk.a,note),115);return;}
        wk.bell=note/5;wk.clampSelection();active=-1;
        trigger(noteForAction(wk.a,note),wk.strikes.targets[wk.bell].velocity);dirty=true;
    };
    wk.studioPanel.standalone=true;
    auto write=[&](int i,float v){
        if(wk.studioPanel.modelChange(i,v)){
            SDL_LockAudioDevice(device);
            synth.studio.options.set(i-wk.studioPanel.options.base,v);
            SDL_UnlockAudioDevice(device);
            dirty=true;return;
        }
        if(i>=parameterCount){
            int field=i-parameterCount;
            wk.studioPanel.values.set(field,v,pm::dsp::studio::microphone);
            SDL_LockAudioDevice(device);synth.studio.set(field,v,pm::dsp::studio::microphone);SDL_UnlockAudioDevice(device);
            dirty=true;return;
        }
        if(i==162&&v==2)v=1;
        v=clean(i,v);
        wk.a[i]=v;SDL_LockAudioDevice(device);synth.setParameterValue(i,v);SDL_UnlockAudioDevice(device);
    };
    while(running){
        pollMidi();
        if(test&&SDL_GetTicks()>=next){
            if(testIndex==5)break;
            postNote(midiBase(wk.a)+testIndex++,108);next=SDL_GetTicks()+260;
        }
        SDL_Event e;
        if(wk.studioPanel.inspecting()||(wk.studioPanel.expanded&&wk.studioPanel.open&&wk.studioPanel.sectionIndex==3)){
            SDL_LockAudioDevice(device);
            for(int j=pm::model::fields;j<pm::model::count;++j)
                wk.studioPanel.options.v[j]=synth.studio.options.v[j];
            SDL_UnlockAudioDevice(device);
            wk.studioPanel.phase=.005*SDL_GetTicks();dirty=true;
        }
        if(SDL_WaitEventTimeout(&e,10)){
            if(e.type==SDL_DROPFILE){
                synth.studio.measured.load(e.drop.file,48000);
                SDL_free(e.drop.file);continue;
            }
            Canvas canvas{};
            SDL_GetWindowSize(window,&canvas.w,&canvas.h);
            if(e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP){
                e.button.x=canvas.localX(e.button.x);e.button.y=canvas.localY(e.button.y);
            }else if(e.type==SDL_MOUSEMOTION){
                e.motion.x=canvas.localX(e.motion.x);e.motion.y=canvas.localY(e.motion.y);
            }
            if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_FOCUS_LOST)wk.studioPanel.blur();
            if(e.type==SDL_KEYDOWN&&!wk.input.active()&&wk.stripVisible()&&
               !(e.key.keysym.mod&(KMOD_CTRL|KMOD_ALT|KMOD_GUI))&&
               wk.studioPanel.key(pose,threeD,e.key.keysym.sym==SDLK_HOME,
                    pm::ui::editorKey(e.key.keysym.sym,SDLK_KP_0,SDLK_KP_1,SDLK_KP_ENTER,SDLK_KP_PERIOD,SDLK_KP_MINUS),write)){
                wk.pickerReady=false;dirty=true;
            }else if((e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP)&&
                     wk.studioPanel.mouse(wk.micStrip(),wk.stripVisible(),threeD,
                         e.button.x,e.button.y,e.type==SDL_MOUSEBUTTONDOWN,e.button.button==SDL_BUTTON_MIDDLE,
                         SDL_GetModState()&KMOD_SHIFT,SDL_GetModState()&KMOD_CTRL,write)){
                if(e.type==SDL_MOUSEBUTTONDOWN)wk.input.cancel();
                dirty=true;
            }else if(e.type==SDL_MOUSEMOTION&&wk.studioPanel.move(pose,e.motion.x,e.motion.y,write)){
                wk.pickerReady=false;dirty=true;
            }else switch(e.type){
            case SDL_QUIT:running=false;break;
            case SDL_WINDOWEVENT:
                if(e.window.event==SDL_WINDOWEVENT_FOCUS_LOST){wk.input.cancel();wk.keyEditor.drag=wk.pointPad.drag=-1;knob=wk.micDrag=wk.strikes.drag=-1;wk.pianoDrag=Workshop::idle;drag=false;dirty=true;}
                if(e.window.event==SDL_WINDOWEVENT_DISPLAY_CHANGED||e.window.event==SDL_WINDOWEVENT_EXPOSED||e.window.event==SDL_WINDOWEVENT_SIZE_CHANGED)dirty=true;break;
            case SDL_USEREVENT+1:{
                int d=e.user.code;SDL_LockAudioDevice(device);
                if(queued<128)queue[queued++]={0,3,{(uint8_t)d,(uint8_t)(d>>8),(uint8_t)(d>>16)}};
                SDL_UnlockAudioDevice(device);break;}
            case SDL_USEREVENT:
                trigger((e.user.code>>7)&127,e.user.code&127,e.user.code>>14);
                dirty=true;break;
            case SDL_KEYDOWN:{
                if(wk.input.active()){
                    if(!(e.key.keysym.mod&(KMOD_CTRL|KMOD_ALT|KMOD_GUI)))
                        wk.type(pm::ui::editorKey(e.key.keysym.sym,SDLK_KP_0,SDLK_KP_1,SDLK_KP_ENTER,SDLK_KP_PERIOD,SDLK_KP_MINUS),write);
                    dirty=true;break;
                }
                if(e.key.keysym.sym==SDLK_LEFT)cycle(-1);
                if(e.key.keysym.sym==SDLK_RIGHT)cycle(1);
                if(e.key.keysym.sym==SDLK_ESCAPE){
                    if(wk.picking){wk.picking=false;dirty=true;}
                    else running=false;
                }
                if(!e.key.repeat&&!(e.key.keysym.mod&(KMOD_CTRL|KMOD_ALT|KMOD_GUI)))playKey(wk.letter(e.key.keysym.sym));
                break;}
            case SDL_MOUSEBUTTONDOWN:{
                int x=e.button.x,y=e.button.y;
                if(wk.stageControl(pose,x,y)){
                    if(ui::strikePanel.contains(x,y))threeD=true;
                    dirty=true;break;
                }
                if(!wk.picking&&ui::strikeButton.contains(x,y)){
                    threeD=true;
                    synth.auditions.push(wk.strikes.hit(wk.bell,e.button.button==3));
                    active=-1;dirty=true;break;
                }
                if(wk.click(x,y,threeD,write,e.button.button==3)){active=-1;dirty=true;}
                else if(ui::vibration.contains(x,y)){pose.vibrate=!pose.vibrate;pose.vibration=0;dirty=true;}
                else if(ui::model.contains(x,y)){threeD=!threeD;dirty=true;drag=false;}
                else if(!threeD&&ui::stage.contains(x,y)){
                    int pad=wk.flatPad(x,y,e.button.button==3);
                    if(pad>=0){trigger(noteForAction(wk.a,5*wk.bell+pad),wk.strikes.targets[wk.bell].velocity);dirty=true;}
                }
                else if(wk.beginPianoDrag(x,y))dirty=true;
                else if(int note=wk.pressPiano(x,y,write);note>=0)playKey(note);
                else if(int target=wk.at(x,y);target>=0){knob=wk.beginTurn(target,y);}
                else if(threeD&&ui::resetView.contains(x,y)){pose.resetView();dirty=true;}
                else if(threeD&&ui::stage.contains(x,y)){
                    int item=wk.pick(pose,x,y).item;
                    if(item>=100){
                        wk.bell=wk.micDrag=item-100;wk.clampSelection();wk.page=9;x0=x;y0=y;active=-1;dirty=true;break;
                    }
                    drag=true;moved=false;x0=x;y0=y;}
                break;}
            case SDL_MOUSEBUTTONUP:{
                wk.keyEditor.drag=wk.pointPad.drag=-1;
                if(wk.strikes.drag>=0){wk.strikes.drag=-1;break;}
                if(wk.pianoDrag!=Workshop::idle){
                    playKey(wk.endPianoDrag(e.button.x,e.button.y,write));dirty=true;break;
                }
                if(drag&&!moved){
                    auto hit=wk.pick(pose,e.button.x,e.button.y);
                    if(hit.point.face){
                        auto stroke=wk.tap(hit,e.button.button==3);
                        synth.auditions.push(stroke);active=-1;dirty=true;
                    }
                }
                drag=false;knob=-1;wk.micDrag=-1;break;}
            case SDL_MOUSEMOTION:
                if(wk.keyEditor.move(e.motion.x,e.motion.y,wk.book(),write)){dirty=true;break;}
                if(wk.pointPad.drag>=0){wk.editPoint(e.motion.x,e.motion.y,false,false,write);dirty=true;break;}
                if(wk.strikes.move(e.motion.y)){dirty=true;break;}
                if(wk.movePiano(e.motion.x)){dirty=true;break;}
                if(wk.micDrag>=0){
                    SDL_LockAudioDevice(device);
                    for(int j:{32,33}){
                        int i=baseFor(wk.micDrag)+j;
                        wk.a[i]=clean(i,wk.a[i]+(j==32?e.motion.y-y0:e.motion.x-x0)*.55f);
                        synth.setParameterValue(i,wk.a[i]);
                    }
                    SDL_UnlockAudioDevice(device);x0=e.motion.x;y0=e.motion.y;dirty=true;break;
                }
                if(wk.hover(e.motion.x,e.motion.y))dirty=true;
                if(!drag&&knob<0&&wk.aim(pose,e.motion.x,e.motion.y,threeD))dirty=true;
                if(knob>=0)change(e.motion.y);
                else if(drag){
                    int dx=e.motion.x-x0,dy=e.motion.y-y0;
                    if(moved||abs(dx)+abs(dy)>3){
                        pose.yaw+=dx*.012f;pose.pitch=std::clamp(pose.pitch+dy*.01f,-1.45f,1.45f);
                        x0=e.motion.x;y0=e.motion.y;dirty=moved=true;
                    }
                }break;
            case SDL_MOUSEWHEEL:{
                int x,y;SDL_GetMouseState(&x,&y);
                x=canvas.localX(x);y=canvas.localY(y);
                if(wk.scrollPiano(x,y,e.wheel.x?e.wheel.x:e.wheel.y)){dirty=true;break;}
                if(!threeD||wk.picking||!ui::stage.contains(x,y))break;
                wk.pointer={};pose.zoom=std::clamp(pose.zoom+.07f*e.wheel.y,.55f,1.65f);dirty=true;break;}
            }
        }
        wk.dragFile.poll();
        SDL_LockAudioDevice(device);
        if(wk.a[ccMeter]!=synth.a[ccMeter]){
            wk.receive(int(synth.a[ccMeter]),[&](int i,float v){wk.a[i]=v;synth.setParameterValue(i,v);});dirty=true;
        }
        for(int i=cpuMeter;i<gestureStart;i++){
            if(i==slotsId)i=extraBands;
            if((wk.page>=12||wk.compact)&&wk.a[i]!=synth.a[i])dirty=true;
            wk.a[i]=synth.a[i];
        }
        float phrase=synth.getParameterValue(phraseMeter);
        if(phrase!=wk.a[phraseMeter]){wk.a[phraseMeter]=phrase;dirty=true;}
        for(int b=0;b<slots(wk.a);b++){
            int k=baseFor(b);
            for(int i=gestureId(b);i<gestureId(b+1);i++){
                if(wk.a[i]!=synth.a[i]){wk.a[i]=synth.a[i];dirty=true;}
            }
            for(auto mapping:performanceCCs){
                int i=k+mapping.field;
                if(wk.a[i]!=synth.a[i]){wk.a[i]=synth.a[i];dirty=true;}
            }
            wk.contacts[b]=Contact::unpack(unsigned(synth.getParameterValue(total+b)));
            unsigned code=unsigned(synth.getParameterValue(k+5));
            if(code!=unsigned(wk.a[k+5]))wk.strike(b,code);
            if(code!=unsigned(wk.a[k+5])&&b==wk.bell){
                active=(code>>7)&7;strength=(code&127)/127.f;
                pose.body=active==1||active==2;hitTime=SDL_GetTicks();dirty=true;
            }
            wk.a[k+5]=float(code);
            if(b==wk.bell||wk.rack){
                for(int j:{16,17,39}){
                    float v=synth.getParameterValue(k+j);
                    if(j==39&&wk.view==2&&threeD&&wk.a[k+j]!=v)dirty=true;
                    wk.a[k+j]=v;
                }
            }
        }
        SDL_UnlockAudioDevice(device);
        static Uint32 last;
        if((dirty||wk.fading||(threeD&&wk.moving())||(active>=0&&(threeD||SDL_GetTicks()-hitTime>=140)))&&SDL_GetTicks()-last>=17){draw();last=SDL_GetTicks();dirty=false;}
    }
    closeMidi();SDL_CloseAudioDevice(device);
    if(test)SDL_SaveBMP(SDL_GetWindowSurface(window),"Foundry-test.bmp");
    SDL_DestroyWindow(window);SDL_Quit();
    return test&&(!(level>.1f&&level<=1)||testIndex!=5)?4:0;
}
