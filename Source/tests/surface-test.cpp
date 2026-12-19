// SPDX-License-Identifier: MIT
#include "voice.inc"
#include "Art.hpp"
#include "vendor/pulso/common/include/pm/midi/order.hpp"
#include <cassert>
#include <cstdio>
#include <memory>

using namespace foundry;
using Audio=std::vector<float>;
static constexpr Contact face{Areas::front,26,71},side{Areas::side,111,34};
static MidiEvent cc(int id,int value,int channel=0,unsigned frame=0){
    return {frame,3,{static_cast<unsigned char>(176+channel),static_cast<unsigned char>(id),
                    static_cast<unsigned char>(value)}};
}
static MidiEvent note(int key=60,int channel=0,unsigned frame=0){
    return {frame,3,{static_cast<unsigned char>(144+channel),static_cast<unsigned char>(key),105}};
}
static Audio render(Engine& e,std::vector<MidiEvent> input,int frames=4096,int rate=48000){
    pm::midi::EventOrder<MidiEvent> order;
    Audio l(frames),r(frames);float* out[]={l.data(),r.data()};
    e.run(nullptr,out,frames,order.prepare(input.data(),input.size()),input.size(),rate);
    for(float x:l)assert(std::isfinite(x)&&std::abs(x)<=1.f);
    return l;
}
static double energy(const Audio& a){
    double sum=0;
    for(double v:a)sum+=v*v;
    return sum;
}
static double distance(const Audio& a,const Audio& b){
    double x=std::sqrt(energy(a)),y=std::sqrt(energy(b)),sum=0;
    for(unsigned i=0;i<a.size();i++)sum+=std::pow(a[i]/x-b[i]/y,2);
    return std::sqrt(sum);
}
static void sound(){
    auto e=std::make_unique<Engine>();
    auto strike=[&](Contact p,int velocity=105,int rate=48000){
        e->activate();
        SurfaceStrike hit{0,velocity,p};
        auto event=SurfaceStrike::unpack(hit.pack());
        assert(event.action==0&&event.point==p&&event.velocity==velocity);
        assert(e->auditions.push(event));
        auto a=render(*e,{},4096,rate);
        assert(e->getParameterValue(total)==p.pack()&&energy(a)>1e-6);
        return a;
    };
    auto center=strike(face);
    auto dx=distance(center,strike({Areas::front,105,71}));
    auto dy=distance(center,strike({Areas::front,26,5}));
    auto wall=distance(center,strike({Areas::side,26,71}));
    auto step=distance(center,strike({Areas::front,27,71}));
    printf("Level-matched waveform distances X %.4f Y %.4f face %.4f adjacent %.4f\n",dx,dy,wall,step);
    assert(dx>.05&&dy>.05&&wall>.05&&step>0&&step<dx);
    assert(energy(strike(face,42))<energy(center));
    auto middle=strike({Areas::bend,64,71});
    assert(distance(middle,strike({Areas::front,0,71}))>.05);
    assert(distance(middle,strike({Areas::side,127,71}))>.05);
    assert(distance(middle,strike({Areas::bend,65,71}))<.05);
    for(int h=0;h<=127;++h){
        auto y=static_cast<unsigned char>(h);
        assert(strike({Areas::front,0,y})==strike({Areas::bend,127,y}));
        assert(strike({Areas::bend,0,y})==strike({Areas::side,127,y}));
    }
    // A controller following a strike cannot move its ringing tail.
    e->activate();
    auto midi=render(*e,{note(),cc(104,0),cc(103,71),cc(102,26),cc(102,38,0,10)});
    assert(midi==center&&e->voices[0].point==face);
    // Include every profile family and the extremes of the working area.
    for(int profile=0;profile<bellCount;profile++){
        e->setParameterValue(6,profile);
        strike({Areas::bend,64,64},127,48000);
        for(auto f:{Areas::front,Areas::bend,Areas::side}){
            strike({f,0,0},127,44100);strike({f,127,127},100,96000);
        }
    }
}
static void automaticContact(){
    auto e=std::make_unique<Engine>();
    for(int id:variations)e->setParameterValue(id,0);
    auto& v=e->voices[0];
    // All three areas share the rolled edge. The transition depends on the
    // projected stick diameter and the shell length, not a mode threshold.
    for(auto wall:{Areas::front,Areas::bend,Areas::side}){
        double prev=1;
        for(int y=0;y<128;y++){
            Contact p{wall,64,static_cast<unsigned char>(y)};
            double depth=lipOverlap(p,190,20,1,0);
            assert(depth<=prev&&depth>=0.&&prev-depth<.25);
            if(y<=6)assert(depth==1.);
            if(y>=16)assert(depth==0.);
            prev=depth;
        }
        Contact p{wall,64,10};
        assert(lipOverlap(p,190,20,1,0)<lipOverlap(p,190,20,1,.72));
        assert(lipOverlap(p,190,12,1,0)<lipOverlap(p,190,32,1,0));
        assert(lipOverlap(p,240,20,1,0)<lipOverlap(p,140,20,1,0));
        for(int mode=0;mode<=6;mode++){
            e->activate();
            render(*e,{cc(26,20*mode),cc(104,areaCC(wall)),cc(103,5),note()},32);
            assert(v.point.face==wall&&v.edge.depth==1.);
            assert(v.opening.active==hasBloom(mode));
            render(*e,{cc(103,10),note()},32);
            assert(v.edge.depth>0&&v.edge.depth<1);
            for(int y:{64,121}){
                render(*e,{cc(103,y),note()},32);
                assert(v.edge.depth==0.&&v.edge.second==0.&&v.edge.slide==0.);
            }
            assert(e->a[gestureId(0)]==mode&&e->a[gestureId(0,edgeDepth)]==100);
            render(*e,{cc(20,0),note()},32);
            assert(!v.point.face&&bool(v.edge.depth)==(mode!=OriginalHit&&mode!=HandBloom));
        }
    }
    e->setParameterValue(gestureId(0),OriginalHit);
    e->setParameterValue(gestureId(0,stickZone),2);
    e->setParameterValue(part(0,flexId),100);
    e->setParameterValue(gestureId(0,pairSensitivity),100);
    auto swipe=[&](int speed){
        e->activate();
        return render(*e,{note(),cc(103,0),cc(105,speed),cc(21,115)});
    };
    auto slow=swipe(0);
    double slide=v.edge.slide;
    auto fast=swipe(127);
    assert(v.edge.slide>slide&&distance(slow,fast)>.0001&&v.edge.second>0.);
    assert(e->a[gestureId(0,slideSpeed)]==100&&e->a[gestureId(1,slideSpeed)]==40);
    assert(e->gestureChanges[0]&(1u<<slideSpeed));
    render(*e,{cc(103,120),note()},64);
    assert(!v.edge.depth&&!v.edge.second);
    e->setParameterValue(gestureId(0,gestureCCs),0);
    render(*e,{cc(105,0)},32);
    assert(e->a[gestureId(0,slideSpeed)]==100);
    e->setParameterValue(gestureId(0,gestureCCs),1);
    e->setParameterValue(mapStart,(9+1)*128+105);
    render(*e,{cc(105,0)},32);
    assert(e->a[9]==0&&e->a[gestureId(0,slideSpeed)]==100);
}

static void routing(){
    auto e=std::make_unique<Engine>();
    for(unsigned code=0;code<=Contact::maxCode;code++)assert(Contact::unpack(code).pack()==code);
    static_assert(Contact{Areas::side,127,127}.pack()==32768);
    static_assert(Contact{Areas::bend,127,127}.pack()==49152);
    assert(!Contact::unpack(Contact::maxCode+1).face);
    for(int value=0;value<128;++value){
        auto area=value<=42?Areas::front:value<=84?Areas::bend:Areas::side;
        render(*e,{note(60,9),cc(104,value,9),cc(102,7,9),cc(103,57,9)},16);
        assert((e->voices[0].point==Contact{area,7,57}));
        assert(!e->aim[0].face);
    }
    e->activate();
    render(*e,{cc(102,26,9),cc(103,71,9),cc(104,42,9),cc(102,111,15),
               cc(103,34,15),cc(104,85,15)},64);
    auto first=render(*e,{note(60,9,23),note(65,15,23)},64);
    assert(std::all_of(first.begin(),first.begin()+23,[](float x){return x==0;}));
    assert(e->voices[0].point==face&&e->voices[1].point==side);
    render(*e,{note(62,15),cc(104,0,15,3)},256);
    assert(e->voices[0].point==side&&e->voices[1].point==side);
    render(*e,{cc(121,0,9),note(60,9),note(65,0)},128);
    assert(!e->voices[0].point.face&&!e->voices[1].point.face);
    render(*e,{cc(103,0),cc(102,0),note()},128);
    assert((e->voices[0].point==Contact{Areas::front,0,0}));
    render(*e,{note(),cc(20,45)},128);assert(!e->voices[0].point.face);
    e->activate();
    e->setParameterValue(mapStart,(1+9)*128+102);
    render(*e,{cc(102,127),note()});
    assert(e->a[9]==55&&!e->voices[0].point.face);
    e->setParameterValue(mapStart,0);
    e->setParameterValue(21,100);
    render(*e,{cc(103,71),cc(102,26),note(),cc(104,127,0,10)});
    assert(e->voices[0].point==face&&e->aim[0].face==Areas::side);
    render(*e,{note(64)});assert(!e->voices[0].point.face);
    e->activate();
    for(auto p:e->aim)assert(!p.face);
    for(int i=0;i<32;i++)assert(e->auditions.push({i%2?5:0,100,i%2?side:face}));
    assert(!e->auditions.push({0,90,face}));
    render(*e,{},32);
    assert(e->voices[0].point==face&&e->voices[1].point==side&&!e->aim[0].face);
}

static void geometry(){
    Pose p;Mesh mesh;
    for(auto f:{Areas::front,Areas::bend,Areas::side})for(int metal:{0,2,8})for(float zoom:{.67f,1.42f}){
        p.yaw=f==Areas::side?1.42f:f==Areas::bend?.78539816f:.23f;p.pitch=-.25f;
        p.zoom=zoom;p.metal=metal;p.width=1.19f;p.depth=.95f;p.dent=.7f;
        p.asym=.72f;p.vibration=.014f;
        mesh.prepare(p,true);
        Wall wall(0,mesh.pose,f);
        for(int x:{13,40,64,94,114})for(int y:{1,5,33,64,94,120}){
            auto v=wall.at(mesh.triangles,x/127.f,y/127.f);
            auto hit=mesh.pick(v.x,v.y);
            assert(hit.point.face==f&&hit.point.x==x&&hit.point.y==y);
            assert(hit.item==(y<=6?0:2));
        }
        p.target={f,57,66};p.hit=1;p.flash=p.wavePower=1;p.waveAge=.19f;
        mesh.build(p);
        auto v=wall.at(mesh.triangles,57/127.f,66/127.f);
        auto tip=mesh.triangles[mesh.markerEnd];
        assert(std::hypot(tip.x-v.x,tip.y-v.y)<.001f&&std::abs(tip.z-v.z)<.0001f);
        assert(mesh.triangles.size()>mesh.overlay&&mesh.articulation(mesh.overlay)==2);
        assert(mesh.triangles.size()*sizeof(Vertex)<=640*1024);
    }
    // Track every strip, including the six formerly unreachable ones.
    // A highlight must tint only that area, without changing the picker.
    for(int metal:{0,2,8})for(bool exploded:{false,true}){
        p=Pose{};p.yaw=.78539816f;p.pitch=-.12f;p.zoom=1.22f;
        p.metal=metal;p.exploded=exploded;
        mesh.prepare(p,true);
        Wall front(0,p,Areas::front),bend(0,p,Areas::bend),side(0,p,Areas::side);
        for(int row=0;row<bend.size;++row){
            auto b=bend.bands[row];
            assert(b.count==9);
            for(int i=0;i<9;++i){
                auto* q=mesh.triangles.data()+b.first+6*i;
                auto h=mesh.pick((q[0].x+q[1].x+q[2].x)/3,(q[0].y+q[1].y+q[2].y)/3);
                assert(h.point.face==Areas::bend);
            }
        }
        for(int y=0;y<=127;++y){
            auto join=[&](const Wall& a,const Wall& b){
                auto v=a.at(mesh.triangles,0,y/127.f),w=b.at(mesh.triangles,1,y/127.f);
                assert(std::hypot(v.x-w.x,v.y-w.y)<.001&&std::abs(v.z-w.z)<.0001);
            };
            join(front,bend);join(bend,side);
        }
        p.striker=false;
        auto before=mesh.triangles;
        p.hovered=Areas::bend;
        mesh.build(p);
        for(auto area:{front,bend,side}){
            for(int row=0;row<area.size;++row){
                auto b=area.bands[row];
                for(int i=0;i<b.count*6;++i)
                    assert((before[b.first+i].color!=mesh.triangles[b.first+i].color)==(area.face==Areas::bend));
            }
        }
        // Classic front ripple temporarily changes the layout of each ring.
        p.wavePower=1;p.waveAge=.2f;p.preview={Areas::bend,64,50};
        mesh.build(p);
        assert(mesh.marks==1);
    }
    Pose kit,group[maxSlots];
    kit.group=group;kit.count=maxSlots;
    for(auto& q:group){q.target=face;q.flash=q.wavePower=1;q.waveAge=.19f;q.count=maxSlots;}
    mesh.prepare(kit,true);
    for(int b=0;b<maxSlots;b++){
        Wall wall(mesh.ranges[b].start,mesh.shells[b],Areas::front,true);
        auto v=wall.at(mesh.triangles,55/127.f,75/127.f);
        auto hit=mesh.pick(v.x,v.y);
        assert(hit.item==b*5+2&&hit.point.x==55&&hit.point.y==75);
    }
    assert(mesh.pick(-999,999).item==-1);
    mesh.build(kit);
    assert(mesh.triangles.size()*sizeof(Vertex)<=4096*1024);
    group[kit.selected].preview=side;
    mesh.build(kit);
    assert(mesh.marks==maxSlots+1&&mesh.triangles.size()*sizeof(Vertex)<=4096*1024);
}
int main(){
    {
        Engine e;
        auto r=pm::play::Route{1,0};
        e.setParameterValue(Executions::first+pm::play::Book::keys+126,r.code());
        MidiEvent hit{0,3,{144,126,103}};
        float l[512]{},rr[512]{};float* out[]={l,rr};
        e.run(nullptr,out,512,&hit,1,48000);
        assert(e.getParameterValue(total+1)>0&&e.getParameterValue(total)==0);
    }
    sound();automaticContact();routing();geometry();
    puts("Three work areas, 35 profiles, per-channel aim, stick alignment and 13-bell picking passed.");
}
