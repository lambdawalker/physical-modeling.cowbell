// SPDX-License-Identifier: MIT
#pragma once
#include <bgfx/bgfx.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include <mutex>
#include "Shaders.h"

namespace foundry {
constexpr int W=604,H=376;
struct Vertex {float x,y,z; uint32_t color;};
struct Pose {
    int layout=0,standType=0,mount=0,mic=0;
    bool exploded=false;
    float dent=0,asym=0;
    const Pose* group=nullptr;
    int selected=0,count=4;
    bool striker=true;
    float micDistance=30,micAngle=0;
    int mode=1,metal=0,stick=0;
    unsigned heat=0;
    float hand=50,length=1,width=1,depth=1,diameter=1,thickness=1,wear=0,scuff=0;
    static constexpr float initialYaw=.48f,initialPitch=-.47f;
    float yaw=initialYaw, pitch=initialPitch, zoom=1.f, hit=0, position=.27f, angle=0;
    void resetView(){yaw=initialYaw;pitch=initialPitch;zoom=1.f;}
    bool vibrate=true;
    float waveAge=0,wavePower=0,ringEnergy=0;
    float pitchRatio=1,decayRatio=1;
    float hardness=.72f,grip=0,level=0,hz=540,decay=.65f,vibration=0,flash=0;
    void response(unsigned code){
        hardness=(code&255)/255.f;grip=((code>>8)&255)/255.f;level=(code>>16)*.05f-6;
    }
    void ring(unsigned code){hz=code&1023;decay=(code>>10)*.001f;}
    void contact(unsigned code){
        position=float((code>>11)&127)/127;
        angle=(float(code>>18)*2-15)*.017453293f;
    }
    float lip=0,slide=0;
    bool body=false,bloom=false;
};
// A fast approach, a brief contact frame and a damped return.
// Evaluate from elapsed time so the trajectory is independent of frame rate.
inline void swing(Pose& p,float t,float velocity,bool muted,bool choke){
    p.hit=p.flash=p.vibration=p.wavePower=p.waveAge=p.ringEnergy=0;
    if(choke)return;
    if(p.mode==3)t*=.32f;
    float energy=std::clamp(velocity*powf(10,p.level/20.f),0.f,1.25f);
    float attack=.052f-.022f*std::min(1.f,energy);
    float release=attack+.023f+.022f*(1-p.hardness);
    if(t<attack){
        float u=t/attack;
        p.hit=u*u*(2-u);
    }else{
        float age=t-attack;
        float loss=6.91f/std::max(.04f,p.decay*p.decayRatio)+46*p.grip*p.grip+(muted&&!p.bloom?60:0);
        float envelope=energy*expf(-age*loss);
        // Time-stretch the visible wave so its individual crests remain legible.
        p.waveAge=age;
        p.wavePower=std::min(1.f,energy*1.24f)*expf(-age*(2.f+.20f*loss))
                    *std::clamp((.46f-age)*10,0.f,1.f);
        p.flash=std::min(1.f,energy*1.5f)*std::clamp(1.f-age/(muted?.145f:.23f),0.f,1.f);
        // Slow visual proxy for the much faster shell vibration.
        if(p.vibrate){
            p.ringEnergy=envelope;
            float phase=age*std::clamp(22.f+.032f*p.hz*p.pitchRatio,25.f,62.f);
            float wave=.78f*sinf(phase)+.22f*sinf(phase*1.49f);
            p.vibration=(p.mode==3?.145f:.064f)*envelope*wave*(p.body?.68f:1.f)*cosf(p.angle);
        }
        float u=std::clamp((t-release)/(.18f+.12f*energy),0.f,1.f);
        float rebound=(muted?1.6f:2.6f)+1.8f*p.hardness*energy;
        p.hit=(1-u)*(1-u)*(1-rebound*u);
    }
}
struct Mesh {
    std::vector<Vertex> triangles;
    Pose pose;
    bool rack=false,tilted=false;
    float offsetX=0,offsetY=0;
    struct Range{size_t start,lip,end,marker,stop,mic,finish;bool body;} ranges[13];
    size_t micBegin=0,lipBegin=0,lipEnd=0,markerBegin=0,markerEnd=0;
    int articulation(size_t i)const{
        if(rack){
            for(int b=0;b<pose.count;b++){
                const auto& r=ranges[b];
                if(i>=r.mic&&i<r.finish)return 100+b;
                if(i>=r.start&&i<r.mic)
                    return b*5+((i>=r.lip&&i<r.end)||(i>=r.marker&&i<r.stop&&!r.body)?0:2);
            }
            return -1;
        }
        if(i>=micBegin)return 100+pose.selected;
        return (i>=lipBegin&&i<lipEnd)||(i>=markerBegin&&i<markerEnd&&!pose.body)?0:2;
    }
    static unsigned byte(float x){return unsigned(std::clamp(x,0.f,255.f));}
    Vertex point(float x,float y,float z,float nx,float nz,float grain,int material) {
        if(material!=3){
            x*=pose.width;z*=pose.depth;y*=pose.length;
            float bend=std::clamp((1-y)*.5f,0.f,1.f);
            // The flared lip flexes most. Opposite walls spread and
            // contract while the crown and striker stay independent.
            z-=pose.dent*.14f*expf(-13*(x*x+y*y))*std::max(0.f,nz);
            x+=pose.asym*bend*.086f;
            if(pose.exploded)y-=.26f;
            float flex=pose.vibration*bend*bend;
            z*=1.f+2.1f*flex;
            x*=1.f-.72f*flex;
            nx+=flex*.55f*nz;
        }
        // Rotate about the clamp at the crown. Keep the rail and posts upright.
        if(tilted){
            float dy=y-pose.length;
            y=pose.length+.70710678f*(dy+z);
            z=.70710678f*(z-dy);
        }
        x+=offsetX;y+=offsetY;
        float c=cosf(pose.yaw),s=sinf(pose.yaw);
        float u=x*c+z*s, v=z*c-x*s;
        float a=cosf(pose.pitch), b=sinf(pose.pitch);
        float height=y*a-v*b, depth=y*b+v*a;
        float dx=nx*c+nz*s,dz=nz*c-nx*s;
        float light=std::max(0.f,.75f*dz-.6f*dx);
        float shine=powf(std::max(0.f,.96f*dz-.28f*dx),18);
        float edge=powf(1-std::min(1.f,fabsf(dz)),3);
        float value=32+light*38+shine*54+edge*58+19*(y-offsetY)+grain;
        // A broad, soft reflection across the brushed steel, with darker
        // edges where the folded sides turn away from the studio light.
        if(material!=3&&(pose.metal==0||pose.metal==8)){
            float across=x-offsetX;
            float strip=std::max(0.f,1-fabsf(across+.31f+.50f*dx));
            value=16+light*26+shine*12+edge*39+grain+11*(y-offsetY)
                  +57*strip*strip*std::max(0.f,dz);
        }
        float r=value*.98f,g=value,bv=value*1.11f;
        if(material!=3){
            switch(pose.metal){
            case 3:r=value*.52f+edge*70;g=value*1.31f+edge*110;bv=value*1.56f+edge*130;break;
            case 4:r=value*1.44f+54;g=value*1.42f+53;bv=value*1.39f+44;break;
            case 5:r=value*1.33f+grain*4;g*=.78f;bv*=.36f;break;
            case 6:r*=1.61f;g*=.91f;bv*=.48f;break;
            case 7:r*=1.42f;g*=1.51f;bv*=1.55f;break;
            }
        }
        if(material!=3&&pose.metal==2){r*=1.55f;g*=1.18f;bv*=.61f;}
        if(material!=3&&pose.metal==1){r*=1.25f;g*=1.32f;bv*=1.42f;}
        r+=grain*pose.wear*.07f;g-=pose.wear*.16f;bv-=pose.wear*.22f;
        if(material!=3&&pose.grip>0){
            float pressure=pose.grip*std::max(0.f,1-std::abs(y/pose.length-(.86f-.006f*pose.hand))*4);
            r+=45*pressure;g+=25*pressure;bv-=20*pressure;
        }
        if(pose.mode==2 && material!=3){
            float heat=0;
            for(int j=0;j<4;j++)heat+=((pose.heat>>(6*j))&63)*fabsf(sinf((y-1)*(j+1)*1.8f+x*j*3));
            r=24+heat*2.5f;g=54+heat;bv=140-heat*.8f;
        }
        if(material==1){r*=.32f;g*=.32f;bv*=.32f;}
        if(material==2){
            float trim=54+32*shine;
            r+=trim;g+=trim*.73f;bv+=trim*.55f;
        }
        if(rack){
            float fit=std::min(1.f,4.20f/pose.count);
            float scale=pose.zoom*64*fit/(1-.034f*depth*fit);
            return {u*scale,(height+.39f)*scale,.5f-depth*.072f*fit,
                0xff000000u|byte(r)|(byte(g)<<8)|(byte(bv)<<16)};
        }
        float scale=pose.zoom*94/(1-.062f*depth);
        height+=.41f;
        return {(u*.95f+height*.31f)*scale, (height*.95f-u*.31f)*scale,
                .5f-depth*.16f,0xff000000u|byte(r)|(byte(g)<<8)|(byte(bv)<<16)};
    }
    void quad(Vertex a,Vertex b,Vertex c,Vertex d){
        triangles.insert(triangles.end(),{a,b,c,a,c,d});
    }
    struct Vec {
        float x,y,z;
        Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
        Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
        Vec operator*(float k)const{return {x*k,y*k,z*k};}
        Vec cross(Vec b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
        Vec unit()const{return *this*(1/sqrtf(x*x+y*y+z*z+1e-12f));}
    };
    void tube(Vec from,Vec to,float radius,int finish=0){
        Vec axis=(to-from).unit();
        Vec u=axis.cross(fabsf(axis.x)<.85f?Vec{1,0,0}:Vec{0,1,0}).unit(),v=axis.cross(u);
        auto side=[&](Vec center,int j){
            float a=j*.62831853f;
            Vec n=u*cosf(a)+v*sinf(a),q=center+n*radius;
            auto vert=point(q.x,q.y,q.z,0,0,0,3);
            float light=std::clamp(.46f-.36f*n.x+.43f*n.y+.45f*n.z,0.f,1.f);
            float specular=powf(std::max(0.f,1-std::abs(light-.86f)*4),3);
            float k=finish==1?16+32*light+68*specular:finish==2?174+81*light:
                    12+46*light+190*specular+158*powf(light,28);
            vert.color=0xff000000|byte(k)|(byte(k*(finish==2?.65f:1.04f))<<8)|(byte(k*(finish==2?.35f:1.09f))<<16);
            return vert;
        };
        for(int j=0;j<10;j++)quad(side(from,j),side(to,j),side(to,j+1),side(from,j+1));
    }
    static constexpr float micRail=-2.02f;
    void stand(){
        float rail=std::max(1.f,pose.count*1.01f);
        tube({-rail,1.65f,-.48f},{rail,1.65f,-.48f},.074f+.012f*pose.standType);
        for(float sign:{-1.f,1.f}){
            tube({sign*(rail-.10f),1.65f,-.48f},{sign*(rail+.03f),1.65f,-.48f},.092f,1);
        }
        tube({0,1.77f,-.48f},{0,-2.38f,-.48f},.075f);
        tube({0,-.32f,-.48f},{0,-2.43f,-.48f},.101f);
        for(float y:{1.65f,-.31f,-1.75f,-2.32f}){
            tube({0,y-.11f,-.48f},{0,y+.11f,-.48f},.14f,1);
            tube({0,y,-.48f},{.24f,y,-.48f},.041f);
            tube({.23f,y-.075f,-.48f},{.23f,y+.075f,-.48f},.04f,1);
        }
        // The lower rail carries one adjustable microphone clip per bell.
        tube({.72f-rail,micRail,-.48f},{rail-.72f,micRail,-.48f},.044f);
        tube({0,micRail-.11f,-.48f},{0,micRail+.11f,-.48f},.135f,1);
        for(Vec foot:{Vec{-1.52f,-2.68f,.22f},Vec{1.52f,-2.68f,.22f},Vec{0,-2.68f,-1.65f}}){
            Vec top{0,-1.75f,-.48f};
            tube(top,foot,.056f);tube({0,-2.32f,-.48f},top+(foot-top)*.58f,.028f);
            tube(foot+(top-foot)*.1f,foot,.082f,1);
        }
    }
    void build(Pose p){
        triangles.clear();rack=p.group!=nullptr;tilted=false;offsetX=offsetY=0;
        if(!rack){single(p);return;}
        pose=p;pose.yaw-=.78f;pose.pitch+=.375f;
        stand();
        for(int b=0;b<pose.count;b++){
            Pose q=p.group[b];q.yaw=pose.yaw;q.pitch=pose.pitch;q.zoom=p.zoom;q.count=p.count;
            pose=q;offsetX=(b-(p.count-1)*.5f)*2.02f;offsetY=1.23f-q.length+(q.layout==1?(b%2?.17f:-.24f):q.layout==2?(b==0||b==p.count-1?.14f:-.25f):0);
            if(q.mount!=1){
                float top=1.65f-offsetY;
                tube({-.14f,top,-.48f},{.14f,top,-.48f},.123f,1);
                tube({0,top,-.48f},{0,top,0},.06f);
                tube({0,top-.09f,-.48f},{0,top+.18f,-.48f},.108f,1);
                tube({-.15f,top+.16f,-.48f},{.15f,top+.16f,-.48f},.05f,1);
                tube({0,top-.12f,0},{0,top+.12f,0},.108f,1);
                tube({0,top,0},{0,top,.14f},.046f);
                tube({0,top+.06f,0},{0,q.length,0},q.mount==2?.014f:.054f);
                tube({0,q.length+.07f,0},{0,q.length+.17f,0},.122f,b==p.selected?2:1);
            }
            auto begin=triangles.size();
            tilted=true;single(q);tilted=false;
            ranges[b]={begin,lipBegin,lipEnd,markerBegin,markerEnd,micBegin,triangles.size(),q.body};
        }
    }
    void microphone(){
        micBegin=triangles.size();
        // Offset the capsule toward the player, below the opening and
        // outside the striking path. Compress long distances for display.
        Vec target{0,-pose.length,.08f*pose.depth};
        Vec radial=Vec{-.43f,-.83f,tilted?-.20f:.41f}.unit();
        Vec tangent=Vec{-.83f,.43f,0}.unit();
        float angle=pose.micAngle*.017453293f;
        Vec axis=radial*cosf(angle)+tangent*sinf(angle);
        Vec across=tangent*cosf(angle)-radial*sinf(angle);
        Vec normal=axis.cross(across);
        float distance=(pose.exploded?.72f:.29f)+.245f*logf(pose.micDistance/3.f);
        Vec capsule=target+radial*distance;
        // Transform the mic assembly into stand coordinates. The arm
        // and cable terminate on the stationary lower rail.
        if(tilted){
            auto rotate=[](Vec p){return Vec{p.x,.70710678f*(p.y+p.z),.70710678f*(p.z-p.y)};};
            Vec pivot{0,pose.length,0};
            capsule=pivot+rotate(capsule-pivot);
            axis=rotate(axis);across=rotate(across);normal=rotate(normal);
            tilted=false;
        }
        if(rack){
            Vec clip=capsule+axis*.48f;
            float mount=micRail-offsetY;
            Vec elbow{clip.x,mount,clip.z};
            tube({-.09f,mount,-.48f},{.09f,mount,-.48f},.078f,1);
            tube({0,mount,-.48f},elbow,.033f,1);
            tube(elbow,clip,.037f,1);
            tube(elbow,elbow+Vec{0,0,.13f},.06f,1);
            tube(clip-axis*.045f,clip+axis*.045f,.105f,1);
        }
        float cy=cosf(pose.yaw),sy=sinf(pose.yaw);
        float cp=cosf(pose.pitch),sp=sinf(pose.pitch);
        enum Surface { grille,chrome,paint,band,rubber };
        struct Ring {float t,r;Surface finish;};
        // Lathed capsule, polished retaining rings, tapered barrel and cable boot.
        constexpr Ring profile[]={
            {0,0,grille},{.007f,.055f,grille},{.026f,.098f,grille},
            {.052f,.124f,grille},{.085f,.137f,grille},{.111f,.14f,chrome},
            {.115f,.145f,chrome},{.135f,.145f,chrome},{.139f,.14f,grille},
            {.17f,.136f,grille},{.201f,.122f,grille},{.219f,.102f,paint},
            {.229f,.112f,paint},{.252f,.112f,band},{.267f,.112f,paint},
            {.28f,.108f,paint},{.31f,.095f,paint},{.641f,.072f,chrome},
            {.653f,.073f,paint},{.674f,.071f,paint},{.684f,.059f,rubber},
            {.69f,.044f,rubber},{.751f,.037f,rubber},{.766f,.021f,rubber},
            {.79f,.018f,rubber},{.79f,0,rubber}
        };
        int sides=rack?14:24;
        for(unsigned j=1;j<std::size(profile);j++){
            auto l=profile[j-1],r=profile[j];
            float slope=atan2f(l.r-r.r,r.t-l.t);
            float axial=sinf(slope),radial=cosf(slope);
            auto vertex=[&](Ring q,int i){
                float f=i*6.2831853f/sides;
                float u=cosf(f),v=sinf(f);
                Vec outward=across*u+normal*v;
                Vec pos=capsule+axis*q.t+outward*(q.r*(pose.mic==2?.74f:pose.mic==3?1.16f:1.f));
                Vertex result=point(pos.x,pos.y,pos.z,0,0,0,3);
                Vec n=axis*axial+outward*radial;
                float nx=n.x,ny=n.y,nz=n.z;
                float dx=nx*cy+nz*sy,dz=nz*cy-nx*sy;
                float light=std::clamp(.37f-.44f*dx+.5f*(cp*ny-sp*dz)+.4f*(sp*ny+cp*dz),0.f,1.f);
                float shine=powf(light,12);
                float value=18+48*light+26*shine;
                switch(l.finish){
                case grille:value=23+light*(((i+j)&1)?72:26)+22*shine;break;
                case chrome:value=32+92*light+110*shine;break;
                case rubber:value=12+24*light;break;
                case band:value=125+128*light;break;
                case paint:break;
                }
                bool gold=l.finish==band;
                result.color=0xff000000u|byte(value*(gold?1:.93f))|
                    (byte(value*(gold?.66f:1))<<8)|(byte(value*(gold?.32f:1.09f))<<16);
                return result;
            };
            for(int i=0;i<sides;i++)
                quad(vertex(l,i),vertex(l,i+1),vertex(r,i+1),vertex(r,i));
        }
        // Route a flexible lead away from the bell with a tangent at the boot.
        Vec boot=capsule+axis*.78f,prev=boot;
        Vec end=rack?Vec{0,micRail-offsetY,-.48f}:Vec{-3.6f,-3.2f,0};
        for(int i=1;i<=8;i++){
            float t=i/8.f;
            Vec next=boot+(end-boot)*(t*t)+axis*(1.05f*t*(1-t));
            tube(prev,next,.018f,1);prev=next;
        }
    }
    void single(Pose p){
        pose=p;
        const float faceY=pose.body ? .07f+.40f*pose.position : -.96f;
        const float y=faceY+(-1.02f-faceY)*pose.lip;
        const float aim=pose.body ? -.30f+.28f*pose.position : -.16f+.52f*pose.position;
        // Rounded rectangular cross-sections with a folded lip and hollow interior.
        struct Ring {float y,w,d; int material;};
        constexpr float corner=.20f;
        auto bell=[&](Ring q,int i){
            int k=(i%40)/10;
            float angle=(k+(i%10)/9.f)*1.57079633f;
            float x=cosf(angle),z=sinf(angle);
            float radius=std::min(corner,q.d*.9f);
            float grain=3*sinf(i*173.f+q.y*61);
            if(pose.exploded&&q.y<-.91f)q.y-=.2f;
            return point((k==0||k==3?1:-1)*(q.w-radius)+radius*x,q.y,
                (k<2?1:-1)*(q.d-radius)+radius*z,x,z,grain,q.material);
        };
        Ring rings[]={{.99,.105,.1,2},{.98,.36,.205,2},{.93,.40,.22,0},
            {.85,.415,.23,0},{.83,.423,.235,2},{.81,.423,.235,0},
            {.45,.51,.28,0},{-.2,.675,.36,0},{-.91,.85,.45,0},
            {-.94,.865,.456,2},{-.98,.865,.456,2},{-1,.85,.445,2},
            {-1,.813,.408,2},{-.945,.81,.408,1},{.89,.36,.18,1}};
        // Subdivide the front for the steel reflection and impact waves. Displace vertices
        // in shell coordinates, so the crests rotate and depth-test with the steel.
        for(int j=12;j<15;j++){
            rings[j].w+=.037f-pose.thickness/(95*pose.width);
            rings[j].d+=.037f-pose.thickness/(95*pose.depth);
        }
        bool rippling=(pose.mode==1||pose.mode==3)&&pose.vibrate && pose.wavePower>.004f;
        float travel=pose.waveAge*std::clamp(2.7f+.0011f*pose.hz*pose.pitchRatio,2.9f,4.1f);
        float wavelength=.31f-.08f*pose.hardness;
        auto front=[&](Ring top,Ring bottom){
            int columns=rippling?(rack?18:48):12;
            int rows=rippling?std::max(1,int((rack?13:34)*(top.y-bottom.y)+.5f)):1;
            std::array<Vertex,49> last,next;
            for(int j=0;j<=rows;j++){
                float t=float(j)/rows,py=top.y+t*(bottom.y-top.y);
                float width=top.w+t*(bottom.w-top.w)-corner;
                float depth=top.d+t*(bottom.d-top.d);
                for(int i=0;i<=columns;i++){
                    float px=width*(2.f*i/columns-1),dx=px-aim,dy=py-y;
                    if(!rippling){
                        next[i]=point(px,py,depth,0,1,1.5f*sinf(px*53+py*67),top.material);
                        if(j&&i)quad(last[i-1],last[i],next[i],next[i-1]);
                        continue;
                    }
                    float radius=sqrtf(dx*dx+dy*dy);
                    float behind=(travel-radius)/wavelength;
                    float phase=6.2831853f*behind;
                    float window=std::clamp(behind+.48f,0.f,1.f)
                                *std::clamp(2.75f-behind,0.f,1.f);
                    float edge=std::clamp(std::min({width-fabsf(px),.81f-py,py+1})*12.f,0.f,1.f);
                    float power=pose.wavePower*window*edge;
                    float crest=cosf(phase),slope=sinf(phase);
                    float lift=power*(.013f+.044f*crest);
                    float normal=-1.15f*power*slope*dx/std::max(.015f,radius);
                    float inv=1.f/sqrtf(1.f+normal*normal);
                    auto grain=[](int index,float height){return 3*sinf(index*173.f+height*61);};
                    float left=grain(10,top.y)*(1-t)+grain(10,bottom.y)*t;
                    float right=grain(9,top.y)*(1-t)+grain(9,bottom.y)*t;
                    auto v=point(px,py,depth+lift,normal*inv,inv,left+(right-left)*i/columns,top.material);
                    // Warm specular bands follow the crests. The troughs catch shadow.
                    float glow=power*std::max(0.f,crest);
                    float core=pose.flash*std::clamp(1.f-radius/.19f,0.f,1.f);
                    float shade=1+power*(.38f*std::min(0.f,crest)+.26f*slope);
                    float r=(v.color&255)*shade+glow*280+core*320;
                    float g=((v.color>>8)&255)*shade+glow*140+core*198;
                    float b=((v.color>>16)&255)*shade+glow*42+core*74;
                    v.color=0xff000000u|byte(r)|(byte(g)<<8)|(byte(b)<<16);
                    next[i]=v;
                    if(j&&i)quad(last[i-1],last[i],next[i],next[i-1]);
                }
                last.swap(next);
            }
        };
        for(unsigned j=1;j<std::size(rings);j++){
            if(j==9)lipBegin=triangles.size();
            if(pose.exploded&&(j==9||j==13))continue;
            for(int i=0;i<40;i++){
                if(i==9&&j>=6&&j<=11&&(rippling||(!pose.exploded&&(pose.metal==0||pose.metal==8))))front(rings[j-1],rings[j]);
                else quad(bell(rings[j-1],i),bell(rings[j-1],i+1),bell(rings[j],i+1),bell(rings[j],i));
            }
        }
        lipEnd=triangles.size();
        for(int i=0;i<40;i++){
            auto c=point(0,.99,0,0,1,0,2);
            quad(c,bell(rings[0],i),bell(rings[0],i+1),c);
            c=point(0,.89,0,0,1,0,1);
            quad(c,bell(rings[14],i),bell(rings[14],i+1),c);
        }
        // Welded loop at the closed end.
        auto loop=[&](int i,int j){
            float t=i*3.141593f/24,f=j*6.283185f/10;
            float radius=.265f+.042f*cosf(f);
            return point(radius*cosf(t),1.f+(pose.exploded?.52f:0.f)+radius*sinf(t),.042f*sinf(f),
                         cosf(t)*cosf(f),sinf(f),0,2);
        };
        for(int i=0;i<24;i++) for(int j=0;j<10;j++)
            quad(loop(i,j),loop(i,j+1),loop(i+1,j+1),loop(i+1,j));
        // Lathed hardwood striker, with the tip approaching the playing surface.
        // Move a rigid 1.94-unit stick in a wrist arc. Its rounded tip
        // touches the outer steel surface and the shaft angles away from it.
        float h=pose.hit;
        float z=pose.body ? .404f-.12f*y : .538f;
        z+=(.538f-z)*pose.lip;
        float rest=(rack?.18f:.48f)+.15f*(pose.position-.27f);
        float tx=rest+(aim-rest)*h;
        // Lead with the wrist on body strokes so the long grip clears the rim.
        if(pose.body && h>0)tx-=.32f*h*(1-h);
        float ty=-.87f+(y+.87f)*h;
        float restZ=rack?.88f:1.10f;
        float tz=restZ+(z-restZ)*h;
        float tilt=.325f+h*(pose.body?.72f:.36f), sweep=.08f+.22f*pose.angle+(.48f+(pose.body?.17f:.39f)*pose.angle)*h;
        if(rack){
            // Approach the angled rack from the player side, below the lip.
            tilt=2.50f-.21f*h;
            sweep=-.46f+.22f*pose.angle+(pose.body?.99f:.67f)*h;
        }
        sweep+=.32f*pose.slide*h;
        float a=cosf(tilt),b=sinf(tilt),c=cosf(sweep),d=sinf(sweep);
        // A raised, beveled circular marker centered on the mallet's contact.
        // Its lower arc can straddle the open lip. The waves stay on the metal.
        markerBegin=triangles.size();
        if((pose.mode==1||pose.mode==3)&&pose.flash>.035f){
            float radius=.118f+.047f*pose.flash;
            float thickness=.018f*sqrtf(pose.flash);
            auto marker=[&](int i,float offset,float height,float brightness){
                float f=i*6.2831853f/44,r=radius+offset*thickness;
                float dy=r*sinf(f);
                auto v=point(aim+r*cosf(f),y+dy,z-.064f-.12f*dy+height*thickness,
                             0,1,0,2);
                float light=brightness*pose.flash;
                v.color=0xff000000u|byte(155+195*light)|(byte(78+179*light)<<8)
                       |(byte(27+138*light)<<16);
                return v;
            };
            for(int i=0;i<44;i++){
                auto a=marker(i,-1,0,.4f),b=marker(i,0,1,1.3f),c=marker(i,1,0,.6f);
                auto d=marker(i+1,-1,0,.4f),e=marker(i+1,0,1,1.3f),f=marker(i+1,1,0,.6f);
                quad(a,b,e,d);quad(b,c,f,e);
            }
        }
        markerEnd=triangles.size();
        if(!p.striker){microphone();return;}
        // Turn the beater from a longitudinal profile. Store one ring per
        // change of slope, so adjacent faces share precisely the same seam.
        enum Finish { maple, wrap, ink, brass };
        struct Section { float length,radius,shade; Finish finish; };
        static const auto profile=[]{
            std::vector<Section> rings;
            auto add=[&](float t,float r,float tint=0,Finish finish=maple){
                rings.push_back({t,r,tint,finish});
            };
            // Rounded shoulder around a gently domed striking face.
            add(-.084f,0);add(-.080f,.051f);add(-.071f,.070f);
            add(-.057f,.081f);add(-.035f,.086f);add(.025f,.087f);
            add(.135f,.088f);add(.168f,.088f,-9);
            // Slightly raised sleeve with rolled edges and sharp color breaks.
            add(.169f,.089f,0,wrap);add(.176f,.094f,3,wrap);
            add(.188f,.095f,0,wrap);add(.405f,.095f,0,wrap);
            add(.416f,.094f,3,wrap);add(.422f,.089f,-3,wrap);
            add(.423f,.088f,-12);add(.455f,.088f);
            for(int k=1;k<=9;k++)add(.455f+.049f*k,.088f);
            add(.94f,.086f);
            // Nine cut grip rings, with shadows at the bottoms of the cuts.
            for(int k=0;k<9;k++){
                float l=.98f+k*.084f;
                float r=.084f-.0016f*k;
                add(l-.012f,r);add(l-.005f,r-.001f,-10);
                add(l,r-.006f,-66);add(l+.006f,r-.002f,-21);
                add(l+.012f,r,4);
            }
            add(1.702f,.070f);add(1.738f,.070f);add(1.762f,.075f);
            add(1.790f,.087f);add(1.815f,.096f);add(1.832f,.097f);
            add(1.844f,.092f);add(1.850f,.080f);add(1.851f,0);
            return rings;
        }();
        const float cy=cosf(pose.yaw),sy=sinf(pose.yaw);
        const float cp=cosf(pose.pitch),sp=sinf(pose.pitch);
        auto wood=[&](float length,float u,float v,float nu,float nv,float nl,
                      float grain,Finish finish){
            u*=pose.diameter;v*=pose.diameter;
            float lateral=b*length+a*u;
            Vertex vertex=point(tx*pose.width+c*lateral-d*v,ty*pose.length+a*length-b*u,
                                tz*pose.depth+.082f*(pose.diameter-pose.depth)*h+d*lateral+c*v,0,0,0,3);
            // Transform the true surface normal with the stick and camera.
            float nx=c*(b*nl+a*nu)-d*nv,ny=a*nl-b*nu,nz=d*(b*nl+a*nu)+c*nv;
            float viewX=cy*nx+sy*nz,vz=cy*nz-sy*nx;
            float viewY=cp*ny-sp*vz,viewZ=sp*ny+cp*vz;
            float diffuse=std::clamp(.48f+.52f*(-.60f*viewX+.58f*viewY+.55f*viewZ),0.f,1.f);
            float gloss=powf(std::max(0.f,-.33f*viewX+.31f*viewY+.89f*viewZ),22);
            float value=108+143*diffuse+grain;
            float r=value+16*gloss,g=value*.815f+16*gloss,bl=value*.61f+23*gloss;
            if(pose.stick==1){r*=.22f;g*=.25f;bl*=.29f;}
            if(pose.stick==2){r*=.85f;g*=1.12f;bl*=1.6f;}
            if(pose.stick==3){r*=.83f;g*=.93f;bl*=1.18f;}
            if(length<.28f){r-=pose.scuff*.65f;g-=pose.scuff*.6f;bl-=pose.scuff*.46f;}
            if(finish==wrap||finish==ink){
                r=9+23*diffuse+grain+14*gloss;g=r+1;bl=r+6;
            }else if(finish==brass){
                r=245;g=183;bl=92;
            }
            vertex.color=0xff000000u|byte(r)|(byte(g)<<8)|(byte(bl)<<16);
            return vertex;
        };
        int sides=rack?10:20;
        std::array<Vertex,20> last,next;
        for(size_t k=0;k<profile.size();k++){
            auto ring=profile[k],lo=profile[k?k-1:k],hi=profile[std::min(k+1,profile.size()-1)];
            float dl=hi.length-lo.length,dr=hi.radius-lo.radius;
            float inv=1/sqrtf(dl*dl+dr*dr);
            for(int j=0;j<sides;j++){
                float phi=j*6.2831853f/sides,co=cosf(phi),si=sinf(phi);
                float grain=ring.shade;
                if(ring.finish==maple)
                    grain+=6*sinf(8*phi+.9f*sinf(6*ring.length+phi))+3*sinf(13*phi+4*ring.length);
                next[j]=wood(ring.length,co*ring.radius,si*ring.radius,
                             co*dl*inv,si*dl*inv,-dr*inv,grain,ring.finish);
            }
            if(k)for(int j=0;j<sides;j++){
                int n=(j+1)%sides;
                quad(last[j],next[j],next[n],last[n]);
            }
            last.swap(next);
        }
        // Wrap a small black medallion and a gold Foundry F around the barrel.
        auto mark=[&](float x,float y,float radius,Finish material){
            float phi=1.80f-x/.088f,co=cosf(phi),si=sinf(phi);
            return wood(.758f+y,radius*co,radius*si,co,si,0,0,material);
        };
        for(int i=0;i<24;i++){
            float t=i*6.2831853f/24,s=(i+1)*6.2831853f/24;
            for(int k=0;k<3;k++){
                float l=k*.025f,r=l+.025f;
                quad(mark(l*cosf(t),l*sinf(t),.089f,ink),mark(r*cosf(t),r*sinf(t),.089f,ink),
                     mark(r*cosf(s),r*sinf(s),.089f,ink),mark(l*cosf(s),l*sinf(s),.089f,ink));
            }
        }
        auto stroke=[&](float x,float y,float w,float height){
            for(int i=0;i<4;i++){
                float l=x+w*i/4,r=l+w/4;
                quad(mark(l,y,.091f,brass),mark(r,y,.091f,brass),
                     mark(r,y+height,.091f,brass),mark(l,y+height,.091f,brass));
            }
        };
        stroke(-.026f,-.043f,.016f,.086f);
        stroke(-.010f,.027f,.045f,.016f);
        stroke(-.010f,-.007f,.034f,.015f);
        microphone();
    }
};

// One offscreen context per loaded plugin library. All calls run on the UI side.
class Renderer {
    std::mutex guard;
    int clients=0;
    bool initialized=false,ready=false;
public:
    // Each editor owns its targets. Differently sized windows can share
    // the renderer without reallocating textures on every frame.
    struct Surface {
        bgfx::FrameBufferHandle target=BGFX_INVALID_HANDLE;
        bgfx::TextureHandle staging=BGFX_INVALID_HANDLE;
        int w=0,h=0;
        void release(){
            if(bgfx::isValid(target))bgfx::destroy(target);
            if(bgfx::isValid(staging))bgfx::destroy(staging);
            *this=Surface{};
        }
        bool resize(int width,int height){
            if(w==width&&h==height)return true;
            release();
            auto limit=bgfx::getCaps()->limits.maxTextureSize;
            if(width<1||height<1||unsigned(width)>limit||unsigned(height)>limit)return false;
            using F=bgfx::TextureFormat;
            bgfx::TextureHandle attachments[]={
                bgfx::createTexture2D(width,height,false,1,F::BGRA8,BGFX_TEXTURE_RT),
                bgfx::createTexture2D(width,height,false,1,F::D24S8,BGFX_TEXTURE_RT)};
            if(bgfx::isValid(attachments[0])&&bgfx::isValid(attachments[1]))
                target=bgfx::createFrameBuffer(2,attachments,true);
            if(!bgfx::isValid(target)){
                for(auto handle:attachments)if(bgfx::isValid(handle))bgfx::destroy(handle);
                return false;
            }
            staging=bgfx::createTexture2D(width,height,false,1,F::BGRA8,BGFX_TEXTURE_BLIT_DST|BGFX_TEXTURE_READ_BACK);
            if(!bgfx::isValid(staging)){release();return false;}
            w=width;h=height;return true;
        }
    };
private:
    Surface fallback;
    bgfx::ProgramHandle program=BGFX_INVALID_HANDLE;
    bgfx::VertexLayout layout;
    Mesh mesh;
public:
    const char* backend="Unavailable";
    void open(){
        std::lock_guard<std::mutex> lock(guard);
        if(clients++)return;
        bgfx::Init init;
        init.type=bgfx::RendererType::Vulkan;
        init.swapChain.width=init.swapChain.height=0;
        init.limits.maxEncoders=1;
        init.limits.minTransientVbSize=4096*1024;
        init.limits.minTransientIbSize=16384;
        init.limits.numDrawCalls=64;
        if(!bgfx::init(init))return;
        initialized=true;
        auto api=bgfx::getRendererType();
        bool vk=api==bgfx::RendererType::Vulkan;
        if(!vk && api!=bgfx::RendererType::OpenGL)return;
        layout.begin().add(bgfx::Attrib::Position,3,bgfx::AttribType::Float)
            .add(bgfx::Attrib::Color0,4,bgfx::AttribType::Uint8,true).end();
        auto shader=[](const auto& bytes){return bgfx::createShader(bgfx::copy(bytes,sizeof(bytes)));};
        program=bgfx::createProgram(vk?shader(spirv_vs):shader(glsl_vs),
                                     vk?shader(spirv_fs):shader(glsl_fs),true);
        ready=bgfx::isValid(program);
        if(ready)backend=bgfx::getRendererName(api);
    }
    void close(Surface* surface=nullptr){
        std::lock_guard<std::mutex> lock(guard);
        if(surface)surface->release();
        if(--clients || !initialized)return;
        if(bgfx::isValid(program))bgfx::destroy(program);
        fallback.release();
        program=BGFX_INVALID_HANDLE;
        bgfx::shutdown();
        initialized=ready=false;backend="Unavailable";
    }
    bool draw(Pose pose,uint32_t* pixels,int width=W,int height=H,Surface* surface=nullptr){
        std::lock_guard<std::mutex> lock(guard);
        if(!ready)return false;
        Surface& frame=surface?*surface:fallback;
        if(!frame.resize(width,height))return false;
        auto target=frame.target;
        auto staging=frame.staging;
        mesh.build(pose);
        auto count=uint32_t(mesh.triangles.size());
        if(bgfx::getAvailTransientVertexBuffer(count,layout)<count)return false;
        bgfx::TransientVertexBuffer buffer;
        bgfx::allocTransientVertexBuffer(&buffer,count,layout);
        auto dst=reinterpret_cast<Vertex*>(buffer.data);
        for(auto v:mesh.triangles){
            v.x*=2.f/W; v.y*=2.f/H;
            *dst++=v;
        }
        bgfx::setViewFrameBuffer(0,target);
        bgfx::setViewRect(0,0,0,width,height);
        bgfx::setViewClear(0,BGFX_CLEAR_COLOR|BGFX_CLEAR_DEPTH,0u,1.f);
        bgfx::setVertexBuffer(0,&buffer);
        bgfx::setState(BGFX_STATE_WRITE_RGB|BGFX_STATE_WRITE_A|BGFX_STATE_WRITE_Z|BGFX_STATE_DEPTH_TEST_LESS);
        bgfx::submit(0,program);
        bgfx::blit(1,{.handle=staging},{.handle=bgfx::getTexture(target)});
        bgfx::frame();
        auto done=bgfx::read({.handle=staging},pixels);
        while(int32_t(bgfx::frame()-done)<0){}
        if(bgfx::getCaps()->originBottomLeft)
            for(int y=0;y<height/2;y++)std::swap_ranges(pixels+y*width,pixels+(y+1)*width,pixels+(height-1-y)*width);
        return true;
    }
};
}
