#include "voice.inc"
#include <cassert>
#include <cstdio>
static Engine e;
static float data[28][256],*out[28];
static double energy[28];
void render(int count,int note=-1){
    MidiEvent on{0,3,{144,(unsigned char)note,112}};
    for(int i=0;i<28;i++){out[i]=data[i];energy[i]=0;}
    for(int i=0;i<count;i++){
        e.run(nullptr,out,256,&on,i==0&&note>=0?1:0,48000,0,0,true,true);
        for(int c=0;c<28;c++)for(float x:data[c]){
            assert(std::isfinite(x)&&std::abs(x)<=1);energy[c]+=x*x;
        }
    }
}
int main(){
    // Listen for the neighbors before isolating channels for the wiring tests.
    e.studio.options.setup(pm::model::bell,0,true);
    assert(e.a[163]>0&&e.studio.options.enabled(pm::model::sympathy));
    e.activate();render(50,60);
    assert(energy[0]>0&&energy[2]>0&&energy[3]>0);
    e.studio.options.set(pm::model::sympathy,0);
    e.activate();render(50,60);
    assert(energy[0]>0&&energy[2]==0&&energy[3]==0);
    e.studio.options={};
    e.setParameterValue(163,0);
    e.setParameterValue(slotsId,13);
    for(int i=0;i<71;i++)assert(midiAction(e.a,noteForAction(e.a,i))==i);
    for(int b=0;b<13;b++){
        e.activate();render(16,60+5*b);
        for(int i=0;i<28;i++)assert((energy[i]>0)==(i/2==b+(b>=4)));
    }
    e.setParameterValue(spaceId,3);e.setParameterValue(part(1,bleedId),70);
    e.activate();render(50,60);assert(energy[8]>0&&energy[9]>0&&energy[2]>0&&energy[4]==0);
    e.setParameterValue(part(0,invertId),1);
    e.activate();render(1,60);
    for(int i=0;i<256;i++)assert(data[0][i]*data[2][i]<=0);
    e.setParameterValue(part(0,delayId),5);e.activate();render(1,60);
    for(int i=0;i<240;i++)assert(data[0][i]==0);
    e.setParameterValue(mapStart,(1+tempId)*128+12);
    MidiEvent cc{0,3,{176,12,127}};e.run(nullptr,out,256,&cc,1);assert(e.a[tempId]==50);
    e.setParameterValue(sequenceMode,1);e.setParameterValue(162,1);
    e.setParameterValue(gridStart+32,Stroke{2,105,40}.pack());
    e.activate();render(7);assert(!energy[4]);render(2);assert(energy[4]>0);
    e.setParameterValue(sequenceMode,2);e.setParameterValue(chainLength,3);
    e.setParameterValue(chainStart+2,7);
    assert(sectionFor(e.a,32)==7&&sectionFor(e.a,48)==sectionFor(e.a,0));
    for(int i=0;i<total;i++)if(!meter(i))e.setParameterValue(i,spec(i).high);
    e.setParameterValue(162,1);e.setParameterValue(sequenceMode,1);e.activate();
    render(4096);puts("Studio tests passed");
}
