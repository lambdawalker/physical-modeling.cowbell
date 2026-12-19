#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cassert>
#include "voice.inc"

constexpr int rate=48000, frames=rate*4;
static float left[frames],right[frames];
static void render(int profile,int variation,int grip,int angle,bool groove,int note=60){
    Foundry voice;
    voice.setParameterValue(163,0); // Compare the struck voice in isolation.
    voice.setParameterValue(6,profile);
    for(int id:variations)voice.setParameterValue(id,0);
    voice.setParameterValue(7,variation);
    voice.setParameterValue(8,grip);
    voice.setParameterValue(9,angle);
    voice.activate();
    MidiEvent hits[16];
    int n=0;
    for(int i=0;i<16;i++){
        if(!groove&&i!=0&&i!=12)continue;
        hits[n++]={unsigned(i*12000),3,{144,(unsigned char)(groove?(i<8?60:61):note),108}};
    }
    float* outputs[]={left,right};
    voice.run(nullptr,outputs,frames,hits,n);
    for(int j=0;j<frames;j++)assert(left[j]==right[j]&&std::isfinite(left[j])&&std::abs(left[j])<1);
}
static double energy(int from,int to){
    double sum=0;
    for(int i=from;i<to;i++)sum+=left[i]*left[i];
    return sum;
}
int main(){
    // Check each depth in isolation against a repeated unvaried note.
    for(int variable:variations){
        Foundry v;
        for(int id:variations)v.setParameterValue(id,id==variable?100:0);
        v.setParameterValue(8,45);v.setParameterValue(9,25);v.activate();
        MidiEvent hit={0,3,{144,60,110}};
        float* stereo[]={left,right};
        double low=1e6,high=0;
        for(int j=0;j<12;j++){
            v.run(nullptr,stereo,rate,&hit,1);
            double energyHit=energy(0,rate);
            low=std::min(low,energyHit);high=std::max(high,energyHit);
        }
        fprintf(stderr,"%s energy range %.5f to %.5f\n",controls[variable].name,low,high);
        assert(high-low>.0001);
    }
    for(int p=0;p<bellCount;p++){
        for(int note=60;note<64;note++){
            for(int variation:{0,35,100}){
                render(p,variation,0,0,false,note);
                double difference=0;
                for(int j=0;j<960;j++)difference+=std::abs(left[j]-left[3*rate+j]);
                assert(variation?difference>.01:difference<.01);
            }
        }
        render(p,0,0,0,false);
        auto tail=energy(4800,9600),attack=energy(0,480);
        render(p,0,80,0,false);
        assert(energy(4800,9600)<tail*.02);
        render(p,0,0,45,false);
        assert(std::abs(energy(0,480)-attack)>.01);
        render(p,100,100,55,true);
    }
    for(int variation:{0,35,85}){
        render(1,variation,0,0,true);
        fwrite(left,sizeof(float),frames,stdout);
    }
}
