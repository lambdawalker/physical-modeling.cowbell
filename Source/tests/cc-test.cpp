#include "voice.inc"
#include <cassert>
#include <cstdio>
static Engine e;
static float l[512],r[512],*out[]={l,r};
int main(){
    e.setParameterValue(slotsId,13);
    for(int b=0;b<13;b++){
        unsigned char status=176+b;
        MidiEvent cc[]={{0,3,{status,20,127}},{0,3,{status,21,64}},{1,3,{status,1,127}}};
        e.run(nullptr,out,512,cc,3);
        assert(e.changedCCs==(uint64_t(7)<<(3*b)));
        for(int i=0;i<13;i++){
            int k=baseFor(i);
            assert(e.a[k+3]==(i==b?100:27));
            assert(e.a[k+9]==(i==b?55*64/127.f:0));
            assert(e.a[k+8]==(i==b?100:0));
        }
        for(auto c:performanceCCs)e.setParameterValue(baseFor(b)+c.field,controls[c.field].start);
    }
    e.setParameterValue(slotsId,1);
    MidiEvent ignore[]={{0,3,{177,1,127}},{0,3,{191,21,127}}};
    e.run(nullptr,out,512,ignore,2);
    assert(!e.changedCCs);
    auto tail=[](int grip){
        e.setParameterValue(8,0);e.activate();
        MidiEvent notes[]={{0,3,{144,60,100}},{256,3,{176,1,(unsigned char)grip}}};
        e.run(nullptr,out,512,notes,2);
        double sum=0;
        for(int j=0;j<6;j++){
            e.run(nullptr,out,512,notes,0);
            for(float x:l)sum+=x*x;
        }
        return sum;
    };
    double open=tail(0);
    assert(tail(127)<open*.6);
    e.setParameterValue(mapStart,(1+9)*128+20);
    MidiEvent learned{0,3,{176,20,127}};
    e.run(nullptr,out,512,&learned,1);
    assert(e.a[9]==55&&e.a[3]==27);
    // Reassigning angle must also silence the original CC for that target.
    MidiEvent former{0,3,{176,21,0}};
    e.run(nullptr,out,512,&former,1);
    assert(e.a[9]==55);
    // An assigned pan CC at sample 100 must affect the very next hit.
    e.activate();
    e.setParameterValue(mapStart,(1+31)*128+12);
    MidiEvent panAndHit[]={{100,3,{176,12,127}},{101,3,{144,60,112}}};
    e.run(nullptr,out,512,panAndHit,2);
    assert(std::all_of(l,l+512,[](float x){return x==0;}));
    assert(std::any_of(r+101,r+512,[](float x){return x!=0;}));
    puts("Channel routing, live damping and learned override passed.");
}
