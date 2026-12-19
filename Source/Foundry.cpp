#include <bit>
// SPDX-License-Identifier: MIT
#include "DistrhoPlugin.hpp"
#include "Engine.hpp"
#include "vendor/pulso/common/include/pm/midi/order.hpp"
#include <cstdio>
#include <charconv>
#include <cstring>
START_NAMESPACE_DISTRHO
class Foundry final : public Plugin {
    static constexpr unsigned fxCount=pm::dsp::studio::microphone;
    static constexpr unsigned fxStart=parameterCount;
    static constexpr unsigned modelStart=parameterCount+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::extension(maxSlots));
    Engine engine;
    pm::midi::EventOrder<MidiEvent> midi;
public:
    // Extra output meters are appended outside the kit/automation layout.
    Foundry():Plugin(modelStart+pm::model::count,0,1) {
        engine.studio.options.setup(pm::model::bell,modelStart,DISTRHO_PLUGIN_NUM_OUTPUTS>2);
    }
    void initState(uint32_t,State& state) override{
        state.key="pulsoIR";state.label="Room impulse WAV";state.hints=kStateIsFilenamePath;
    }
    // DPF's VST3 editor forwards state messages but only persists registered
    // keys. No state slots are registered for these one-shot auditions.
    void setState(const char* key,const char* value) override {
        if(!std::strcmp(key,"pulsoIR")){engine.studio.measured.load(value,getSampleRate());return;}
        if(std::strcmp(key,"surfaceStrike")!=0)return;
        unsigned word=0;
        const auto end=value+std::strlen(value);
        auto parsed=std::from_chars(value,end,word);
        if(parsed.ec!=std::errc{}||parsed.ptr!=end)return;
        auto event=foundry::SurfaceStrike::unpack(word);
        if(event.point.face&&event.action<phraseBase&&event.action%5!=4&&event.velocity)
            engine.auditions.push(event);
    }
    const char* getLabel() const override {return "Foundry";}
    const char* getMaker() const override {return "Foundry";}
    const char* getLicense() const override {return "MIT";}
    uint32_t getVersion() const override {return d_version(3,6,0);}
#ifdef FOUNDRY_MULTI
    void initPortGroup(uint32_t i,PortGroup& g) override{
        const char* names[]={"Bell_1","Bell_2","Bell_3","Bell_4","Room","Bell_5","Bell_6","Bell_7","Bell_8","Bell_9","Bell_10","Bell_11","Bell_12","Bell_13","Mic_B_1","Mic_B_2","Mic_B_3","Mic_B_4","Mic_B_5","Mic_B_6","Mic_B_7","Mic_B_8","Mic_B_9","Mic_B_10","Mic_B_11","Mic_B_12","Mic_B_13"};
        g.name=g.symbol=names[i];
    }
    void initAudioPort(bool,uint32_t i,AudioPort& p) override{
        char name[32];snprintf(name,sizeof name,"Output_%u",i+1);
        p.groupId=i/2;p.name=p.symbol=name;
    }
#endif
    void initParameter(uint32_t i,Parameter& a) override {
        if(i>=modelStart){
            auto& control=a;
#include "vendor/pulso/common/include/pm/dsp/model_parameter.inc"
        }
        if(i>=fxStart){
            auto& control=a;
            unsigned field=i-fxStart;
#include "vendor/pulso/common/include/pm/dsp/studio_parameter.inc"
            return;
        }
        char name[80],symbol[80];
        auto& executionParam=a;
#include "vendor/pulso/common/include/pm/play/parameter.inc"
        if(i>=Depths::end){
            char label[64],key[40];
            snprintf(label,sizeof label,"Slot %u point shape",i-Depths::end+1);
            snprintf(key,sizeof key,"point_shape_%u",i-Depths::end+1);
            a.name=label;a.symbol=key;
            a.hints=kParameterIsAutomatable|kParameterIsInteger;
            a.ranges.min=a.ranges.def=0;a.ranges.max=1;
            return;
        }
        if(i>=Depths::first){
            char label[96],key[64];
            bool mapping=Depths::mapping(i);
            int b=Depths::part(i),field=Depths::source(i);
            snprintf(label,sizeof label,"Slot %d %s variation%s",b+1,depthName(field),mapping?" CC":"");
            snprintf(key,sizeof key,"depth_%d_%d%s",b+1,field,mapping?"_cc":"");
            a.name=label;a.symbol=key;a.unit=mapping?"":"%";
            a.hints=kParameterIsAutomatable;
            if(mapping)a.hints|=kParameterIsInteger|kParameterIsHidden;
            a.ranges.min=a.ranges.def=0;a.ranges.max=mapping?120:100;
            return;
        }
        if(i>=total){
            snprintf(name,sizeof name,"Bell %u contact",i-total+1);
            snprintf(symbol,sizeof symbol,"contact_%u",i-total+1);
            a.name=name;a.symbol=symbol;
            a.hints=kParameterIsOutput|kParameterIsHidden;
            a.ranges.min=0;a.ranges.max=foundry::Contact::maxCode;a.ranges.def=0;
            return;
        }
        auto k=spec(i);
        if(i>=gestureStart){
            int b=(i-gestureStart)/gestureFields+1;
            snprintf(name,sizeof name,"Bell %d %s",b,k.name);
            snprintf(symbol,sizeof symbol,"gesture_%d_%s",b,k.symbol);
        }else if(i>=extra&&i<extraGrid){
            snprintf(name,sizeof name,"Bell %d %s",i<extraParts?slotOf(i)+1:5+(int(i)-extraParts)/perBell,k.name);
            snprintf(symbol,sizeof symbol,"rack_%u",i);
        }else if(i>=extension){
            snprintf(name,sizeof name,"%s %u",k.name,i<standId?1+(i-extension)/perBell:i);
            snprintf(symbol,sizeof symbol,"studio_%u",i);
        }else if(i>=cal&&i<legacyMap){
            snprintf(name,sizeof name,"Fit %u %s",(i-cal)/4+1,k.name);
            snprintf(symbol,sizeof symbol,"fit%u_%s",(i-cal)/4+1,k.symbol);
        }else if(i>=stride&&i<global){
            snprintf(name,sizeof name,"Bell %u %s",i/stride+1,k.name);
            snprintf(symbol,sizeof symbol,"bell%u_%s",i/stride+1,k.symbol);
        }else{
            snprintf(name,sizeof name,"%s",k.name);
            snprintf(symbol,sizeof symbol,"%s",k.symbol);
        }
        a.name=name;a.symbol=symbol;a.unit=k.unit;
        a.hints=meter(i)?kParameterIsOutput|kParameterIsHidden:kParameterIsAutomatable;
        if(!meter(i)&&(i<gridStart||(i>=slotsId&&i<extraGrid)||i>=gestureStart)&&discrete(i))a.hints|=kParameterIsInteger;
        if((i>=cal&&i<legacyMap)||(i>=chainStart&&i<slotsId)||(i>=extraGrid&&i<gestureStart))a.hints|=kParameterIsHidden;
        a.ranges.min=k.low;a.ranges.max=k.high;a.ranges.def=k.start;
        if(i>=gestureStart&&discrete(i)){
            constexpr const char* toggles[]={"Off","On"};
            int field=gestureField(i),count=int(k.high)+1;
            auto labels=field==gestureMode?gestureNames:field==openingCurve?curveNames:field==stickZone?zoneNames:toggles;
            a.enumValues.count=count;a.enumValues.restrictedMode=true;
            auto* items=new ParameterEnumerationValue[count];a.enumValues.values=items;
            for(int j=0;j<count;j++){items[j].value=j;items[j].label=labels[j];}
        }
        if(slotOf(i)>=0&&fieldOf(i)==6){
            a.enumValues.count=bellCount;a.enumValues.restrictedMode=true;
            auto* items=new ParameterEnumerationValue[bellCount];
            a.enumValues.values=items;
            for(int j=0;j<bellCount;j++){items[j].value=bellOrder[j];items[j].label=bells[bellOrder[j]].name;}
        }
    }
    float getParameterValue(uint32_t i) const override{
        if(i>=modelStart)return engine.studio.options.v[i-modelStart];
        if(i>=fxStart)return engine.studio.get(i-fxStart,fxCount);
        return engine.getParameterValue(i);}
    void setParameterValue(uint32_t i,float v) override{
        if(i>=modelStart){if(i<modelStart+pm::model::fields)engine.studio.options.set(i-modelStart,v);return;}
        if(i>=fxStart){engine.studio.set(i-fxStart,v,fxCount);return;}
        engine.setParameterValue(i,v);}
    void activate() override{engine.activate();}
    void run(const float** in,float** out,uint32_t n,const MidiEvent* events,uint32_t count) override{
        // Preserve the original A/room pair indices. In one-mix mode all
        // additional buses, including the newly appended B pairs, are silent.
        for(unsigned ch=2;ch<DISTRHO_PLUGIN_NUM_OUTPUTS;++ch)std::fill_n(out[ch],n,0.f);
        auto& pos=getTimePosition();auto& b=pos.bbt;
        bool valid=b.valid&&b.ticksPerBeat>0;
        engine.run(in,out,n,midi.prepare(events,count),count,getSampleRate(),valid?b.beatsPerMinute:0,
            valid?(b.bar-1)*b.beatsPerBar+b.beat-1+b.tick/b.ticksPerBeat:0,pos.playing,engine.studio.options.grouped());
        for(int b=0;b<maxSlots;b++)for(unsigned mask=engine.gestureChanges[b];mask;mask&=mask-1){
            int id=gestureId(b,std::countr_zero(mask));
            requestParameterValueChange(id,engine.a[id]);
        }
        for(uint64_t mask=engine.changedCCs;mask;mask&=mask-1){
            int bit=std::countr_zero(mask);
            int id=baseFor(bit/3)+performanceCCs[bit%3].field;
            requestParameterValueChange(id,engine.a[id]);
        }
    }
};
Plugin* createPlugin(){return new Foundry;}
END_NAMESPACE_DISTRHO
