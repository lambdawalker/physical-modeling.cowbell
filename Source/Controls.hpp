#pragma once
#include "vendor/pulso/common/include/pm/play/execution.hpp"
#include "vendor/pulso/common/include/pm/dsp/performance.hpp"

#include <array>
struct Control { const char *name,*symbol,*unit; float low,high,start; };
constexpr Control controls[] = {
    {"Tuning","tuning","Hz",250,900,540},
    {"Decay","decay","s",0.08f,2.5f,0.65f},
    {"Stick hardness","hardness","%",0,100,72},
    {"Strike position","position","%",0,100,27},
    {"Output","output","dB",-48,6,-6},
    {},{}, // Existing meter and profile IDs
    {"Position variation","variation","%",0,100,35},
    {"Grip","grip","%",0,100,0},
    {"Mallet angle","angle","deg",0,55,0},
    {"Tuning variation","pitch_var","%",0,100,0},
    {"Decay variation","decay_var","%",0,100,0},
    {"Hardness variation","hard_var","%",0,100,35},
    {"Angle variation","angle_var","%",0,100,35},
    {"Grip variation","grip_var","%",0,100,0},
    {"Output variation","output_var","%",0,100,0},{},{},
    {"Stick material","stick_material","",0,3,0},
    {"Weight","weight","g",25,120,60},
    {"Diameter","diameter","mm",12,32,20},
    {"Rebound","rebound","%",0,100,0},
    {"Stick wear","stick_wear","%",0,100,0},
    {"Material","shell_metal","",0,8,0},
    {"Thickness scale","thickness","x",0.6f,2,1},
    {"Stiffness","stiffness","%",55,150,100},
    {"Shell wear","shell_wear","%",0,100,0},
    {"Length","length","%",75,130,100},
    {"Depth","depth","%",70,135,100},
    {"Mouth width","mouth_width","%",70,135,100},
    {"Hand position","hand_position","%",0,100,50},
    {"Pan","pan","%",-100,100,0},
    {"Mic distance","mic_distance","cm",3,150,30},
    {"Mic angle","mic_angle","deg",0,90,0},
    {"Stereo width","stereo_width","%",0,100,0},
    {"Mute","mute","",0,1,0},
    {"Measured modes","measured_modes","",0,1,0},
    {"Nonlinearity","nonlinearity","%",0,100,15},
    {"Trim","trim","dB",-48,6,0},{}
};

constexpr int rows[]={0,1,2,3,9,8,4};
constexpr int variations[]={10,11,12,7,13,14,15};
// The original automation ranges stay fixed. Shell tuning and T60 scale
// relative to the original 540 Hz, 650 ms reference at the knob defaults.
// Nominal length, clear opening and stock thickness in mm. See README sources.
// Automation stays relative, so changing the profile also works in a DAW.
struct ShellSize {
    double length,width,depth,wall;
    double stock()const{return length*(width+depth)*wall;}
};
#include "ReferenceBells.hpp"
struct BellProfile {
    const char *name,*tone;
    double hz,seconds,secondMode,spread,lowPair,highGain,highLife,bodyGain,mute,contact;
    ShellSize size;int material=0;bool handheld=false;bool barrio=false;
    const ShellBank* bank=nullptr;
};
constexpr BellProfile bells[]={
    {"Original", "Foundry campana",540,.65,1.487,1,1,1,1,1,1,1,{180,150,78,1}},
    {"LP206A Bongo", "Open mouth / crisp tap",485,.72,1.56,1.095,.94,1.08,.83,1.24,.68,.93,{203.2,145,60,1.897}},
    {"LP205 Timbale", "Deep / dry",380,.44,1.415,.965,.83,.91,.77,1.08,.91,1.12,{215.9,115,85,1.897}},
    {"LP229 Mambo", "Low / throaty",318,.56,1.36,.915,1.12,.78,.65,1.13,.89,1.19,{215.9,130,60,1.897}},
    {"LP204A Black Beauty", "Bright / tight pop",720,.39,1.61,1.053,1.06,1.31,.71,1.05,.84,.74,{127,95,55,1.897}},
    {"LP228 Black Beauty Sr", "Warm / moderately dry",720/1.1224620483,.47,1.53,1.015,.95,1.04,.78,1.09,.92,.89,{139.7,110,60,1.897}},
    {"Glacier","Glass / clear and sustained",615,.88,1.69,1.14,.68,1.13,1.21,.91,.78,.82,{152,112,64,3.2},3},
    {"Blue Hour","Glass / low and hollow",345,1.07,1.42,.94,1.05,.76,1.16,1.08,.85,.93,{210,150,91,4.1},3},
    {"Porcelain","Ceramic / rounded attack",655,.51,1.74,1.07,.73,.88,.78,1.18,.72,1.07,{132,103,58,3.6},4},
    {"Ironwood","Maple / short and woody",493,.41,1.32,.94,.79,.9,.65,1.21,.62,1.23,{188,131,72,6},5},
    {"Sunset","Bronze / rich beating",472,1.05,1.54,1.02,1.13,1.18,1.15,.9,.88,.95,{170,135,74,2.1},6},
    {"Silverline","Aluminium / airy ping",752,.62,1.72,1.11,.8,1.04,.78,1.09,.78,.84,{119,86,53,1.65},7},
    {"Cobre","Brass / mellow body",449,.75,1.4,.92,1.14,.81,.96,1.22,.94,1.14,{195,131,69,1.72},2},
    {"North Star","Stainless / cutting treble",833,.55,1.62,1.09,.83,1.29,.94,1.1,.64,.75,{112,82,47,1.4},1},
    // LP ES-15. Nominal 7.25 in. Opening, gauge, pitch and modes are estimates.
    {"LP ES-15 Salsa Barrio","Clear mouth / dry back",483.8,.60,1.52,1.065,.69,1.02,.74,1.38,.73,.69,{184.15,135,63,1.90},0,true,true},
    // Append only. Saved kits store the index of each model.
    {"LP ES-13 Claro","Handheld / bright, dry taps",494,0.211,1,1,1,1,1,1,.91,.69,{184.15,132,63,1.75},0,true,false,&referenceBanks[0]},
    {"Pearl PCB6","Close low pair / clear knock",548,0.196,1,1,1,1,1,1,.91,.69,{152.4,104,66,1.75},0,false,false,&referenceBanks[1]},
    {"LP206AVH","Octave ring / short punch",446,0.406,1,1,1,1,1,1,.91,.69,{203.2,145,64,1.75},0,false,false,&referenceBanks[2]},
    {"Stagg TC-4","Singing low / bright stick",590,1.439,1,1,1,1,1,1,.91,.69,{114.3,81,52,1.75},0,false,false,&referenceBanks[3]},
    {"CMS 5\"","Clean ping / crisp edge",548,1.439,1,1,1,1,1,1,.91,.69,{127,97,58,1.75},0,false,false,&referenceBanks[4]},
    {"CMS 6\"","Twin voices / long tail",496,1.439,1,1,1,1,1,1,.91,.69,{152.4,108,62,1.75},0,false,false,&referenceBanks[5]},
    {"CMS 7\"","Cutting high ring",443,1.439,1,1,1,1,1,1,.91,.69,{177.8,128,68,1.75},0,false,false,&referenceBanks[6]},
    {"Herch 5\"","Round mouth / bright back",503,1.439,1,1,1,1,1,1,.91,.69,{127,100,55,1.75},0,false,false,&referenceBanks[7]},
    {"Herch 7\"","Low beating / dry click",452,1.439,1,1,1,1,1,1,.91,.69,{177.8,132,63,1.75},0,false,false,&referenceBanks[8]},
    {"Herch 9\"","Deep low / cutting tap",425,1.439,1,1,1,1,1,1,.91,.69,{228.6,146,77,1.75},0,false,false,&referenceBanks[9]},
    {"La Rosa 4\"","High bell / short attack",941,1.214,1,1,1,1,1,1,.91,.69,{101.6,79,46,1.75},0,false,false,&referenceBanks[10]},
    {"La Rosa 5\"","Two pitches / sharp tap",738,0.646,1,1,1,1,1,1,.91,.69,{127,92,57,1.75},0,false,false,&referenceBanks[11]},
    {"La Rosa 7\"","Bright pair / hollow body",607,1.439,1,1,1,1,1,1,.91,.69,{177.8,126,64,1.75},0,false,false,&referenceBanks[12]},
    {"LP ES-12 Cha-Cha","High / short and tight",683,0.219,1,1,1,1,1,1,.91,.69,{127,94,55,1.75},0,false,false,&referenceBanks[13]},
    {"LP ES-3 Bongo","Handheld / round mouth",520,0.380,1,1,1,1,1,1,.91,.69,{203.2,145,64,1.75},0,true,false,&referenceBanks[14]},
    {"LP ES-8 Songo","Open / strong upper ring",502,0.629,1,1,1,1,1,1,.91,.69,{203.2,129,68,1.75},0,false,false,&referenceBanks[15]},
    {"LP ES-14 Mambo","Shallow shell / beating lows",500,0.392,1,1,1,1,1,1,.91,.69,{203.2,132,48,1.75},0,false,false,&referenceBanks[16]},
    {"LP ES-10 Bongo","Deep / bright high partial",418,1.333,1,1,1,1,1,1,.91,.69,{203.2,145,62,1.75},0,false,false,&referenceBanks[17]},
    {"LP ES-11 Claro","Low, sustained / crisp tip",404,1.439,1,1,1,1,1,1,.91,.69,{184.15,129,59,1.75},0,false,false,&referenceBanks[18]},
    {"LP ES-17 Big Band","Deep pair / focused body",317,1.155,1,1,1,1,1,1,.91,.69,{209.55,123,66,1.75},0,false,false,&referenceBanks[19]}
};
constexpr int bellCount=sizeof(bells)/sizeof(bells[0]);
// Kits and DAW parameters use the original IDs. Only presentation follows
// this order, including numeric runs such as ES-3, ES-8, ES-10.
constexpr bool bellNameLess(const char* a,const char* b){
    auto digit=[](char c){return c>='0'&&c<='9';};
    auto lower=[](char c){return c>='A'&&c<='Z'?c+32:int(c);};
    while(*a&&*b){
        if(digit(*a)&&digit(*b)){
            int x=0,y=0;
            while(digit(*a))x=10*x+(*a++-'0');
            while(digit(*b))y=10*y+(*b++-'0');
            if(x!=y)return x<y;
        }else{
            if(lower(*a)!=lower(*b))return lower(*a)<lower(*b);
            ++a;++b;
        }
    }
    return !*a&&*b;
}
constexpr auto bellOrder=[]{
    std::array<int,bellCount> order{};
    for(int i=0;i<bellCount;i++){
        int j=i;
        while(j&&bellNameLess(bells[i].name,bells[order[j-1]].name)){
            order[j]=order[j-1];
            --j;
        }
        order[j]=i;
    }
    return order;
}();
inline int stepProfile(int profile,int direction){
    for(int i=0;i<bellCount;i++)
        if(bellOrder[i]==profile)return bellOrder[(i+direction+bellCount)%bellCount];
    return bellOrder[0];
}
inline ShellSize shellSize(const float* p){
    auto ref=bells[int(p[6])].size;
    return {ref.length*p[27]/100,ref.width*p[29]/100,ref.depth*p[28]/100,ref.wall*p[24]};
}
// Factory modal frequencies already include each bell's native dimensions.
// Only relative deviations should retune them.
struct Material {const char* name;double tuning,life,highLife,brightness,contact,density,dispersion;};
constexpr Material materials[]={
    {"Steel",1,1,1,1,1,1,0},{"Stainless",1.045,1.08,1.1,1.08,.97,1,.006},
    {"Brass",.78,.8,.87,.84,1.1,1.07,-.009},{"Glass",1.12,1.72,1.22,1.27,.73,.32,.032},
    {"Ceramic",1.21,.85,.72,1.1,.9,.35,.047},{"Maple",.68,.32,.42,.47,1.85,.09,-.036},
    {"Bronze",.87,1.28,1.13,1.04,.94,1.11,.014},{"Aluminium",1.08,.78,.84,1.22,.86,.35,.019},
    {"Steel",1,1,1,1,1,1,0}
};
inline int materialOf(const float* p){return p[23]?int(p[23]):bells[int(p[6])].material;}
inline double shellPitch(const float* p,unsigned mode){
    auto mat=materials[materialOf(p)];double metal=mat.tuning*(1+mat.dispersion*int(mode%4));
    return metal*std::sqrt(p[25]*.01)*std::pow(p[24],.72)*std::pow(100/p[27],1.2)
        *std::pow(100/p[28],mode%2?.42:.16)*std::pow(100/p[29],mode%2?.2:.62);
}
inline double displayed(int i,double value,int profile){
    return i==0?value*bells[profile].hz/540.:i==1?value*bells[profile].seconds/.65:value;
}

constexpr int stride=40,global=160,cal=172,legacyMap=206,phraseMeter=207;
#include "Studio.hpp"
constexpr auto executionKind=pm::play::Foundry;
#include "vendor/pulso/common/include/pm/dsp/rack_variation.inc"
inline int mountFor(int profile,const float* ext){
    const int mode=int(ext[mountId]);
    return mode==0?int(bells[profile].handheld):mode==3?0:mode;
}
constexpr int profiles[]={0,2,5,3,6,7,8,9,10,11,12,13,4};
constexpr Control globals[]={{"Pattern","pattern","",0,13,0},
    {"Tempo","tempo","bpm",45,240,105},
    {"Clock","clock","",0,2,0},
    {"Sympathy","sympathy","%",0,100,16},
    {"Alternation","alternation","%",0,100,0},
    {"Hand drift","hand_drift","%",0,100,0},
    {"Muscle memory","muscle_memory","%",0,100,0},
    {"Momentum","momentum","%",0,100,0},
    {"Accents","accents","%",0,100,0},
    {"Fatigue","fatigue","%",0,100,0},
    {"Microtiming","microtiming","ms",0,25,0},
    {"Master","master","dB",-48,6,0}};
inline int midiBase(const float* parameters){return parameters[legacyMap]==1?56:60;}
// Logical actions 0..19 are single strokes, 20..25 are two-bar phrases.
inline int splitMapAction(int key){
    return key<5?key:key<11?key+15:key-6;
}
inline int splitMapKey(int action){
    return action<5?action:action>=20?action-15:action+6;
}
inline int noteForAction(const float* p,int action){
    if(p[legacyMap]==3)return action>=phraseBase?54+action-phraseBase:60+action;
    int old=action>=phraseBase?20+action-phraseBase:action>=20?action+6:action;
    return midiBase(p)+(p[legacyMap]||old>=26?old:splitMapKey(old));
}
inline int midiAction(const float* p,int note){
    int key=note-midiBase(p);
    if(p[legacyMap]==3)return key>=-6&&key<0?phraseBase+key+6:key>=0&&key<slots(p)*5?key:-1;
    if(key<0||key>=71)return -1;
    int old=p[legacyMap]||key>=26?key:splitMapAction(key);
    int action=old<20?old:old<26?phraseBase+old-20:old-6;
    return action>=phraseBase||action<slots(p)*5?action:-1;
}
inline bool meter(int i){if(i>=total)return i<Depths::first;if((i>=cpuMeter&&i<slotsId)||(i>=extraBands&&i<gestureStart))return true;if(i==phraseMeter)return true;int j=fieldOf(i);return slotOf(i)>=0&&(j==5||j==16||j==17||j==39);}
inline bool discrete(int i){
 if(i>=Depths::first)return i>=Depths::route;
 if(i>=gestureStart){
    int f=gestureField(i);return f==gestureMode||f==openingCurve||f==stickZone||f==gestureCCs;
 }
 if(i==slotsId||i>=extraGrid)return true;
 if(slotOf(i)>=4)i=fieldOf(i);
 if(i>=extension)return studioDiscrete(partAlias(i));
 if(i>=global)return i==160||i==162||i==legacyMap;
 int j=i%stride;return j==6||j==18||j==23||j==35||j==36;
}
inline Control spec(int i){
 if(i>=Executions::first)return {"Execution","execution","",0,float(Executions::high(i)),0};
 if(i>=Depths::end)return {"Point shape","point_shape","",0,1,0};
 if(i>=Depths::first)return {"Variation","depth","%",0,Depths::mapping(i)?120.f:100.f,0};
 if(i>=gestureStart)return gestureControls[gestureField(i)];
 if(i==slotsId)return {"Bell count","count","",1,13,4};
 if(i>=extraBands)return studioSpec(cpuMeter);
 if(i>=extraGrid)return studioSpec(gridStart);
 if(slotOf(i)>=4){if(fieldOf(i)==6)return {"Bell profile","bell_profile","",0,bellCount-1,float(profiles[slotOf(i)])};i=fieldOf(i);}
 if(i>=extension)return studioSpec(partAlias(i));
 if(i==legacyMap)return {"MIDI layout","legacy_map","",0,3,3};
 if(i==phraseMeter)return {"Phrase playing","phrase_playing","",0,6,0};
 if(i>=cal){
    constexpr Control measured[]={{"Frequency","hz","Hz",40,18000,500},{"Strength","amp","",0,1,0},{"Lifetime","t60","s",.01f,6,1},{"Soft ratio","soft","",0,4,1},{"Attack","attack","ms",.05f,6,.3f},{"Soft attack","soft_attack","ms",.05f,6,.6f}};
    return measured[i<204?(i-cal)%4:i-200];
 }
 if(i>=global)return globals[i-global];
 int j=i%stride;
 if(j==6)return {"Bell profile","bell_profile","",0,bellCount-1,float(profiles[i/stride])};
 if(meter(i))return {"Feedback",j==5?"strike_feedback":j==16?"contact_feedback":j==17?"ring_feedback":"energy","",0,16777215,0};
 return controls[j];
}
inline float clean(int i,float x){
 if(i>=Executions::first)return Executions::clean(i,x);
 auto k=spec(i);x=std::clamp(x,k.low,k.high);return discrete(i)?float(int(x+.5f)):x;
}

// Factory performance CCs. MIDI channel n controls rack position n.
struct PerformanceCC {int number,field;};
constexpr PerformanceCC performanceCCs[]={{20,3},{21,9},{1,8}};
