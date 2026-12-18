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
#include "mesh.inc"
#include "Storage.hpp"
#include "Drag.hpp"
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
constexpr unsigned accent=0xffac65,cream=0xf8eddf,gray=0xb8b4b0;
static double density=1;
static int pixel(double v){return int(std::lround(v*density));}
template<class T>struct Buffer {
    std::vector<T> data;
    int w=0,h=0;
    void resize(int width,int height){
        w=width;h=height;data.resize(size_t(w)*h);
    }
    T* operator[](int y){return data.data()+size_t(y)*w;}
};
static Buffer<uint32_t> screen,under;
static Buffer<float> depth;
static Buffer<int8_t> picks;

struct Face {
    stbtt_fontinfo info{};
    struct Glyph{int x,y,w,h;double advance;std::vector<unsigned char> mask;};
    Glyph glyphs[95];
    int size;
    Face(const unsigned char* data,int points):size(points){stbtt_InitFont(&info,data,0);}
    void rebuild(){
        float scale=stbtt_ScaleForMappingEmToPixels(&info,float(size*density));
        for(int i=0;i<95;i++){
            Glyph& g=glyphs[i];int right,bottom,advance;
            stbtt_GetCodepointBitmapBox(&info,i+32,scale,scale,&g.x,&g.y,&right,&bottom);
            g.w=right-g.x;g.h=bottom-g.y;
            stbtt_GetCodepointHMetrics(&info,i+32,&advance,nullptr);
            g.advance=advance*scale;
            g.mask.resize(g.w*g.h);
            if(!g.mask.empty())stbtt_MakeCodepointBitmap(&info,g.mask.data(),g.w,g.h,g.w,scale,scale,i+32);
        }
    }
};
static Face regular(regularFont,14),heavy(heavyFont,16);
static Mesh mesh;
static Pose pose;
static bool threeD=true;
static float strength;
static SDL_Window* window;
static int active=-1;
static Uint32 hitTime;
void trigger(int note,int velocity){
    SDL_LockAudioDevice(device);
    if(queued<128)queue[queued++]={0,3,{144,(uint8_t)note,(uint8_t)velocity}};
    SDL_UnlockAudioDevice(device);
}
void rect(int x,int y,int w,int h,unsigned color){
    int x0=pixel(x),x1=pixel(x+w),y1=pixel(y+h);
    for(int j=pixel(y);j<y1;j++)std::fill(screen[j]+x0,screen[j]+x1,color);
}
void text(int x,int y,const char* s,unsigned color,bool strong=false){
    double cursor=x*density;
    int baseline=pixel(y);
    for(;*s;s++){
        if(*s<32||*s>126)continue;
        auto& g=(strong?heavy:regular).glyphs[*s-32];
        int start=int(std::lround(cursor))+g.x;
        for(int j=0;j<g.h;j++){
            int py=baseline+g.y+j;
            if(py<0||py>=screen.h)continue;
            for(int i=0;i<g.w;i++){
                unsigned a=g.mask[j*g.w+i];
                if(!a||start+i<0||start+i>=screen.w)continue;
                auto& p=screen[py][start+i];unsigned v=0;
                for(int b=0;b<24;b+=8)v|=((((p>>b)&255)*(255-a)+((color>>b)&255)*a)/255)<<b;
                p=v;
            }
        }
        cursor+=g.advance;
    }
}
// Small depth-buffered viewport. The same projected mesh drives drawing and picking.
void scene(){
    mesh.build(pose);
    int width=pixel(W),height=pixel(H),ox=pixel(10),oy=pixel(54);
    depth.resize(width,height);picks.resize(width,height);
    for(auto& v:mesh.triangles){v.x*=float(density);v.y*=float(density);}
    for(int y=0;y<height;y++){std::fill_n(depth[y],width,1.f);std::fill_n(picks[y],width,-1);}
    for(unsigned i=0;i<mesh.triangles.size();i+=3){
        auto a=mesh.triangles[i],b=mesh.triangles[i+1],c=mesh.triangles[i+2];
        float det=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
        if(fabsf(det)<.001f)continue;
        int x0=std::max(0,int(width/2+std::min({a.x,b.x,c.x})));
        int x1=std::min(width-1,int(width/2+std::max({a.x,b.x,c.x})));
        int y0=std::max(0,int(height/2-std::max({a.y,b.y,c.y})));
        int y1=std::min(height-1,int(height/2-std::min({a.y,b.y,c.y})));
        for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
            float dx=x-width/2-a.x,dy=height/2-y-a.y;
            float u=(dx*(c.y-a.y)-dy*(c.x-a.x))/det;
            float v=((b.x-a.x)*dy-(b.y-a.y)*dx)/det;
            if(u<0||v<0||u+v>1)continue;
            float z=a.z+u*(b.z-a.z)+v*(c.z-a.z);
            if(z>=depth[y][x])continue;
            depth[y][x]=z;picks[y][x]=mesh.articulation(i);
            unsigned rgb=0;
            for(int k=0;k<24;k+=8)rgb=(rgb<<8)|unsigned(((a.color>>k)&255)*(1-u-v)+((b.color>>k)&255)*u+((c.color>>k)&255)*v);
            screen[y+oy][x+ox]=rgb;
        }
    }
}
void draw(){
    auto surface=SDL_GetWindowSurface(window);
    if(!surface||surface->w<2||surface->h<2)return;
    Canvas canvas{surface->w,surface->h};
    if(screen.data.empty()||density!=canvas.scale()){
        density=canvas.scale();
        screen.resize(pixel(960),pixel(580));
        regular.rebuild();heavy.rebuild();
    }
    wk.shape(pose,wk.bell);
    unsigned t=SDL_GetTicks()-hitTime;
    if((!threeD||active==4)&&t>=140)active=-1;

    rect(0,0,960,580,0x161719);rect(0,54,530,354,0x242529);rect(530,54,430,354,0x1c1d20);
    if(threeD){
        if(active>=0){
            SDL_LockAudioDevice(device);
            unsigned code=unsigned(wk.values()[5]);
            pose.response(unsigned(wk.values()[16]));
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
        wk.scene(pose);scene();
    }
    else for(int i=0;i<2;i++){
        int x=22+i*250;
        bool lit=active==2*i||active==(i?1:3);
        rect(x,104,236,238,lit?accent:0x343639);
        rect(x,104,236,3,accent);
        text(x+22,213,i?"BODY":"MOUTH",lit?0x161719:cream,true);
        text(x+22,245,i?"High tap":"Low accent",lit?0x161719:gray);
    }
    text(22,33,"FOUNDRY",cream,true);
    int profile=int(wk.values()[6]);
    rect(153,10,243,34,0x303135);
    text(162,33,"<",accent,true);
    text(189,32,bells[profile].name,cream);
    text(373,33,">",accent,true);

    if(threeD)text(427,80,"Reset view",cream);
    text(20,397,threeD?"Drag to rotate    /    Scroll to zoom    /    Right-click to mute":"Click to play    /    Right-click to mute",gray);
    wk.draw(rect,text,pose,active>=0&&active!=4,threeD);
    float alpha=wk.opacity();
    if(alpha>0){
        int x=pixel(145),y=pixel(Workshop::captionY);
        under.resize(pixel(385)-x,pixel(Workshop::captionY+32)-y);
        for(int i=0;i<under.h;i++)std::copy_n(screen[y+i]+x,under.w,under[i]);
        wk.caption(rect,text);
        for(int i=0;i<under.h;i++)for(int j=0;j<under.w;j++){
            auto& px=screen[y+i][x+j];unsigned mixed=0;
            for(int shift=0;shift<24;shift+=8)
                mixed|=unsigned(((px>>shift)&255)*alpha+((under[i][j]>>shift)&255)*(1-alpha)+.5f)<<shift;
            px=mixed;
        }
    }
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
    window=SDL_CreateWindow("Foundry   /   Campana",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,960,580,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
    if(!window)return 2;
    SDL_SetWindowMinimumSize(window,768,464);
    SDL_AudioSpec format{};format.freq=48000;format.channels=2;format.format=AUDIO_F32SYS;format.samples=256;format.callback=audio;
    synth.activate();
    device=SDL_OpenAudioDevice(nullptr,0,&format,nullptr,0);
    if(!device){SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Audio unavailable",SDL_GetError(),window);return 3;}
    openMidi();SDL_PauseAudioDevice(device,0);
    bool running=true,dirty=true,drag=false,moved=false;
    int slider=-1,x0=0,y0=0,testIndex=0;
    Uint32 next=0;
    auto cycle=[&](int direction){
        SDL_LockAudioDevice(device);
        int index=(int(wk.values()[6])+direction+bellCount)%bellCount;
        wk.values()[6]=index;synth.setParameterValue(wk.base()+6,float(index));
        SDL_UnlockAudioDevice(device);
        dirty=true;
    };
    auto change=[&](int x){
        float v=wk.slider(slider,x);wk.a[slider]=v;
        SDL_LockAudioDevice(device);synth.setParameterValue(slider,v);SDL_UnlockAudioDevice(device);
        dirty=true;
    };
    auto playKey=[&](int note){
        if(note<0)return;
        if(note>=phraseBase){trigger(noteForAction(wk.a,note),115);return;}
        wk.bell=note/5;wk.clampSelection();active=-1;
        trigger(noteForAction(wk.a,note),note%5==1?82:112);dirty=true;
    };
    while(running){
        pollMidi();
        if(test&&SDL_GetTicks()>=next){
            if(testIndex==5)break;
            postNote(midiBase(wk.a)+testIndex++,108);next=SDL_GetTicks()+260;
        }
        SDL_Event e;
        if(SDL_WaitEventTimeout(&e,10)){
            Canvas canvas{};
            SDL_GetWindowSize(window,&canvas.w,&canvas.h);
            if(e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP){
                e.button.x=canvas.localX(e.button.x);e.button.y=canvas.localY(e.button.y);
            }else if(e.type==SDL_MOUSEMOTION){
                e.motion.x=canvas.localX(e.motion.x);e.motion.y=canvas.localY(e.motion.y);
            }
            switch(e.type){
            case SDL_QUIT:running=false;break;
            case SDL_WINDOWEVENT:if(e.window.event==SDL_WINDOWEVENT_DISPLAY_CHANGED||e.window.event==SDL_WINDOWEVENT_EXPOSED||e.window.event==SDL_WINDOWEVENT_SIZE_CHANGED)dirty=true;break;
            case SDL_USEREVENT+1:{
                int d=e.user.code;SDL_LockAudioDevice(device);
                if(queued<128)queue[queued++]={0,3,{(uint8_t)d,(uint8_t)(d>>8),(uint8_t)(d>>16)}};
                SDL_UnlockAudioDevice(device);break;}
            case SDL_USEREVENT:trigger(e.user.code/128,e.user.code%128);dirty=true;break;
            case SDL_KEYDOWN:{
                if(e.key.keysym.sym==SDLK_LEFT)cycle(-1);
                if(e.key.keysym.sym==SDLK_RIGHT)cycle(1);
                if(e.key.keysym.sym==SDLK_ESCAPE)running=false;
                if(!e.key.repeat&&!(e.key.keysym.mod&(KMOD_CTRL|KMOD_ALT|KMOD_GUI)))playKey(wk.letter(e.key.keysym.sym));
                break;}
            case SDL_MOUSEBUTTONDOWN:{
                int x=e.button.x,y=e.button.y;
                if(wk.click(x,y,threeD,[&](int i,float v){
                    if(i==162&&v==2)v=1;
                    wk.a[i]=v;SDL_LockAudioDevice(device);synth.setParameterValue(i,v);SDL_UnlockAudioDevice(device);
                })){active=-1;dirty=true;}
                else if(y>=10&&y<44&&x>=153&&x<396)cycle(x<187||e.button.button==3?-1:1);
                else if(vibrationButton.contains(x,y)){pose.vibrate=!pose.vibrate;pose.vibration=0;dirty=true;}
                else if(modelButton.contains(x,y)){threeD=!threeD;dirty=true;drag=false;}
                else if(!threeD&&x<530&&y<408){
                    int pad=flatPad(x,y,e.button.button==3);
                    if(pad>=0){trigger(noteForAction(wk.a,5*wk.bell+pad),112);dirty=true;}
                }
                else if(y>=446)playKey(wk.pianoAt(x,y));
                else if(wk.at(x,y)>=0){slider=wk.at(x,y);change(x);}
                else if(x>=423&&x<525&&y>=55&&y<88){pose.yaw=.48f;pose.pitch=-.47f;pose.zoom=1;dirty=true;}
                else if(x<530){
                    int u=pixel(x-10),v=pixel(y-54);
                    if(u>=0&&v>=0&&u<picks.w&&v<picks.h&&picks[v][u]>=100){
                        wk.bell=wk.micDrag=picks[v][u]-100;wk.page=9;x0=x;y0=y;active=-1;dirty=true;break;
                    }
                    drag=true;moved=false;x0=x;y0=y;}
                break;}
            case SDL_MOUSEBUTTONUP:{
                int x=pixel(e.button.x-10),y=pixel(e.button.y-54);
                if(drag&&!moved&&x>=0&&x<picks.w&&y>=0&&y<picks.h&&picks[y][x]>=0&&picks[y][x]<phraseBase){
                    int p=picks[y][x];if(wk.rack){wk.bell=p/5;wk.clampSelection();p%=5;active=-1;}trigger(noteForAction(wk.a,5*wk.bell+(e.button.button==3?(p?1:3):p)),112);dirty=true;
                }
                drag=false;slider=-1;wk.micDrag=-1;break;}
            case SDL_MOUSEMOTION:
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
                if(slider>=0)change(e.motion.x);
                else if(drag){
                    int dx=e.motion.x-x0,dy=e.motion.y-y0;
                    if(moved||abs(dx)+abs(dy)>3){
                        pose.yaw+=dx*.012f;pose.pitch=std::clamp(pose.pitch+dy*.01f,-1.45f,1.45f);
                        x0=e.motion.x;y0=e.motion.y;dirty=moved=true;
                    }
                }break;
            case SDL_MOUSEWHEEL:if(!threeD)break;pose.zoom=std::clamp(pose.zoom+.07f*e.wheel.y,.55f,1.65f);dirty=true;break;
            }
        }
        wk.dragFile.poll();
        SDL_LockAudioDevice(device);
        if(wk.a[ccMeter]!=synth.a[ccMeter]){
            wk.receive(int(synth.a[ccMeter]),[&](int i,float v){wk.a[i]=v;synth.setParameterValue(i,v);});dirty=true;
        }
        for(int i=cpuMeter;i<total;i++){
            if(i==slotsId)i=extraBands;
            if((wk.page>=12||wk.compact)&&wk.a[i]!=synth.a[i])dirty=true;
            wk.a[i]=synth.a[i];
        }
        float phrase=synth.getParameterValue(phraseMeter);
        if(phrase!=wk.a[phraseMeter]){wk.a[phraseMeter]=phrase;dirty=true;}
        for(int b=0;b<slots(wk.a);b++){
            int k=baseFor(b);
            for(auto mapping:performanceCCs){
                int i=k+mapping.field;
                if(wk.a[i]!=synth.a[i]){wk.a[i]=synth.a[i];dirty=true;}
            }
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
