#include "voice.inc"
#include <array>
#include <cassert>
#include <cstring>
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
#include "Art.hpp"
// No native drag or display is needed to exercise the shared input mapping.
struct MidiDrag { void start(const char*){} };
#include "Panel.hpp"


static void checkPiano(){
    Workshop w;
    auto write=[&](int i,float v){w.a[i]=v;};
    for(int count=1;count<=maxSlots;count++)for(int height:{ui::keys.h,98,80}){
        w.a[slotsId]=count;
        w.keyHeight=height;
        w.pianoOffset=0;
        auto layout=w.keyboardLayout();
        assert(layout.keys[0].rect.w>=25&&layout.keys[1].rect.w==20);
        assert(layout.limit>0);
        assert(!w.beginPianoDrag(64,710));
        assert(w.pressPiano(ui::strikeButton.cx(),ui::strikeButton.cy(),write)==-1);
        for(int j=0;j<layout.count;j++){
            auto k=layout.keys[j];
            int y=k.rect.y+k.rect.h-9;
            w.pianoOffset=std::clamp(k.rect.cx()-ui::keys.cx(),0,layout.limit);
            int x=k.rect.cx()-w.pianoOffset,n=layout.action(j);
            assert(w.pianoAt(x,y)==n);
            if(n>=0&&(n<count*5||n>=phraseBase)){
                assert(midiAction(w.a,noteForAction(w.a,n))==n);
                if(w.beginPianoDrag(x,y))assert(w.endPianoDrag(x+1,y,write)==n);
            }
        }
        assert(w.pianoAt(ui::keys.x-1,ui::keys.y)==-1);
        assert(w.pianoAt(ui::keys.x,ui::keys.y+height)==-1);
        assert(w.pianoAt(60,710)==-1);
        if(layout.limit){
            // Begin on the far right (including unassigned keys), then
            // return from a phrase key without sounding either endpoint.
            assert(w.beginPianoDrag(1088,666));
            assert(w.movePiano(2800)&&w.pianoOffset==0);
            assert(w.endPianoDrag(2800,666,write)==-1);
            assert(w.beginPianoDrag(305,666));
            assert(w.endPianoDrag(-1800,666,write)==-1);
            assert(w.pianoOffset==layout.limit&&slots(w.a)==count);
            auto thumb=w.keyboardLayout().thumb();
            assert(w.beginPianoDrag(thumb.cx(),thumb.cy()));
            assert(w.endPianoDrag(0,thumb.cy(),write)==-1&&w.pianoOffset==0);
            assert(w.scrollPiano(600,700,-30)&&w.pianoOffset==layout.limit);
        }else{
            assert(!w.beginPianoDrag(600,700)&&!w.scrollPiano(600,700,1));
        }
        if(count<maxSlots){
            w.pianoOffset=w.keyboardLayout().reveal(60+count*5,60+count*5);
            auto r=w.keyboardLayout().keys[60+count*5].rect;
            assert(w.pressPiano(r.cx(),r.y+r.h-8,write)==count*5);
            assert(slots(w.a)==count+1);
        }
    }
    w.a[slotsId]=maxSlots;
    for(int b=maxSlots-1;b>=0;b--){
        w.bell=b;w.clampSelection();
        auto layout=w.keyboardLayout();
        for(int j=60+5*b;j<65+5*b;j++){
            auto r=layout.keys[j].rect;
            assert(r.x>=ui::keys.x&&r.x+r.w<=ui::keys.x+ui::keys.w);
        }
    }
    w.page=16;
    int x=ui::gestureSelect.cx(),y=ui::gestureSelect.cy();
    assert(w.controller(gestureId(0))==26&&w.controller(gestureId(0,slideSpeed))==105);
    assert(w.click(x,y,true,write,true)&&w.a[gestureId(0)]==int(AutomaticEdge));
    assert(w.click(x,y,true,write)&&w.a[gestureId(0)]==int(OriginalHit));
    assert(w.click(x-55,y,true,write)&&w.a[gestureId(0)]==int(AutomaticEdge));
    assert(w.click(x+55,y,true,write)&&w.a[gestureId(0)]==int(OriginalHit));
    w.learn=-2;
    assert(w.click(x,y,true,write)&&w.learn==gestureId(0));
    w.receive(42*128+90,write);
    assert(w.controller(gestureId(0))==42);
    assert(w.a[gestureId(0)]==int(HandBloom)&&w.a[gestureId(1)]==int(OriginalHit));
}

static void checkStrikePanel(){
    using foundry::Contact;
    using foundry::Areas;
    Workshop w;
    foundry::Pose camera;
    auto click=[&](ui::Rect r){return w.stageControl(camera,r.cx(),r.cy());};
    // Editor-only fields must never be passed to the host parameter callback.
    auto type=[&](unsigned key){w.type(key,[](int,float){assert(false);});};
    auto& panel=w.strikes;
    auto& target=panel.targets[0];
    assert(click(ui::bendView)&&target.point.face==Areas::bend);
    assert(std::abs(camera.yaw-.78539816f)<1e-5&&!w.rack);
    assert(panel.hit(0,false).point.face==Areas::bend);
    assert(click(ui::sideView)&&target.point.face==Areas::side);
    auto write=[&](int i,float value){w.a[i]=value;};
    for(int field=0;field<2;++field){
        auto r=pm::ui::PointPad::number(field);
        assert(w.click(r.cx(),r.cy(),true,write));
        type('2'+field);type('0');type(13);
        assert(target.value(field)==20+field*10);
    }
    {
        constexpr int field=2;
        auto dial=pm::ui::auditionDial();
        assert(click(dial.knob)&&panel.drag==field);
        assert(panel.move(dial.knob.cy()+170)&&target.value(field)==1);
        assert(panel.move(dial.knob.cy()-170)&&target.value(field)==127);
        panel.drag=-1;
        assert(click(dial.value));type('6');type(27);
        assert(!w.input.active()&&target.value(field)==127);
        assert(click(dial.value));type('2'+field);type('0');type(13);
        assert(!w.input.active()&&target.value(field)==20+field*10);
    }
    assert(target.preview&&!w.contacts[0].face&&w.a[gestureId(0)]==0);
    assert(!click(ui::strikeButton)&&w.pianoAt(ui::strikeButton.cx(),ui::strikeButton.cy())==-1);
    auto hit=panel.hit(0,false);
    assert((hit.point==Contact{Areas::side,20,30}));
    assert(hit.action==2&&hit.velocity==40&&!target.preview);
    assert(panel.hit(0,true).action==1);
    w.rack=true;
    auto lip=w.tap({5,{Areas::front,109,2}},true);
    assert(w.bell==1&&lip.action==8&&lip.velocity==112);
    assert(panel.hit(1,false).action==5&&panel.targets[1].point==lip.point);
    assert(panel.hit(0,false).pack()==hit.pack());
    w.page=16;
    auto badge=ui::gestureBadge;
    assert(w.click(badge.cx(),badge.cy(),true,write));
    for(int key:{'4','5','\r'})w.type(key,write);
    assert(w.controller(gestureId(1))==45);
    assert(w.click(badge.cx(),badge.cy(),true,write));w.type(127,write);
    assert(w.controller(gestureId(1))==26);
}

static void checkMidiTake(){
    using foundry::Areas;
    Workshop w;
    w.take={{0,0,110,{Areas::front,12,34}}, {0,5,111,{Areas::bend,29,41}},
            {0,10,112,{Areas::side,101,93}}, {0,15,113,{}}};
    auto bytes=w.midiFile(true);
    const unsigned char start[]={
        0,177,104,0,   0,177,102,12,  0,177,103,34, 0,145,60,110,
        0,178,104,64,  0,178,102,29,  0,178,103,41, 0,146,65,111,
        0,179,104,127, 0,179,102,101, 0,179,103,93, 0,147,70,112,
        0,144,75,113
    };
    assert(bytes.size()>29+sizeof start);
    assert(std::equal(std::begin(start),std::end(start),bytes.begin()+29));
    assert(!w.midiFile(false).empty());
}

static void checkContact(){
    Workshop w;
    foundry::Pose p;
    w.contacts[0]={foundry::Areas::front,64,3};
    w.contacts[1]={foundry::Areas::side,64,100};
    w.a[gestureId(1)]=GlancingEdge;
    w.scene(p);
    assert(p.lip==1&&p.slide>0);
    assert(w.group[1].lip==0&&w.group[1].slide==0);
    w.a[gestureId(0)]=HandBloom;
    w.scene(p);
    assert(p.bloom&&p.lip==1);
    w.contacts[0]={};
    w.contacts[1]={};
    w.scene(p);
    assert(p.bloom&&p.lip==0);
    assert(w.group[1].lip==1&&w.group[1].slide==1);
}

static void checkButtons(){
    Workshop w;
    auto click=[&](ui::Rect r){
        return w.click(r.cx(),r.cy(),true,[&](int i,float v){w.a[i]=v;});
    };
    auto& strip=w.rackSlots;
    assert(click(strip.arrow(1)) && strip.first==1 && w.bell==0);
    auto choose=[&](int index){
        for(int i=0;i<maxSlots;++i){
            if(index>=strip.first && index<strip.first+strip.visible)return click(strip.cell(index));
            assert(w.scrollPiano(strip.bounds.cx(),strip.bounds.cy(),index<strip.first?1:-1));
        }
        return false;
    };
    auto write=[&](int i,float v){w.a[i]=v;};
    auto enter=[&](ui::Rect r,const char* value){
        assert(click(r)&&w.input.active());
        while(*value)w.type(*value++,write);
        w.type(13,write);assert(!w.input.active());
    };
    enter(ui::playDial(6).value,"-7.5");assert(w.a[4]==-7.5f);
    enter(ui::playDial(0,true).value,"25");assert(w.a[10]==25);
    enter(ui::playDial(2).cc,"43");assert(w.controller(2)==43);
    assert(click(ui::playDial(2).cc));w.type(127,write);assert(w.controller(2)<0);
    assert(choose(12)&&w.bell==12&&slots(w.a)==13);
    assert(click(ui::minusBell)&&w.bell==11&&slots(w.a)==12);
    assert(click(ui::plusBell)&&w.bell==12&&slots(w.a)==13);
    assert(click(ui::focus)&&!w.rack);
    assert(click(ui::mode)&&w.view==2);
    assert(w.flatPad(ui::flatPad(0).cx(),ui::stage.cy(),true)==3);
    assert(w.flatPad(ui::flatPad(1).cx(),ui::stage.cy(),false)==2);
    for(int j=0;j<7;j++){
        int field=variations[j];
        enter(ui::playDial(j,true).value,"0");assert(w.values()[field]==0);
        enter(ui::playDial(j,true).value,"25");assert(w.values()[field]==25);
    }
    assert(w.at(810,125)==-1&&w.at(810,239)==-1);
    for(int j=0;j<7;j++)assert(click(ui::tab(j))&&w.page==j);
    assert(click(ui::tab(7))&&w.page==7);
    for(int j=0;j<7;j++)assert(click(ui::tab(j))&&w.page==j+7);
    assert(click(ui::systemRow(3))&&w.keyHeight==98);
    assert(click(ui::systemRow(6))&&w.compact);
    assert(click(ui::restore)&&!w.compact);
    assert(click(ui::tab(5))&&w.page==12);
    assert(click(ui::gridCell(15,0))&&w.cell==12*16+15&&w.a[grid(w.cell)]);
    assert(click(ui::gridCell(15,0))&&!w.a[grid(w.cell)]);
    enter(ui::stepDial(ui::velocity).value,"97");
    enter(ui::stepDial(ui::timing).value,"-9");
    auto stroke=Stroke::decode(int(w.a[grid(w.cell)]));
    assert(stroke.velocity==97 && stroke.ms==-9);
    assert(click(ui::tab(7))&&w.page==0);
    w.learn=-2;
    assert(click(ui::playDial(2,true).value)&&w.learn==w.base()+variations[2]);
}

int main(){
    checkPiano();
    checkContact();
    checkStrikePanel();
    checkMidiTake();
    checkButtons();
    Workshop w;
    w.a[slotsId]=maxSlots;
    w.bell=2;
    auto click=[&](int x,int y){return w.click(x,y,true,[&](int i,float v){
        assert(i==baseFor(2)+6);w.a[i]=v;
    });};
    assert(!std::strcmp(bells[bellOrder.front()].name,"Blue Hour"));
    assert(!std::strcmp(bells[bellOrder.back()].name,"Sunset"));
    assert(bellNameLess("LP ES-8","LP ES-10"));
    assert(stepProfile(0,1)==16); // Original -> Pearl PCB6
    for(int i=0;i<bellCount;i++){
        int id=bellOrder[i];
        if(i)assert(bellNameLess(bells[bellOrder[i-1]].name,bells[id].name));
        assert(stepProfile(id,1)==bellOrder[(i+1)%bellCount]);
        assert(stepProfile(id,-1)==bellOrder[(i+bellCount-1)%bellCount]);
        assert(click(235,27)&&w.picking);
        auto tile=w.choice(i);
        assert(click(tile.cx(),tile.cy()));
        assert(!w.picking&&w.values()[6]==id);
    }
    assert(click(235,27)&&click(5,100)&&!w.picking&&w.values()[6]==bellOrder.back());
    assert(click(ui::profile.x+6,27)&&w.values()[6]==bellOrder[bellCount-2]);
    assert(click(ui::profile.x+ui::profile.w-6,27)&&w.values()[6]==bellOrder.back());
    assert(click(ui::profile.x+ui::profile.w-6,27)&&w.values()[6]==bellOrder.front());
    auto write=[&](int id,float value){w.a[id]=value;};
    for(int j=0;j<3;j++){
        auto tab=ui::gestureTab(j);
        assert(w.click(tab.cx(),tab.cy(),true,write)&&w.page==14+j);
        int x=ui::gestureSelect.cx(),y=ui::gestureSelect.cy(),id=gestureId(2);
        if(j==0){
            assert(w.click(x,y,true,write)&&w.a[id]==int(HandBloom));
            assert(w.click(x,y,true,write)&&w.a[id]==int(OriginalHit));
        }else if(j==1){
            assert(!w.click(x,y,true,write)&&w.a[id]==int(OriginalHit));
        }else for(int mode=1;mode<=7;mode++){
            assert(w.click(x,y,true,write)&&w.a[id]==mode%7);
            if(!hasBloom(mode%7)){
                w.page=14;
                assert(w.click(x,y,true,write)&&hasBloom(int(w.a[id])));
                assert(w.click(x,y,true,write)&&w.a[id]==mode%7);
                w.page=16;
            }
        }
        assert(w.a[gestureId(0)]==int(OriginalHit));
    }
    w.learn=-2;
    assert(w.click(794,ui::row(4).cy(),true,write));
    w.receive(72*128+127,write);
    assert(w.a[gestureId(2,pairSensitivity)]==100);
    assert(learnTarget(int(w.a[mapStart]))==gestureId(2,pairSensitivity));
    auto endpoints=[&](int id,pm::ui::Dial dial){
        int x=dial.knob.cx()+(dial.ring==2?dial.knob.w/2-4:0),y=dial.knob.cy();
        assert(w.at(x,y)==id && w.beginTurn(id,y)==id);
        auto c=spec(id);
        assert(std::abs(w.turned(id,y+200)-c.low)<.0001);
        assert(std::abs(w.turned(id,y-200)-c.high)<.0001);
        auto u=w.units(id);
        assert(std::abs(u.stored(u.display(c.start))-c.start)<.0001);
    };
    for(w.bell=0;w.bell<maxSlots;w.bell++){
        for(w.page=0;w.page<17;w.page++){
            if(w.page==6||w.page==12||w.page==13)continue;
            for(int j=0;j<7;j++){
                if(!w.page){
                    endpoints(w.base()+rows[j],ui::playDial(j));
                    endpoints(w.base()+variations[j],ui::playDial(j,true));
                    continue;
                }
                int i=w.id(j);
                assert(!meter(i));
                if(discrete(i))continue;
                for(int p=0;p<(w.page==1?bellCount:1);p++){
                    w.values()[6]=p;
                    int var=variationFor(w.bell,i);
                    endpoints(i,var<0?ui::rowDial(ui::row(j)):pm::ui::pairedRow(ui::row(j),false));
                    if(var>=0)endpoints(var,pm::ui::pairedRow(ui::row(j),true));
                }
            }
        }
    }
}
