// Render the same four-second, two-bar pattern at 120 BPM on each shell.
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <cstdio>
#include "voice.inc"
int main(){
    const int pattern[]={116,0,68,80,111,0,78,0,118,0,72,83,112,0,76,85};
    static float left[192000],right[192000];
    float* stereo[]={left,right};
    for(int i=0;i<6;i++){
        Foundry engine;
        engine.activate();
        engine.setParameterValue(6,i);
        MidiEvent events[16];
        int n=0;
        for(unsigned j=0;j<16;j++)
            if(pattern[j])events[n++]={j*12000,3,{144,(unsigned char)(j%4?61:60),(unsigned char)pattern[j]}};
        engine.run(nullptr,stereo,192000,events,n);
        double real=0,imag=0,peak=0;
        for(int j=0;j<192000;j++){
            if(!std::isfinite(left[j])||left[j]!=right[j])return 1;
            peak=std::max(peak,std::abs(double(left[j])));
            if(j<12000){
                double angle=2*pi*bells[i].hz*j/48000;
                real+=left[j]*cos(angle);imag+=left[j]*sin(angle);
            }
        }
        if(peak>=.99||peak<.1||hypot(real,imag)<100)return 2;
        fprintf(stderr,"%s %.1f Hz, peak %.3f\n",bells[i].name,bells[i].hz,peak);
        fwrite(left,sizeof(float),192000,stdout);
    }
}
