// SPDX-License-Identifier: MIT
#include "Engine.hpp"
#include <cassert>
#include <memory>

struct Event { unsigned frame,size; unsigned char data[3]; };

static std::vector<float> render(int profile,int note,int rate,int block,double position=27){
    auto engine=std::make_unique<Engine>();
    engine->setParameterValue(6,profile);
    engine->setParameterValue(3,position);
    for(int i:variations)engine->setParameterValue(i,0);
    engine->activate();
    Event hit={0,3,{144,(unsigned char)note,110}};
    std::vector<float> left(rate/5),right(rate/5);
    for(int i=0;i<int(left.size());i+=block){
        float* output[]={left.data()+i,right.data()+i};
        engine->run(nullptr,output,std::min(block,int(left.size())-i),&hit,i==0,rate);
    }
    double power=0;
    for(float sample:left){assert(std::isfinite(sample));power+=sample*sample;}
    assert(power>.001);
    return left;
}

// Search the first 108 ms of the output, including the mallet and pickup.
static int peak(const std::vector<float>& x){
    double best=0;
    int hz=0;
    for(int f=280;f<4000;f+=2){
        const double c=2*std::cos(2*pi*f/48000);
        double a=0,b=0;
        for(int i=0;i<5200;i++){
            double next=x[i]*(1-std::cos(2*pi*i/5199))+c*a-b;
            b=a;a=next;
        }
        double power=a*a+b*b-c*a*b;
        if(power>best){best=power;hz=f;}
    }
    return hz;
}

int main(){
    assert(bells[14].barrio);
    // Dominant mouth tones in 3.2.0, including native material tuning.
    constexpr int pitches[]={540,485,380,318,720,641,689,386,793,335,411,812,350,870,482};
    for(int i=0;i<bellCount;i++){
        if(!bells[i].barrio){
            auto fit=i<classicCount?&classicBanks[i]:bells[i].bank;
            assert(fit&&fit->modes[0].hz==bells[i].hz);
            for(auto m:fit->modes)assert(m.hz>0&&m.loss>0&&m.early>=0);
        }
        auto mouth=render(i,60,48000,9600),body=render(i,62,48000,9600);
        assert(mouth!=body);
        assert(mouth==render(i,60,48000,113));
        assert(body!=render(i,62,48000,113,74));
        render(i,61,44100,256);
        render(i,63,96000,256);
        if(i<15){
            assert(std::abs(peak(mouth)-pitches[i])<=4);
            assert(peak(body)>1.7*pitches[i]);
            double lip=0,tap=0;
            for(int j=0;j<4800;j++){
                lip+=mouth[j]*mouth[j];
                tap+=body[j]*body[j];
            }
            // The handheld Barrio recording has particularly quiet taps.
            assert(tap<lip&&tap>lip*(bells[i].barrio?.02:.12));
        }else if(i==15||i==16){
            assert(std::abs(peak(mouth)-(i==15?1082:548))<=4);
            assert(std::abs(peak(body)-(i==15?1826:1579))<=4);
        }
    }
    auto engine=std::make_unique<Engine>();
    engine->setParameterValue(6,15);
    engine->setParameterValue(cal+1,.8);
    engine->setParameterValue(36,1);
    assert(!engine->voices[0].reference());
    engine->setParameterValue(36,0);
    assert(engine->voices[0].reference()==bells[15].bank);
}
