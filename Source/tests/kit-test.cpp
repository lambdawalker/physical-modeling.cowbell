#include "voice.inc"
#include <cassert>
#include <cstdio>
#include <vector>
#include <chrono>

static Engine synth;
static float l[512],r[512];
static float* out[]={l,r};
static MidiEvent hit{0,3,{144,60,115}};
static double block(unsigned n,MidiEvent* e=nullptr,double bpm=0,double beat=0,bool playing=true){
    synth.run(nullptr,out,n,e,e?1:0,48000,bpm,beat,playing);
    double energy=0;
    for(unsigned i=0;i<n;i++){
        assert(std::isfinite(l[i])&&std::isfinite(r[i])&&std::abs(l[i])<=1&&std::abs(r[i])<=1);
        energy+=l[i]*l[i]+r[i]*r[i];
    }
    return energy;
}
static std::vector<float> render(int size,int frames){
    synth.activate();std::vector<float> audio;
    for(int i=0;i<frames;i+=size){
        int n=std::min(size,frames-i);block(n);
        for(int j=0;j<n;j++){audio.push_back(l[j]);audio.push_back(r[j]);}
    }
    return audio;
}
int main(int argc,char** argv){
    for(int i=0;i<20;i++)assert(midiAction(synth.a,60+i)==i);
    for(int layout:{0,1,2}){
        synth.setParameterValue(legacyMap,layout);
        for(int i=0;i<26;i++){
            int note=noteForAction(synth.a,i>=20?phraseBase+i-20:i);
            assert(midiAction(synth.a,note)==(i>=20?phraseBase+i-20:i));
            if(i>=20)continue;
            synth.activate();hit.data[1]=note;
            double e=block(512,&hit);
            assert(i%5==4?e==0:e>.001);
            for(int b=0;b<4;b++)assert(bool(synth.getParameterValue(b*stride+5))==(b==i/5));
        }
    }
    // A single short note drives exactly sixteen eighths at the supplied tempo.
    for(int n=0;n<6;n++){
        synth.activate();hit.data[1]=80+n;
        MidiEvent release{0,3,{128,hit.data[1],0}};
        int count[4]={};
        for(int step=0;step<16;step++){
            unsigned before[4];
            for(int b=0;b<4;b++)before[b]=synth.getParameterValue(b*stride+5);
            for(int i=0;i<12000;i+=480)
                block(480,step?nullptr:i==0?&hit:i==480?&release:nullptr,120);
            for(int b=0;b<4;b++)count[b]+=before[b]!=synth.getParameterValue(b*stride+5);
            assert(synth.getParameterValue(phraseMeter)==n+1);
        }
        assert(count[0]==(n/2==1?0:11)&&count[3]==(n/2==0?0:12));
        assert(!count[1]&&!count[2]);
        block(1,nullptr,120);assert(!synth.getParameterValue(phraseMeter));
    }
    hit.data[1]=60;
    synth.activate();block(512,&hit);
    double open=block(512);
    for(int s:{176,208,160}){
        synth.activate();block(512,&hit);
        MidiEvent grip{0,3,{(unsigned char)s,(unsigned char)(s==208?127:s==176?64:60),127}};
        assert(block(512,&grip)<open);
    }
    synth.setParameterValue(21,80);synth.activate();block(512,&hit);
    unsigned code=synth.getParameterValue(5);
    for(int i=0;i<5;i++)block(512);
    assert(code!=synth.getParameterValue(5));
    synth.setParameterValue(21,0);
    synth.setParameterValue(162,2);synth.activate();
    assert(block(512,nullptr,120,0,false)==0);
    assert(block(512,nullptr,120,0,true)>1);
    synth.setParameterValue(160,4);synth.setParameterValue(162,1);
    synth.setParameterValue(163,24);synth.setParameterValue(171,-5);
    synth.setParameterValue(6,1);
    for(int i=164;i<=169;i++)synth.setParameterValue(i,35);
    synth.setParameterValue(170,7);
    for(int i=0;i<4;i++)synth.setParameterValue(i*stride+31,i*23-34);
    assert(render(127,96000)==render(512,96000));
    auto start=std::chrono::steady_clock::now();
    auto audio=render(256,48000*10);
    fprintf(stderr,"10 seconds ensemble %.3fs\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count());
    fwrite(audio.data(),sizeof(float),audio.size(),stdout);
    if(argc==2){
        FILE* f=fopen(argv[1],"r");assert(f);
        int id;assert(fscanf(f,"%d",&id)==1&&id==221);
        for(int i=0;i<total;i++)synth.setParameterValue(i,spec(i).start);
        for(int i=cal;i<legacyMap;i++){float x;assert(fscanf(f,"%f",&x)==1);synth.setParameterValue(i,x);}
        fclose(f);synth.setParameterValue(36,1);synth.activate();
        for(int j=0;j<200;j++){
            block(480,j?nullptr:&hit);fwrite(l,sizeof(float),480,stdout);
        }
    }
}
