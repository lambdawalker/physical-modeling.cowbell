#include "voice.inc"
#include <cassert>
#include <cstdio>
#include <memory>

static constexpr int rate=48000;
struct Strike {double power,position;};
static std::vector<Strike> play(int id,int depth,int count,int gap,int velocity=112,int profile=0){
    auto e=std::make_unique<Engine>();
    for(int i:variations)e->setParameterValue(i,0);
    if(id==166)e->setParameterValue(7,80);
    e->setParameterValue(6,profile);
    e->setParameterValue(id,depth);
    e->activate();
    std::vector<float> left(gap),right(gap);
    float* out[]={left.data(),right.data()};
    MidiEvent hit{0,3,{144,60,(unsigned char)velocity}};
    std::vector<Strike> strikes;
    for(int i=0;i<count;i++){
        e->run(nullptr,out,gap,&hit,1,rate);
        double power=0;
        for(int j=0;j<rate/10;j++)power+=left[j]*left[j];
        strikes.push_back({power,double((e->voices[0].hitCode>>11)&127)});
    }
    return strikes;
}
int main(){
    // Manual audition, with enough silence to reset fatigue between taps.
    for(int p=0;p<bellCount;p++){
        auto dry=play(164,0,2,rate,127,p),alt=play(164,100,4,rate,127,p);
        double db=10*std::log10(alt[0].power/alt[1].power);
        fprintf(stderr,"%s alternating attack contrast %.2f dB\n",bells[p].name,db);
        assert(std::abs(dry[0].power/dry[1].power-1)<.03);
        assert(db>3&&alt[2].power>2*alt[3].power);
    }
    auto dry=play(164,0,2,9600,127),momentum=play(167,100,2,9600,127);
    assert(momentum[0].power==dry[0].power&&momentum[1].power>1.25*dry[1].power);
    assert(play(168,100,1,9600,127)[0].power>1.35*dry[0].power);
    assert(play(168,100,1,9600,48)[0].power<.8*play(168,0,1,9600,48)[0].power);
    auto tired=play(169,100,32,7200);
    assert(tired.back().power<.55*tired.front().power);
    auto drift=play(165,100,16,9600);
    double low=127,high=0;
    for(auto h:drift){low=std::min(low,h.position);high=std::max(high,h.position);}
    assert(high-low>=12);
    auto motion=[](const auto& strikes){
        double sum=0;
        for(int i=2;i<int(strikes.size());i++)sum+=std::abs(strikes[i].position-strikes[i-2].position);
        return sum;
    };
    assert(motion(play(166,100,16,9600))<.4*motion(play(166,0,16,9600)));
}
