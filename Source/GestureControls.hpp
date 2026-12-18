// SPDX-License-Identifier: MIT
#pragma once
// Append after the last 3.3 meter. Changing a previous range or stride
// changes the meaning of automation already stored in a DAW.
enum GestureField {
    gestureMode,openingMs,openingDelay,endGrip,openingCurve,handArea,openingVar,
    edgeDepth,lipRadius,stickZone,slideSpeed,lipStiffness,lipWear,pairSensitivity,
    gestureCCs,gestureFields
};
enum Gesture {OriginalHit,DirectEdge,GlancingEdge,DoubleEdge,HandBloom,EdgeBloom,AutomaticEdge};
constexpr const char* gestureNames[]={"Original","Direct edge","Glancing edge","Double contact","Hand Bloom","Edge + Bloom","Automatic"};
constexpr const char* curveNames[]={"Linear","Exponential","S-curve"};
constexpr const char* zoneNames[]={"Tip","Shoulder","Shaft"};
constexpr Control gestureControls[]={
    {"Gesture","gesture","",0,6,0},
    {"Opening duration","opening_ms","ms",1,1000,100},
    {"Release delay","opening_delay","ms",0,500,0},
    {"Final grip","final_grip","%",0,100,5},
    {"Release curve","opening_curve","",0,2,0},
    {"Finger contact area","hand_area","%",0,100,50},
    {"Release variation","opening_var","%",0,100,0},
    {"Edge proximity","edge_depth","%",0,100,100},
    {"Edge radius","lip_radius","mm",.1f,5,1},
    {"Stick contact point","stick_zone","",0,2,0},
    {"Tangential velocity","slide_speed","%",0,100,40},
    {"Edge stiffness","lip_stiffness","%",25,200,100},
    {"Edge wear","lip_wear","%",0,100,0},
    {"Double sensitivity","pair_sensitivity","%",0,100,50},
    {"Gesture CCs 22-26, 105","gesture_ccs","",0,1,1}
};
static_assert(sizeof(gestureControls)/sizeof(*gestureControls)==gestureFields);
constexpr int total=gestureStart+maxSlots*int(gestureFields);
constexpr int gestureId(int b,int field=0){return gestureStart+b*gestureFields+field;}
constexpr int gestureField(int i){return (i-gestureStart)%gestureFields;}
constexpr bool hasBloom(int mode){return mode==HandBloom||mode==EdgeBloom;}
struct GestureCC {int cc,field;};
constexpr GestureCC gestureControllers[]={
    {22,openingMs},{23,openingDelay},{24,endGrip},{25,openingCurve},{26,gestureMode},{105,slideSpeed}
};
constexpr int gestureCCNumber(int field){
    for(auto m:gestureControllers)if(m.field==field)return m.cc;
    return -1;
}
constexpr int gestureCCField(int cc){
    for(auto m:gestureControllers)if(m.cc==cc)return m.field;
    return -1;
}
inline float gestureCCValue(int field,int value){
    if(field==gestureMode)return value/20;
    if(field==openingCurve)return value*3/128;
    auto k=gestureControls[field];
    return k.low+(k.high-k.low)*value/127.f;
}
// Learn entries have a released 17-bit range. Use previously unassignable
// slots (sequence cells, mappings and meters) for the new target IDs.
constexpr int learnGap=extra-chainStart;
constexpr int learnKey(int id){
    if(id<gestureStart)return id;
    int n=id-gestureStart;
    return n<learnGap?chainStart+n:extraGrid+n-learnGap;
}
constexpr int learnTarget(int code){
    int k=code/128-1;
    if(k<chainStart||(k>=extra&&k<extraGrid))return k;
    int n=k<extra?k-chainStart:k-extraGrid+learnGap;
    return n>=0&&gestureStart+n<total?gestureStart+n:-1;
}
static_assert((learnKey(total-1)+1)*128+127<=131071);
