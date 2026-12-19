#include "voice.inc"
#include <cassert>
#include <cstdio>
#include <memory>

// Compare identical performances, including the random sequence, in the
// context where each control applies. Include both channels and the attack.
constexpr int rate=48000;
using Audio=std::vector<float>;
static Audio render(int id,float value){
    auto e=std::make_unique<Engine>();
    e->setParameterValue(163,0); // Isolate the tested voice unless the test requests coupling.
    auto set=[&](int i,float v){e->setParameterValue(i,v);};
    for(int j:variations)set(j,0);
    int frames=12000;
    std::vector<MidiEvent> notes;
    auto hit=[&](unsigned t,int note=60,int velocity=112){
        notes.push_back({t,3,{144,(unsigned char)note,(unsigned char)velocity}});
    };
    if(id>=gestureStart){
        int field=gestureField(id);
        if(field==gestureCCs)notes.push_back({0,3,{176,26,50}});
        else if(field>=openingMs&&field<=openingVar){
            set(gestureId(0),HandBloom);set(8,90);
            if(field==openingVar)set(gestureId(0,openingMs),55);
        }else{
            set(gestureId(0),field==pairSensitivity?DoubleEdge:DirectEdge);
        }
    }
    if(id==36){
        FILE* f=fopen("fit1.txt","r");assert(f);
        int version;assert(fscanf(f,"%d",&version)==1&&version==221);
        for(int i=cal;i<legacyMap;i++){
            float v;assert(fscanf(f,"%f",&v)==1);set(i,v);
        }
        fclose(f);
    }
    if(id==23)set(6,6); // profile glass vs explicit steel
    if(id==30)set(8,55);
    if(id==part(0,mountId))set(6,14); // ES-15 defaults to handheld
    if(id==part(0,releaseId))set(part(0,mountId),1);
    if(id==standId||id==layoutId)set(linkId,100);
    if(id>=roomId&&id<=roomPan)set(spaceId,3);
    if(id==166)set(7,65);
    if(id==160||id==161||id==162||id==170||(id>=claveId&&id<=sequenceMode)){
        set(162,1);set(161,240);set(slotsId,id==160?13:1);
        if(id==chainLength)set(sequenceMode,2);
        frames=12000+(id==fillId?127:id==chainLength?32:16)*6000;
    }else if(id==legacyMap)hit(0,65);
    else if(id==slotsId)hit(0,120);
    else if(id==part(0,bleedId))hit(0,65);
    else if(id==gestureId(0,openingVar)||(id>=164&&id<=169)||id==part(0,doubleId)||std::find(std::begin(variations),std::end(variations),id)!=std::end(variations)){
        frames=16*7200;
        for(int i=0;i<16;i++)hit(i*7200);
    }else hit(0);
    set(id,value);
    e->activate();
    Audio audio(2*frames);
    float* out[]={audio.data(),audio.data()+frames};
    e->run(nullptr,out,frames,notes.data(),notes.size(),rate);
    return audio;
}

static double difference(const Audio& a,const Audio& b){
    assert(a.size()==b.size());
    double power=0,delta=0;
    for(size_t i=0;i<a.size();i++){
        assert(std::isfinite(a[i])&&std::isfinite(b[i]));
        power+=a[i]*a[i]+b[i]*b[i];
        delta+=(a[i]-b[i])*(a[i]-b[i]);
    }
    assert(power>0);
    return std::sqrt(2*delta/power);
}

int main(){
    // Off must play exactly the copied two bars, without extra pickups.
    auto kit=std::make_unique<Engine>();
    for(int n=0;n<128;n++)for(int b=0;b<4;b++)
        assert(score(kit->a,n,b,4).pack()==score(kit->a,n%16,b,4,false).pack());
    int checks=0,failed=0;
    for(int i=0;i<total;i++){
        if(i>=gestureId(1))continue;
        if(i<gestureStart&&(meter(i)||slotOf(i)>0||(i>=cal&&i<legacyMap)||
           (i>=part(1)&&i<standId)||(i>=chainStart&&i!=slotsId)))continue;
        auto k=spec(i);
        auto a=render(i,k.low),b=render(i,k.high);
        if(i==35)assert(std::all_of(b.begin(),b.end(),[](float x){return x==0;}));
        if(i==31){
            assert(std::all_of(a.begin()+a.size()/2,a.end(),[](float x){return x==0;}));
            assert(std::all_of(b.begin(),b.begin()+b.size()/2,[](float x){return x==0;}));
        }
        double d=difference(a,b);
        printf("%3d %-24s %.5f\n",i,k.name,d);
        ++checks;
        if(d<.01){fprintf(stderr,"Weak or inactive control: %s (%.6f)\n",k.name,d);++failed;}
    }
    fprintf(stderr,"%d control comparisons, %d below threshold\n",checks,failed);
    return failed!=0;
}
