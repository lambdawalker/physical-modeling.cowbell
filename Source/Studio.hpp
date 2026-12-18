#pragma once
// Append-only host parameter layout. Each editor cell contains an articulation,
// velocity, and signed millisecond displacement, encoded as an exact integer.
enum StudioId {
    extension=208, perBell=14, standId=extension+4*perBell,
    layoutId,linkId,tempId,spaceId,roomId,roomDistance,roomWidth,roomPan,
    claveId,fillId,styleId,chainLength,sequenceMode,
    chainStart,gridStart=chainStart+8,mapStart=gridStart+64,
    cpuMeter=mapStart+16,peakMeter,modeMeter,stepMeter,ccMeter,bandsStart,slotsId=bandsStart+16,
    maxSlots=13,phraseBase=65,extra=slotsId+1,extraParts=extra+9*40,
    extraGrid=extraParts+9*14,extraBands=extraGrid+9*16,total=extraBands+36
};
enum PartId { mountId,tensionId,padId,releaseId,frictionId,flexId,doubleId,
              dentId,asymId,micId,bleedId,invertId,delayId,glanceId };
constexpr int part(int b,int field=0){return (b<4?extension+b*perBell:extraParts+(b-4)*perBell)+field;}
constexpr int baseFor(int b){return b<4?b*stride:extra+(b-4)*stride;}
constexpr int slotOf(int i){return i<global?i/stride:i>=extra&&i<extraParts?4+(i-extra)/stride:-1;}
constexpr int fieldOf(int i){return slotOf(i)<0?i:i-baseFor(slotOf(i));}
constexpr int grid(int cell){return cell<64?gridStart+cell:extraGrid+cell-64;}
constexpr int band(int b){return b<4?bandsStart+4*b:extraBands+(b-4)*4;}
inline int slots(const float* a){return int(a[slotsId]);}
constexpr int partAlias(int i){return i>=extraParts&&i<extraGrid?extension+(i-extraParts)%perBell:i;}
constexpr Control parts[]={
    {"Mount","mount","",0,3,0},{"Clamp tension","tension","%",0,100,45},
    {"Rubber isolation","isolation","%",0,100,35},{"Finger release","release","ms",10,550,95},
    {"Friction","friction","%",0,100,12},{"Stick flex","flex","%",0,100,12},
    {"Double hit chance","double_hit","%",0,35,0},{"Dent","dent","%",0,100,0},
    {"Asymmetry","asymmetry","%",0,100,5},{"Mic model","mic","",0,3,0},
    {"Bleed","bleed","%",0,100,0},{"Polarity","invert","",0,1,0},
    {"Phase delay","delay","ms",0,5,0},{"Glancing contact","glance","%",0,100,10}
};
constexpr Control studio[]={
    {"Stand","stand","",0,2,0},{"Layout","layout","",0,2,0},
    {"Stand transfer","transfer","%",0,100,0},{"Temperature","temperature","C",-10,50,20},
    {"Environment","environment","",0,4,0},{"Room level","room_level","%",0,100,24},
    {"Room distance","room_distance","m",1,12,3},{"Room spacing","room_width","cm",10,300,80},
    {"Room pan","room_pan","%",-100,100,0},{"Son clave","clave","",0,2,0},
    {"Auto fill","fill","",0,3,0},{"Personality","style","",0,4,0},
    {"Chain length","chain_length","",1,8,4},{"Playback","playback","",0,2,0}
};
static_assert(sizeof(parts)/sizeof(*parts)==perBell&&sizeof(studio)/sizeof(*studio)==chainStart-standId);
inline Control studioSpec(int i){
    if(i<standId)return parts[(i-extension)%perBell];
    if(i<chainStart)return studio[i-standId];
    if(i<gridStart){
        constexpr int arrangement[]={1,1,0,5,3,5,4,5};
        return {"Section","section","",0,16,float(arrangement[i-chainStart])};
    }
    if(i<mapStart)return {"Stroke","stroke","",0,62207,0};
    if(i<cpuMeter)return {"Learn assignment","learn","",0,131071,0};
    return {"Meter","meter","",0,16777215,0};
}
inline bool studioDiscrete(int i){
    if(i<standId){int n=(i-extension)%perBell;return n==mountId||n==micId||n==invertId;}
    return i==standId||i==layoutId||i==spaceId||(i>=claveId&&i<cpuMeter);
}
struct Stroke {
    int art=0,velocity=0,ms=0;
    int pack()const{return velocity?velocity+128*(art+6*(ms+40)):0;}
    static Stroke decode(int q){
        return {std::min(4,(q/128)%6),q%128,q?std::clamp(q/768-40,-40,40):0};
    }
};
constexpr const char* sectionNames[]={"Bell 1","Bell 2","Bell 3","Bell 4","Ensemble","Duo","Edited","Rest","Bell 5","Bell 6","Bell 7","Bell 8","Bell 9","Bell 10","Bell 11","Bell 12","Bell 13"};
inline int sectionFor(const float* a,int n){
    if(a[sequenceMode]==1)return 6;
    if(a[sequenceMode]==2)return int(a[chainStart+(n/16)%int(a[chainLength])]);
    return int(a[160])+(a[160]>4?3:0);
}
inline Stroke score(const float* a,int n,int bell,int section,bool fills=true){
    if(bell>=slots(a))return {};
    int i=n%16;
    int lane=bell%4;
    int target=section>=8?section-4:section;
    int partner=std::min(3,slots(a)-1);
    if(int(a[claveId])==2)i=(i+8)%16;
    Stroke s;
    if(section==6)s=Stroke::decode(int(a[grid(16*bell+i)]));
    else if(section!=7&&(section==4||((section<4||section>=8)&&target==bell)||(section==5&&(bell==0||bell==partner)))){
        constexpr const char* lines[]={"O.ttO.t.O.ttO.tt","T.tT.tT.t.TtT.tT","OTOTOTOTOTOTOTOT","O.tOT.t.O.tTO.tt"};
        constexpr const char* son[]={"O.t.O.ttO.ttO.tt","T.T.tt.TT.tT.t.T","OTOTOTOTOTOTOTOT","O.T.OttT.tTOO.tT"};
        char c=(a[claveId]||section==5?son:lines)[lane][i];
        if(!a[claveId]&&fills&&!a[fillId]&&a[sequenceMode]==0){
            if(n%64==31&&bell==0)c='T';
            if(n%64==61&&bell==3)c='t';
            if(n%64==63&&bell==1)c='O';
        }
        if(c!='.')s={c=='O'?0:c=='T'?2:1,(c=='O'?114:c=='T'?89:67)+(i%4==0?6:0),0};
    }
    int period=int(a[fillId]);
    if(fills&&period&&section!=7){
        int interval=16*(1<<period),left=interval-1-n%interval;
        int lead=section<4||section>=8?target:section==6?std::min(1,partner):partner;
        if(left<3&&bell==lead){
            bool alternate=(n/interval)&1;
            s={left==0?0:left==1?(alternate?1:2):(alternate?2:3),left==0?122:left==1?90:78,0};
        }
    }
    if(s.velocity&&fills){
        switch(int(a[styleId])){
        case 1:s.ms=0;break;
        case 2:s.ms+=(n&1)?13:5;s.velocity-=8;break;
        case 3:s.ms-=3;s.velocity+=s.art==0?13:5;break;
        case 4:s.ms+=(n&1)?6:0;s.velocity+=n%4==0?10:-4;break;
        }
        s.velocity=std::clamp(s.velocity,1,127);
    }
    return s;
}
inline const char* studioOption(int i,int v){
    constexpr const char* opts[][8]={
        {"Profile","Handheld","Suspended","Clamped"},{"Neutral","Dynamic","Condenser","Ribbon"},{"Normal","Inverted"},
        {"Light","Heavy","Isolated"},{"Straight","Staggered","Arc"},{"Off","Studio","Rehearsal","Hall","Outdoor"},
        {"Original","2-3","3-2"},{"Off","4 bars","8 bars","16 bars"},{"Default","Precise","Relaxed","Driving","Dancer"},
        {"Preset","Edited","Chain"},{"1","2","3","4","5","6","7","8"}};
    int j=i<standId?((i-extension)%perBell==mountId?0:(i-extension)%perBell==micId?1:2):
        i==standId?3:i==layoutId?4:i==spaceId?5:i==claveId?6:i==fillId?7:i==styleId?8:i==sequenceMode?9:10;
    return opts[j][v-(i==chainLength)];
}
