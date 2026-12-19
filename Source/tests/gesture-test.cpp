// SPDX-License-Identifier: MIT
#include "voice.inc"
#include "vendor/pulso/common/include/pm/midi/order.hpp"
#include <cassert>
#include <cstdio>
#include <memory>

using Sound=std::vector<float>;
constexpr int rate=48000;
static MidiEvent hit(unsigned t,int note=60){return {t,3,{144,(unsigned char)note,110}};}
static MidiEvent cc(unsigned t,int n,int value,int b=0){
    return {t,3,{(unsigned char)(176+b),(unsigned char)n,(unsigned char)value}};
}
static auto make(int mode=0){
    auto e=std::make_unique<Engine>();
    e->setParameterValue(163,0); // Isolate the tested voice unless the test requests coupling.
    for(int id:variations)e->setParameterValue(id,0);
    e->setParameterValue(gestureId(0),mode);
    e->activate();return e;
}
static Sound play(Engine& e,std::vector<MidiEvent> timeline,int frames,int block=256,int hz=rate){
    Sound l(frames),r(frames);
    int j=0;
    for(int t=0;t<frames;t+=block){
        int n=std::min(block,frames-t);
        float* out[]={l.data()+t,r.data()+t};
        int k=j;
        while(j<int(timeline.size())&&timeline[j].frame<unsigned(t+n))timeline[j++].frame-=t;
        e.run(nullptr,out,n,j==k?nullptr:timeline.data()+k,j-k,hz);
    }
    for(float sample:l)assert(std::isfinite(sample)&&std::abs(sample)<=1.);
    return l;
}
static double power(const Sound& a,int from,int to){
    double p=0;
    for(int i=from;i<to;i++)p+=a[i]*a[i];
    return p;
}
int main(){
    // VST3 can merge separate queues out of order and deliver CCs after
    // a note at the same sample. Keep repeated CCs in their original order.
    pm::midi::EventOrder<MidiEvent> order;
    MidiEvent merged[]={hit(0,63),hit(213,64),cc(0,1,114),cc(0,26,30),cc(0,26,90)};
    const auto* sorted=order.prepare(merged,5);
    assert(sorted[0].data[1]==1&&sorted[1].data[2]==30&&sorted[2].data[2]==90);
    assert(sorted[3].data[1]==63&&sorted[4].frame==213);
    assert(order.prepare(sorted,5)==sorted);
    auto host=make(),direct=make(HandBloom);
    direct->setParameterValue(8,100*114/127.f);
    assert(play(*host,{sorted,sorted+5},500)==play(*direct,{hit(0,63),hit(213,64)},500));
    // All assignments fit the pre-existing normalized 17-bit mapping range.
    for(int i=gestureStart;i<total;i++)assert(learnTarget((learnKey(i)+1)*128+26)==i);
    auto e=make();
    e->setParameterValue(slotsId,13);
    for(int b=0;b<13;b++){
        for(int v:{0,19,20,39,40,59,60,79,80,99,100,119,120,127}){
            play(*e,{cc(0,26,v,b)},1);
            assert(e->a[gestureId(b)]==v/20);
        }
        play(*e,{cc(0,22,127,b),cc(0,23,127,b),cc(0,24,127,b),cc(0,25,127,b)},1);
        assert(e->a[gestureId(b,openingMs)]==1000&&e->a[gestureId(b,openingDelay)]==500);
        assert(e->a[gestureId(b,endGrip)]==100&&e->a[gestureId(b,openingCurve)]==2);
        if(b<12)assert(e->a[gestureId(b+1)]==0);
        // No extra notes were consumed. Choke cancels both impulses, even on slot 13.
        play(*e,{cc(0,26,60,b),hit(0,60+5*b),hit(1,64+5*b)},2);
        auto& voice=e->voices[b];
        assert(voice.lastNote==60&&!voice.opening.active&&!voice.contactBand.remaining);
        for(auto& frame:voice.impacts)for(auto f:frame)assert(f==0);
    }
    e->setParameterValue(mapStart,(9+1)*128+26);
    play(*e,{cc(0,26,127)},1);
    assert(e->a[9]==55&&e->a[gestureId(0)]==int(DoubleEdge));
    e->setParameterValue(mapStart,(learnKey(gestureId(12))+1)*128+12);
    play(*e,{cc(0,12,90),cc(1,26,0,12)},2);
    assert(e->a[gestureId(12)]==int(HandBloom));
    e->setParameterValue(gestureId(0,gestureCCs),0);
    play(*e,{cc(0,26,127)},1);assert(e->a[gestureId(0)]==int(DoubleEdge));

    for(int sr:{44100,48000,96000}){
        auto a=make(HandBloom);
        a->setParameterValue(8,95);
        auto& v=a->voices[0];
        play(*a,{hit(0,63)},sr/20,113,sr);
        assert(std::abs(v.opening.grip-.50)<.001);
        double before=v.opening.grip;
        play(*a,{cc(0,1,127)},1,1,sr);
        assert(std::abs(v.opening.grip-before)<.001);
        play(*a,{},sr/8,256,sr);
        assert(std::abs(v.opening.grip-1)<.001);
        play(*a,{hit(0,63)},sr/8,256,sr);
        assert(std::abs(v.opening.grip-.05)<.001);
    }
    // Once the contact has ended, each unforced linear oscillator can only lose energy.
    auto a=make(HandBloom);
    a->setParameterValue(8,95);a->setParameterValue(37,0);
    a->setParameterValue(gestureId(0,openingDelay),15);
    play(*a,{hit(0,63)},512);
    auto& v=a->voices[0];assert(v.opening.grip>.94);
    for(int n=0;n<6000;n++){
        auto prev=v.bank[0];
        v.tick(rate,v.gain);
        auto next=v.bank[0];
        assert(next.x*next.x+next.v*next.v<=prev.x*prev.x+prev.v*prev.v+1e-15);
    }
    auto silent=make(HandBloom);
    silent->setParameterValue(8,100);
    auto noHit=play(*silent,{cc(0,1,0)},rate/4);
    assert(power(noHit,0,noHit.size())==0);
    auto dry=make(),bloom=make(HandBloom);
    auto held=play(*dry,{cc(0,1,115),hit(0,63)},12000);
    auto ringing=play(*bloom,{cc(0,1,115),hit(0,63)},12000);
    assert(power(ringing,4800,9600)>power(held,4800,9600)*10);
    assert(power(ringing,4800,9600)>1e-6);
    auto doubleTap=make(DoubleEdge);
    play(*doubleTap,{hit(0)},1);
    auto& dv=doubleTap->voices[0];
    assert(dv.repeat==1&&dv.edge.second>0);
    bool pending=false;
    for(int k=14;k<512;k++)for(double f:dv.impacts[k])pending|=f!=0;
    assert(pending);
    // Continuous proximity starts at exactly the original strike.
    auto edge=make(DirectEdge),original=make();
    edge->setParameterValue(gestureId(0,edgeDepth),0);
    assert(play(*edge,{hit(0)},6000)==play(*original,{hit(0)},6000));
    Sound previous;
    for(int mode=0;mode<=6;mode++){
        auto x=make(mode),y=make(mode);
        std::vector<MidiEvent> events={cc(0,1,115),hit(1,63),hit(4073,62),cc(4700,1,16),hit(9000,64)};
        auto audio=play(*x,events,16000,113);
        assert(audio==play(*y,events,16000,512));
        assert(audio!=previous);previous=audio;
        assert(power(audio,13000,16000)<1e-12);
        for(int profile=0;profile<bellCount;profile++){
            x->setParameterValue(6,profile);x->setParameterValue(gestureId(0,lipStiffness),200);
            x->setParameterValue(gestureId(0,lipRadius),.1f);x->activate();
            auto hard=play(*x,{hit(0),hit(500,62),hit(999,61)},2000,127,96000);
            assert(power(hard,0,2000)>0);
        }
    }
    puts("Gesture routing, energy, manual takeover, release, stability and block timing passed");
    return 0;
}
