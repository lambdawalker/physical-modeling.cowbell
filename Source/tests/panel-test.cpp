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
        assert(layout.keys[6].rect.w==33&&layout.keys[7].rect.w==16);
        assert((layout.limit>0)==(count>=10));
        assert(!w.beginPianoDrag(12,710));
        for(int j=0;j<layout.count;j++){
            auto k=layout.keys[j];
            int y=k.rect.y+k.rect.h-9;
            w.pianoOffset=std::clamp(k.rect.cx()-ui::keys.cx(),0,layout.limit);
            int x=k.rect.cx()-w.pianoOffset,n=layout.action(j);
            assert(w.pianoAt(x,y)==n);
            if(n<count*5||n>=phraseBase){
                assert(midiAction(w.a,noteForAction(w.a,n))==n);
                if(w.beginPianoDrag(x,y))assert(w.endPianoDrag(x+1,y,write)==n);
            }
        }
        assert(w.pianoAt(ui::keys.x-1,ui::keys.y)==-1);
        assert(w.pianoAt(ui::keys.x,ui::keys.y+height)==-1);
        assert(w.pianoAt(60,710)>=0);
        if(layout.limit){
            // Begin on the far right (including unassigned keys), then
            // return from a phrase key without sounding either endpoint.
            assert(w.beginPianoDrag(1088,666));
            assert(w.movePiano(1700)&&w.pianoOffset==0);
            assert(w.endPianoDrag(1700,666,write)==-1);
            assert(w.beginPianoDrag(305,666));
            assert(w.endPianoDrag(-200,666,write)==-1);
            assert(w.pianoOffset==layout.limit&&slots(w.a)==count);
            auto thumb=w.keyboardLayout().thumb();
            assert(w.beginPianoDrag(thumb.cx(),thumb.cy()));
            assert(w.endPianoDrag(0,thumb.cy(),write)==-1&&w.pianoOffset==0);
            assert(w.scrollPiano(600,700,-10)&&w.pianoOffset==layout.limit);
        }else{
            assert(!w.beginPianoDrag(600,700)&&!w.scrollPiano(600,700,1));
        }
        if(count<maxSlots){
            auto r=w.keyboardLayout().keys[6+count*5].rect;
            assert(w.pressPiano(r.cx(),r.y+r.h-8,write)==count*5);
            assert(slots(w.a)==count+1);
        }
    }
    w.a[slotsId]=maxSlots;
    for(int b=maxSlots-1;b>=0;b--){
        w.bell=b;w.clampSelection();
        auto layout=w.keyboardLayout();
        for(int j=6+5*b;j<11+5*b;j++){
            auto r=layout.keys[j].rect;
            assert(r.x>=ui::keys.x&&r.x+r.w<=ui::keys.x+ui::keys.w);
        }
        for(int page=0;page<=16;page++){
            w.page=page;
            // The old step buttons and slider are now ordinary keys.
            for(int x:{43,100,245})for(int y:{690,720}){
                assert(!w.click(x,y,true,write)&&w.at(x,y)==-1);
                assert(w.pianoAt(x,y)>=0);
            }
        }
    }
    int x=ui::gestureSelect.cx(),y=ui::gestureSelect.cy();
    assert(w.gestureController(gestureMode)==26&&w.gestureController(slideSpeed)==105);
    assert(w.click(x,y,true,write,true)&&w.a[gestureId(0)]==int(AutomaticEdge));
    assert(w.click(x,y,true,write)&&w.a[gestureId(0)]==int(OriginalHit));
    assert(w.click(x-55,y,true,write)&&w.a[gestureId(0)]==int(AutomaticEdge));
    assert(w.click(x+55,y,true,write)&&w.a[gestureId(0)]==int(OriginalHit));
    w.learn=-2;
    assert(w.click(x,y,true,write)&&w.learn==gestureId(0));
    w.receive(42*128+90,write);
    assert(w.gestureController(gestureMode)==42);
    assert(w.a[gestureId(0)]==int(HandBloom)&&w.a[gestureId(1)]==int(OriginalHit));
}

static void checkContact(){
    Workshop w;
    foundry::Pose p;
    w.contacts[0]={foundry::Contact::front,64,3};
    w.contacts[1]={foundry::Contact::side,64,100};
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
    assert(click(ui::slot(12))&&w.bell==12&&slots(w.a)==13);
    assert(click(ui::minusBell)&&w.bell==11&&slots(w.a)==12);
    assert(click(ui::plusBell)&&w.bell==12&&slots(w.a)==13);
    assert(click(ui::focus)&&!w.rack);
    assert(click(ui::mode)&&w.view==2);
    assert(w.flatPad(ui::flatPad(0).cx(),ui::stage.cy(),true)==3);
    assert(w.flatPad(ui::flatPad(1).cx(),ui::stage.cy(),false)==2);
    for(int j=0;j<7;j++){
        int field=variations[j];
        w.values()[field]=12.5f+j;
        assert(click(ui::variationSwitch(j))&&w.values()[field]==0);
        assert(click(ui::slot(0)));
        w.values()[field]=0;
        assert(click(ui::variationSwitch(j))&&w.values()[field]==35);
        assert(click(ui::slot(12)));
        assert(click(ui::variationSwitch(j))&&w.values()[field]==12.5f+j);
    }
    assert(w.at(810,125)==-1&&w.at(810,254)==-1);
    for(int j=0;j<7;j++)assert(click(ui::tab(j))&&w.page==j);
    assert(click(ui::tab(7))&&w.page==7);
    for(int j=0;j<7;j++)assert(click(ui::tab(j))&&w.page==j+7);
    assert(click(ui::systemRow(3))&&w.keyHeight==98);
    assert(click(ui::systemRow(6))&&w.compact);
    assert(click(ui::restore)&&!w.compact);
    assert(click(ui::tab(5))&&w.page==12);
    assert(click(ui::gridCell(15,0))&&w.cell==12*16+15&&w.a[grid(w.cell)]);
    assert(click(ui::gridCell(15,0))&&!w.a[grid(w.cell)]);
    assert(click(ui::tab(7))&&w.page==0);
    w.learn=-2;
    assert(click(ui::variationSwitch(2))&&w.learn==w.base()+variations[2]);
}

int main(){
    checkPiano();
    checkContact();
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
    auto endpoints=[&](int id,int left,int right,int y){
        assert(w.at(left,y)==id&&w.at(right,y)==id);
        auto c=spec(id);
        assert(std::abs(w.slider(id,left)-c.low)<.0001);
        assert(std::abs(w.slider(id,right)-c.high)<.0001);
    };
    for(w.bell=0;w.bell<maxSlots;w.bell++){
        for(w.page=0;w.page<17;w.page++){
            if(w.page==6||w.page==12||w.page==13)continue;
            for(int j=0;j<7;j++){
                if(!w.page){
                    endpoints(w.base()+rows[j],ui::valueTrack.left,ui::valueTrack.right,ui::playY[j]);
                    endpoints(w.base()+variations[j],ui::variationTrack.left,ui::variationTrack.right,ui::playY[j]);
                    continue;
                }
                int i=w.id(j);
                assert(!meter(i));
                if(discrete(i))continue;
                for(int p=0;p<(w.page==1?bellCount:1);p++){
                    w.values()[6]=p;
                    endpoints(i,ui::wideTrack.left,ui::wideTrack.right,ui::row(j).cy());
                }
            }
        }
    }
}
