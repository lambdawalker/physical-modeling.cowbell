// Timing inferred from the user's handheld ES-15 demonstration.
#include "Engine.hpp"
#include <cstdio>
struct Event {unsigned frame,size; unsigned char data[3];};
static Engine engine;
static float left[300000],right[300000];
int main(){
    constexpr int times[]={0,332,682,992,1162,1367,1681,1846,2056,2383,2575,2908,3094,3545,3868,4189,4367};
    constexpr int velocity[]={110,108,116,99,102,117,95,101,112,96,110,91,102,104,110,104,112};
    constexpr char strokes[]="OBOBBOBBOBBBBOOOO";
    Event hits[17];
    for(int i=0;i<17;i++)
        hits[i]={unsigned(48*(times[i]+100)),3,{144,(unsigned char)(strokes[i]=='O'?60:62),(unsigned char)velocity[i]}};
    engine.setParameterValue(6,14);
    engine.activate();
    float* stereo[]={left,right};
    engine.run(nullptr,stereo,300000,hits,17);
    fwrite(left,sizeof(float),300000,stdout);
}
