// SPDX-License-Identifier: MIT
#pragma once
#include "Surface.hpp"
#include "vendor/pulso/art/include/pulso/art/cowbells.hpp"
#include "vendor/pulso/common/include/pm/ui/triangles.hpp"

namespace foundry {
using pulso::art::W;
using pulso::art::H;
using pulso::art::Vertex;
using pulso::art::cowbells::swing;
using ShellPose=pulso::art::cowbells::Pose;
using ShellMesh=pulso::art::cowbells::Mesh;

struct Pose : ShellPose {
    // A rack holds extended poses. Pass a contiguous array of base poses to Art.
    const Pose* group=nullptr;
    Contact target,preview;
    Areas::Face hovered=Areas::classic;
};

struct Pick {
    int item=-1;
    Contact point;
};

// Texture coordinates on the pinned Art shell. Reuse the actual projected
// vertices, including the rounded folds, changing profile, and rack transforms.
// Art emits 40 quads per ring, expanding the brushed front into 12 strips.
// The first five bands are the welded crown. Only the outer wall is playable.
struct Wall {
    struct Band {
        std::size_t first;
        int count,rows;
        float top,bottom;
        bool reversed;
    };
    Band bands[6]{};
    int size=0;
    Areas::Face face;
    Wall(std::size_t start,const ShellPose& p,Areas::Face wall,bool rack=false):face(wall){
        constexpr float height[]={.81f,.45f,-.20f,-.91f,-.94f,-.98f,-1.f};
        const bool brushed=!p.exploded&&(p.metal==0||p.metal==8);
        const bool wave=(p.mode==1||p.mode==3)&&p.vibrate&&p.wavePower>.004f;
        const int front=wave?(rack?18:48):brushed?12:1;
        auto index=start+5*40*6;
        for(int row=0;row<6;row++){
            if(p.exploded&&row==3)continue; // separate lip, with a real gap
            int rows=wave?std::max(1,int((rack?13:34)*(height[row]-height[row+1])+.5f)):1;
            // Art quads 9, 10..18 and 19 share their boundary vertices.
            // The brushed and animated front grids run in reverse order.
            int first=face==Areas::front?9:9+front*rows+(face==Areas::bend?0:9);
            bands[size++]={index+6*first,face==Areas::front?front:face==Areas::bend?9:1,
                           face==Areas::front?rows:1,(height[row]+1)/1.81f,(height[row+1]+1)/1.81f,
                           face!=Areas::front||front==1};
            index+=6*(39+front*rows);
        }
    }
    void highlight(std::vector<Vertex>& mesh) const {
        for(int i=0;i<size;++i){
            const auto& b=bands[i];
            for(int j=0;j<6*b.count*b.rows;++j){
                auto& color=mesh[b.first+j].color;
                // Keep the steel highlights under a translucent teal wash.
                unsigned out=color&0xff000000u;
                for(int shift:{0,8,16}){
                    unsigned base=(color>>shift)&255,teal=(0xffc4df56u>>shift)&255;
                    out|=((3*base+teal)/4)<<shift;
                }
                color=out;
            }
        }
    }
    Contact resolve(pm::ui::Hit hit) const {
        for(int i=0;i<size;i++){
            auto b=bands[i];
            if(hit.first<b.first||hit.first>=b.first+6*b.count*b.rows)continue;
            auto offset=hit.first-b.first;
            bool lower=offset%6==3;
            float x=(float(offset/6%b.count)+hit.u+(lower?0:hit.v))/b.count;
            float v=(float(offset/6/b.count)+hit.v+(lower?hit.u:0))/b.rows;
            float y=b.top+(b.bottom-b.top)*v;
            auto cc=[](float v){return static_cast<unsigned char>(std::clamp(std::lround(v*127),0L,127L));};
            return {face,cc(b.reversed?1-x:x),cc(y)};
        }
        return {};
    }
    // Invert resolve on exactly the same diagonal as RackMesh::quad.
    Vertex at(const std::vector<Vertex>& mesh,float x,float y) const {
        x=std::clamp(x,0.f,1.f);y=std::clamp(y,0.f,1.f);
        int i=0;
        while(i+1<size&&y<bands[i].bottom)++i;
        auto b=bands[i];
        float s=(b.reversed?1-x:x)*b.count;
        int col=std::clamp(int(s),0,b.count-1);
        float t=std::clamp((b.top-y)/(b.top-b.bottom),0.f,1.f)*b.rows;
        int row=std::min(int(t),b.rows-1);
        float u=s-col,v=t-row;
        const auto* q=mesh.data()+b.first+6*(row*b.count+col);
        auto mix=[&](float Vertex::*f){
            return (1-std::max(u,v))*(q[0].*f)+std::min(u,v)*(q[2].*f)
                 + std::abs(u-v)*(q[u>=v?1:5].*f);
        };
        return {mix(&Vertex::x),mix(&Vertex::y),mix(&Vertex::z),0};
    }
};

struct Mesh : ShellMesh {
    ShellPose shells[13];
    std::size_t overlay=0;
    int overlayBell[14]{};
    std::size_t ends[14]{};
    int marks=0;
    int articulation(std::size_t i) const {
        if(i<overlay)return ShellMesh::articulation(i);
        for(int j=0;j<marks;j++)if(i<ends[j])return overlayBell[j];
        return -1;
    }
    void prepare(const Pose& camera,bool picking){
        ShellPose base=camera;
        auto copy=[&](const Pose& p){
            ShellPose q=p;
            if(picking||p.target.face){
                // XY contacts have their own marker and wave origin. A stick
                // in flight must never obstruct the player's next tap.
                q.flash=q.wavePower=0;
                if(picking)q.striker=false;
            }
            return q;
        };
        if(camera.group){
            for(int b=0;b<camera.count&&b<13;b++)shells[b]=copy(camera.group[b]);
            base.group=shells;
        }else base=copy(camera);
        // Keep local projection coordinates until the stick and hit rings
        // have been rebuilt. Picking needs its offset immediately.
        base.pan={};
        ShellMesh::build(base);
        if(picking)camera.pan.apply(triangles);
        overlay=triangles.size();marks=0;
        if(rack&&(camera.count<1||camera.count>13))return;
        // Art's inside front is a single flat quad. A deeply dented outer
        // wall can pass behind it. Cull that quad only when viewing its
        // back, preserving the inner surface seen through the open mouth.
        for(int b=0;b<(rack?camera.count:1);b++){
            const auto& q=rack?shells[b]:pose;
            if(!q.dent)continue;
            auto* v=triangles.data()+(rack?ranges[b].end:lipEnd)-(40-9)*6;
            if((v[1].x-v[0].x)*(v[2].y-v[0].y)<(v[1].y-v[0].y)*(v[2].x-v[0].x))
                std::fill_n(v+1,5,v[0]);
        }
    }
    // Pick in logical stage units, independent of the software canvas density.
    Pick pick(float x,float y) const {
        pm::ui::Hit best{0,1,0,0};
        for(std::size_t i=0;i+2<triangles.size();i+=3)
            pm::ui::hitTriangle(triangles[i],triangles[i+1],triangles[i+2],x,y,i,best);
        if(best.depth>=1)return {};
        int item=articulation(best.first);
        if(item<0||item>=100)return {item,{}};
        int b=rack?item/5:0;
        for(auto face:{Areas::front,Areas::bend,Areas::side}){
            Wall wall(rack?ranges[b].start:0,rack?shells[b]:pose,face);
            Contact point=wall.resolve(best);
            if(point.face)return {item,point};
        }
        return {};
    }

    // Change the trajectory of Art's original hardwood stick in 3D. Invert
    // the projection first so the shaft remains rigid under perspective.
    void aimStick(const Pose& p,std::size_t begin,std::size_t end,Vertex target){
        if(begin>=end)return;
        float fit=rack?std::min(1.f,4.2f/p.count):1;
        float focal=p.zoom*(rack?64*fit:94),perspective=rack?.034f*fit:.062f;
        float depthScale=rack?.072f*fit:.16f;
        auto unproject=[&](Vertex v){
            float z=(.5f-v.z)/depthScale,k=(1-perspective*z)/focal;
            if(rack)return Vec{v.x*k,v.y*k,z};
            k/=.95f*.95f+.31f*.31f;
            return Vec{(.95f*v.x-.31f*v.y)*k,(.31f*v.x+.95f*v.y)*k,z};
        };
        float yaw=p.yaw-(rack?.78f:0),pitch=p.pitch+(rack?.375f:0);
        float cy=cosf(yaw),sy=sinf(yaw),cp=cosf(pitch),sp=sinf(pitch);
        Vec right{cy,sy*sp,-sy*cp},front{sy,-cy*sp,cy*cp},up{0,cp,sp};
        if(rack)front=(front+up)*.70710678f;
        float turn=p.target.face==Areas::side?1.57079633f:
                   p.target.face==Areas::bend?(127-p.target.x)*(1.57079633f/127):0.f;
        float c=cosf(turn),s=sinf(turn);
        Vec normal=front*c-right*s;
        Vec tip=unproject(triangles[begin]);
        Vec anchor=unproject(target)+normal*((1-p.hit)*(rack?.40f:.62f));
        auto dot=[](Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;};
        for(auto i=begin;i<end;i++){
            auto& v=triangles[i];
            Vec d=unproject(v)-tip;
            if(turn){
                float dx=dot(d,right),dz=dot(d,front);
                d=d+right*((c-1)*dx-s*dz)+front*(s*dx+(c-1)*dz);
            }
            Vec a=anchor+d;
            float k=focal/(1-perspective*a.z);
            v.x=k*(rack?a.x:.95f*a.x+.31f*a.y);
            v.y=k*(rack?a.y:.95f*a.y-.31f*a.x);
            v.z=.5f-depthScale*a.z;
        }
    }
    // Project the editor's teal aim and the sounding amber hit independently.
    // Moving a knob must not move the stick or an already expanding wave.
    void mark(const Pose& p,int b,Contact point,bool preview){
        // Unroll the three patches for the aim ring and moving wave. Their
        // radii can cross either seam while the actual vertices stay on Art.
        auto first=rack?ranges[b].start:0;
        const auto& shell=rack?shells[b]:pose;
        Wall front(first,shell,Areas::front,rack),bend(first,shell,Areas::bend,rack),
             side(first,shell,Areas::side,rack);
        float x=point.x/127.f,y=point.y/127.f;
        if(!preview){
            const Wall& wall=point.face==Areas::front?front:point.face==Areas::bend?bend:side;
            aimStick(p,rack?ranges[b].stop:markerEnd,rack?ranges[b].mic:micBegin,wall.at(triangles,x,y));
        }
        float fw=(1.31f-.86f*y)*p.width,sw=(.50f-.43f*y)*p.depth;
        float bw=.31415927f*(p.width+p.depth)*.5f; // quarter turn, radius .20
        float origin=point.face==Areas::front?bw+x*fw:point.face==Areas::bend?x*bw:(x-1)*sw;
        auto ring=[&](float radius,float thickness,unsigned color){
            auto sample=[&](int i,float r){
                float t=i*6.2831853f/32;
                float u=origin+cosf(t)*r,h=y+sinf(t)*r/(1.81f*p.length);
                auto v=u<0?side.at(triangles,1+u/sw,h):u>bw?front.at(triangles,(u-bw)/fw,h)
                                                            :bend.at(triangles,u/bw,h);
                v.z-=.001f;v.color=color;
                return v;
            };
            for(int i=0;i<32;i++)quad(sample(i,radius),sample(i+1,radius),
                                      sample(i+1,radius+thickness),sample(i,radius+thickness));
        };
        if(preview)ring(.047f,.022f,0xffc4df56);
        else ring(.037f+.054f*p.flash,.020f+.014f*p.flash,0xff6cbfff);
        if(!preview&&p.vibrate&&(p.mode==1||p.mode==3)&&p.wavePower>.004f){
            float travel=p.waveAge*std::clamp(2.7f+.0011f*p.hz*p.pitchRatio,2.9f,4.1f);
            for(int i=0;i<3;i++){
                float r=travel-i*(.31f-.08f*p.hardness);
                if(r>.06f)ring(r,.025f*p.wavePower,0xff459bec);
            }
        }
        overlayBell[marks]=(rack?5*b:0)+(point.y<=6?0:2);
        ends[marks++]=triangles.size();
    }
    void build(const Pose& camera){
        prepare(camera,false);
        if(rack&&(camera.count<1||camera.count>13))return;
        for(int b=0;b<(rack?camera.count:1);b++){
            const auto& p=rack?camera.group[b]:camera;
            if(p.hovered)
                Wall(rack?ranges[b].start:0,rack?shells[b]:pose,p.hovered,rack).highlight(triangles);
            if(p.target.face)mark(p,b,p.target,false);
            if((!rack||b==camera.selected)&&p.preview.face&&p.preview!=p.target)
                mark(p,b,p.preview,true);
        }
        camera.pan.apply(triangles);
    }
};

// The output meter encodes a signed delta spanning the full 54 dB range.
inline void applyResponse(Pose& pose,unsigned code){
    pose.response(code);
    pose.level=(int(code>>16)-128)*(54.f/127);
}
} // namespace foundry
