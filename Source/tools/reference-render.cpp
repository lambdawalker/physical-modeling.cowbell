// SPDX-License-Identifier: MIT
// One second per note in native float format, used by reference-check.py.
#include "Engine.hpp"
#include <cstdio>
#include <memory>

struct Event {unsigned frame,size; unsigned char data[3];};

int main(){
    float left[48000],right[48000];
    float* out[]={left,right};
    for(int i=0;i<bellCount;i++)for(int note:{60,62}){
        auto engine=std::make_unique<Engine>();
        engine->setParameterValue(6,i);
        for(int id:variations)engine->setParameterValue(id,0);
        engine->activate();
        Event on={0,3,{144,(unsigned char)note,110}};
        engine->run(nullptr,out,48000,&on,1);
        if(std::fwrite(left,sizeof(float),48000,stdout)!=48000)return 1;
    }
}
