// SPDX-License-Identifier: MIT
#include "voice.inc"
#include "Art.hpp"
#include "vendor/pulso/common/include/pm/midi/order.hpp"
#include <cassert>
#include <cstdio>
#include <memory>

using namespace foundry;
using Audio=std::vector<float>;
static constexpr Contact face{Contact::front,26,71},side{Contact::side,111,34};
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
    auto dx=distance(center,strike({Contact::front,105,71}));
    auto dy=distance(center,strike({Contact::front,26,5}));
    auto wall=distance(center,strike({Contact::side,26,71}));
    auto step=distance(center,strike({Contact::front,27,71}));
    printf("Level-matched waveform distances X %.4f Y %.4f face %.4f adjacent %.4f\n",dx,dy,wall,step);
    assert(dx>.05&&dy>.05&&wall>.05&&step>0&&step<dx);
    assert(energy(strike(face,42))<energy(center));
    // A controller following a strike cannot move its ringing tail.
    e->activate();
    auto midi=render(*e,{note(),cc(104,0),cc(103,71),cc(102,26),cc(102,38,0,10)});
    assert(midi==center&&e->voices[0].point==face);
    // Include every profile family and the extremes of the working area.
    for(int profile=0;profile<bellCount;profile++){
        e->setParameterValue(6,profile);
        for(auto f:{Contact::front,Contact::side}){
            strike({f,0,0},127,44100);strike({f,127,127},100,96000);
        }
    }
}
static void routing(){
    auto e=std::make_unique<Engine>();
    for(unsigned code=0;code<=32768;code++)assert(Contact::unpack(code).pack()==code);
    render(*e,{cc(102,26,9),cc(103,71,9),cc(104,63,9),cc(102,111,15),
               cc(103,34,15),cc(104,64,15)},64);
    auto first=render(*e,{note(60,9,23),note(65,15,23)},64);
    assert(std::all_of(first.begin(),first.begin()+23,[](float x){return x==0;}));
    assert(e->voices[0].point==face&&e->voices[1].point==side);
    render(*e,{note(62,15),cc(104,0,15,3)},256);
    assert(e->voices[0].point==side&&e->voices[1].point==side);
    render(*e,{cc(121,0,9),note(60,9),note(65,0)},128);
    assert(!e->voices[0].point.face&&!e->voices[1].point.face);
    render(*e,{cc(103,0),cc(102,0),note()},128);
    assert((e->voices[0].point==Contact{Contact::front,0,0}));
    render(*e,{note(),cc(20,45)},128);assert(!e->voices[0].point.face);
    e->activate();
    e->setParameterValue(mapStart,(1+9)*128+102);
    render(*e,{cc(102,127),note()});
    assert(e->a[9]==55&&!e->voices[0].point.face);
    e->setParameterValue(mapStart,0);
    e->setParameterValue(21,100);
    render(*e,{cc(103,71),cc(102,26),note(),cc(104,127,0,10)});
    assert(e->voices[0].point==face&&e->aim[0].face==Contact::side);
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
    for(auto f:{Contact::front,Contact::side})for(int metal:{0,2,8})for(float zoom:{.67f,1.42f}){
        p.yaw=f==Contact::side?1.42f:.23f;p.pitch=-.25f;
        p.zoom=zoom;p.metal=metal;p.width=1.19f;p.depth=.95f;p.dent=.7f;
        p.asym=.72f;p.vibration=.014f;
        mesh.prepare(p,true);
        Wall wall(0,p,f);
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
    Pose kit,group[maxSlots];
    kit.group=group;kit.count=maxSlots;
    for(auto& q:group){q.target=face;q.flash=q.wavePower=1;q.waveAge=.19f;q.count=maxSlots;}
    mesh.prepare(kit,true);
    for(int b=0;b<maxSlots;b++){
        Wall wall(mesh.ranges[b].start,group[b],Contact::front);
        auto v=wall.at(mesh.triangles,55/127.f,75/127.f);
        auto hit=mesh.pick(v.x,v.y);
        assert(hit.item==b*5+2&&hit.point.x==55&&hit.point.y==75);
    }
    assert(mesh.pick(-999,999).item==-1);
    mesh.build(kit);
    assert(mesh.triangles.size()*sizeof(Vertex)<=4096*1024);
}
int main(){
    sound();routing();geometry();
    puts("Two faces, 35 profiles, per-channel aim, stick alignment and 13-bell picking passed.");
}
