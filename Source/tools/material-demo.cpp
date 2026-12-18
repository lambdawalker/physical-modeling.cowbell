#include "voice.inc"
#include <cstdio>
static Engine engine;
static float left[144000],right[144000];
int main(){
    for(int i=6;i<14;i++){
        engine.setParameterValue(6,i);engine.activate();
        float* stereo[]={left,right};
        MidiEvent notes[]={{0,3,{144,60,110}},{72000,3,{144,62,103}},{100800,3,{144,61,93}}};
        engine.run(nullptr,stereo,144000,notes,3);
        fwrite(left,sizeof(float),144000,stdout);
    }
}
