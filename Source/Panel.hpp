// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/ui/studio.hpp"
#include "StrikePanel.hpp"
#include "vendor/pulso/common/include/pm/midi/file.hpp"

struct Workshop {
    pm::ui::StudioPanel studioPanel{parameterCount,ui::stage,false,.55f,1.65f,pm::model::bell,parameterCount+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::extension(maxSlots))};
    bool stripVisible()const{return !picking&&!pointPad.open&&!keyEditor.open();}
    pm::ui::MicStrip micStrip()const{
        int i=part(bell,micId),j=base()+32,k=base()+33;
        return {bell,i,j,k,a[i],a[j],a[k]};
    }

    bool modeHover=false,rack=true,picking=false;
    static constexpr int pickerRows=(bellCount+2)/3, pickerWidth=356, pickerHeight=464/pickerRows;
    foundry::Pose group[maxSlots];
    foundry::Contact contacts[maxSlots]{};
    foundry::Mesh picker;
    foundry::Pick pointer;
    int crossX=0,crossY=0;
    bool pickerReady=false;
    foundry::Pick pick(const foundry::Pose& camera,int x,int y){
        if(picking||!ui::stage.contains(x,y))return {};
        if(!pickerReady){picker.prepare(camera,true);pickerReady=true;}
        return picker.pick(x-ui::stage.cx(),ui::stage.cy()-y);
    }
    bool aim(const foundry::Pose& camera,int x,int y,bool enabled){
        auto previous=pointer;
        pointer=enabled&&!keyEditor.open()?pick(camera,x,y):foundry::Pick{};
        crossX=x;crossY=y;
        return pointer.point.face||previous.point.face;
    }
    StrikePanel strikes;
    bool stageControl(foundry::Pose& camera,int x,int y){
        if(picking)return false;
        pointer={};
        input.cancel();
        if(strikes.press(bell,x,y,input,!page&&!compact&&!pointPad.open))return true;
        if(ui::focus.contains(x,y)&&!rack)camera.resetView();
        bool side=ui::sideView.contains(x,y),bend=ui::bendView.contains(x,y);
        if(!side&&!bend&&!ui::frontView.contains(x,y))return false;
        auto& t=strikes.targets[bell];
        t.point.face=side?foundry::Areas::side:bend?foundry::Areas::bend:foundry::Areas::front;
        t.preview=true;
        rack=false;
        camera.yaw=side?1.57079633f:bend?.78539816f:0.f;camera.pitch=-.12f;camera.zoom=1.17f;camera.pan={};
        return true;
    }
    foundry::SurfaceStrike tap(foundry::Pick hit,bool muted){
        if(rack){bell=hit.item/5;clampSelection();}
        strikes.targets[bell].point=hit.point;
        return strikes.hit(bell,muted);
    }
    using Time=std::chrono::steady_clock;
    Time::time_point hits[maxSlots]{};
    static constexpr const char* letters="QWERTYUIOPASDFGHJKLZXCVBNM";
    static constexpr const char* strokes[]={"Open mouth","Muted body","Open body","Muted mouth","Choke"};
    static constexpr const char* instruments[]={"Bell 1","Bell 2","Bell 3","Bell 4","Bell 5","Bell 6","Bell 7","Bell 8","Bell 9","Bell 10","Bell 11","Bell 12","Bell 13"};
    pm::ui::KeyEditor keyEditor;
    pm::play::Book book()const{return Executions::book(a,slots(a));}
    int pianoOffset=pm::ui::Piano::home(54),grabX=0,grabY=0,grabOffset=0;
    enum PianoDrag {idle,pressed,panning,scrollbar} pianoDrag=idle;
    pm::ui::RackPiano keyboardLayout()const{
        return {54,phraseBase,slots(a),5,pianoOffset,keyHeight};
    }
    pm::ui::Slots rackSlots=ui::strip;
    void revealBell(){
        rackSlots.reveal(bell);
        int first=60+5*bell;
        pianoOffset=bell?keyboardLayout().reveal(first,first+4):pm::ui::Piano::home(54);
    }
    int bank()const{return bell/4*4;}
    void clampSelection(){
        bell=std::min(bell,slots(a)-1);
        revealBell();
        if(cell/16<bank()||cell/16>=bank()+4||cell/16>=slots(a))cell=bell*16;
    }
    int letter(unsigned key)const{
        if(key>='a'&&key<='z')key-=32;
        for(int i=0;i<26;i++)if(unsigned(letters[i])==key){
            if(i>=20)return phraseBase+i-20;
            int n=bank()*5+i;return n<slots(a)*5?n:-1;
        }
        return -1;
    }
    int pianoAt(int x,int y)const{return keyboardLayout().actionAt(x,y);}
    Time::time_point played[phraseBase]{};
    int lastKey=-1;
    bool fading=false;
    void announce(int note){
        if(note<0||note>=phraseBase)return;
        played[note]=Time::now();lastKey=note;fading=true;
    }
    float opacity(){
        if(picking){fading=false;return 0;}
        if(lastKey<0)return 0;
        float age=std::chrono::duration<float>(Time::now()-played[lastKey]).count();
        float alpha=std::clamp((.94f-age)/.52f,0.f,1.f);
        fading=alpha>0;
        return alpha*alpha*(3-2*alpha);
    }
    void caption(ui::Painter& g)const{
        g.frame(ui::caption,ui::surface);
        g.text(ui::caption.x+12,ui::caption.y+21,instruments[lastKey/5],ui::teal,ui::mono);
        int mode=int(a[gestureId(lastKey/5)]);
        auto point=contacts[lastKey/5];
        bool muted=lastKey%5==1||lastKey%5==3;
        const char* name=strokes[lastKey%5];
        if(point.face&&lastKey%5!=4){
            if(point.face==foundry::Areas::front)name=muted?"Front  /  Muted":"Front  /  Open";
            else if(point.face==foundry::Areas::bend)name=muted?"Bend  /  Muted":"Bend  /  Open";
            else name=muted?"Side  /  Muted":"Side  /  Open";
        }else if(mode&&lastKey%5!=4)name=gestureNames[mode];
        g.text(ui::caption.x+90,ui::caption.y+21,name,ui::paper,ui::bold);
    }
    pm::ui::PointPad pointPad;
    pm::ui::PointPad::Data pointData(int d)const{
        auto axis=[&](int j){
            int v=Depths::id(TargetX+j,d);
            return pm::ui::PointPad::Axis{StrikePanel::firstEntry+j,v,float(strikes.targets[d].value(j)),a[v],102+j,controller(v)};
        };
        return {d,shapeId(d),int(a[shapeId(d)]),axis(0),axis(1)};
    }
    template<class Write>bool editPoint(int x,int y,bool start,bool right,Write write){
        int d=start?bell:pointPad.part;
        auto update=[&](int i,float v){
            if(i<Depths::first)strikes.targets[d].set(i-StrikePanel::firstEntry,v);
            else write(i,v);
        };
        if(!start)return pointPad.move(x,y,pointData(d),update);
        if(!pointPad.down(x,y,right,pointData(d),input,update))return false;
        strikes.editingBell=d;
        return true;
    }
    void surfaceGesture(ui::Painter& g)const{
        int id=gestureId(bell);
        g.center(pm::ui::dockLabel(3),"Grip",ui::paper);
        pm::ui::dockDial(3).paint(g,input,base()+8,a[base()+8],0,100,{"%"});
        pm::ui::dockDial(3,true).paint(g,input,base()+14,a[base()+14],0,100,{"%"});
        g.center(pm::ui::dockLabel(0),"Gesture",ui::paper);
        pm::ui::dockChoice().paint(g,input,id,a[id],0,6,{},controller(id));
    }
    void piano(ui::Painter& g)const{
        using namespace ui;
        strikes.paint(g,bell);
        pointPad.paint(g,input,pointData(bell));
        surfaceGesture(g);
        auto now=Time::now();
        auto layout=keyboardLayout();
        layout.paint(g,[&](int j)->pm::ui::PianoLabel{
            constexpr const char* codes[]={"O","MB","B","M","X"};
            int n=layout.action(j);
            if(n<0)return {j,0,nullptr,false,true};
            bool phrase=n>=phraseBase,unused=!phrase&&n>=slots(a)*5;
            bool lit=phrase?int(a[phraseMeter])==n-phraseBase+1:
                            std::chrono::duration<float>(now-played[n]).count()<.19f;
            int index=phrase?20+n-phraseBase:n-bank()*5;
            char key=unused?'+':phrase||(index>=0&&index<20)?letters[index]:0;
            return {noteForAction(a,n),key,phrase||unused?nullptr:codes[n%5],
                    phrase,unused,lit,!phrase&&n/5==bell,phrase?-1:n/5};
        },book(),keyEditor.note,bell);
    }
    void strike(int b,unsigned code){
        if(recording&&code)take.push_back({std::chrono::duration<double,std::milli>(Time::now()-takeStart).count(),5*b+int((code>>7)&7),int(code&127),contacts[b]});
        hits[b]=Time::now();announce(5*b+((code>>7)&7));
    }
    bool moving()const{
        if(!rack)return false;
        auto now=Time::now();
        for(auto t:hits)if(std::chrono::duration<float>(now-t).count()<(view==3?2.6f:.85f))return true;
        return false;
    }
    void scene(foundry::Pose& camera){
        pickerReady=false;
        int selected=keyEditor.open()?keyEditor.selection(book()).part:bell;
        shape(camera,rack?bell:selected);
        camera.count=slots(a);camera.group=rack?group:nullptr;camera.selected=selected;
        if(!rack)return;
        auto now=Time::now();
        for(int b=0;b<slots(a);b++){
            auto& q=group[b];q=camera;q.group=nullptr;
            if(b==bell)continue;
            auto v=a+baseFor(b);
            unsigned code=unsigned(v[5]);int art=(code>>7)&7;
            float t=std::chrono::duration<float>(now-hits[b]).count();
            q.striker=code&&art!=4&&t<(view==3?1.3f:.40f);
            q.position=v[3]*.01f;q.grip=v[8]*.01f;q.body=art==1||art==2;
            q.hit=q.wavePower=q.vibration=q.flash=0;
            if(code)q.contact(code);
            shape(q,b);
            if(code&&t<(view==3?2.6f:.85f)){
                foundry::applyResponse(q,unsigned(v[16]));q.ring(unsigned(v[17]));
                foundry::swing(q,t,(code&127)/127.f,art==1||art==3,art==4);
            }
        }
    }
    bool hover(int x,int y){
        bool was=modeHover;modeHover=ui::mode.contains(x,y);return was!=modeHover;
    }
#include "Performance.hpp"
    int bell=0,page=0,slot=1,view=1;
    const char* message="Shared files in ~/.foundry";
    float a[parameterCount]{};
    Workshop(){for(int i=0;i<total;i++)a[i]=spec(i).start;}
    int base()const{return baseFor(bell);}
    float* values(){return a+base();}
    int id(int row)const{
        constexpr int map[][7]={{},{23,24,25,26,27,28,29},{18,19,20,2,21,22,30},
            {164,165,166,167,168,169,170},{38,31,32,33,34,35,171},{160,161,162,163,37,36,4},{},
            {208,209,210,211,standId,layoutId,linkId},{212,213,214,221,215,216,tempId},
            {217,32,33,218,219,220,38},{spaceId,roomId,roomDistance,roomWidth,roomPan,34,171},
            {claveId,fillId,styleId,sequenceMode,chainLength,161,162}};
        if(page>=14){
            const int extraRows[][7]={
                {base()+8,gestureId(bell,openingMs),gestureId(bell,openingDelay),gestureId(bell,endGrip),
                    gestureId(bell,openingCurve),gestureId(bell,handArea),part(bell,releaseId)},
                {gestureId(bell,edgeDepth),gestureId(bell,lipRadius),gestureId(bell,stickZone),base()+9,
                    gestureId(bell,slideSpeed),gestureId(bell,lipStiffness),gestureId(bell,lipWear)},
                {base()+30,part(bell,flexId),base()+21,part(bell,frictionId),gestureId(bell,pairSensitivity),
                    part(bell,glanceId),gestureId(bell,gestureCCs)}
            };
            return extraRows[page-14][row];
        }
        int k=map[page][row];return k<global?base()+k:k>=extension&&k<standId?part(bell,k-extension):k;
    }
    pm::ui::Entry input;
    pm::ui::Turn turn;
    int controller(int i)const{
        if(Depths::depth(i))return int(a[Depths::map(i)])-1;
        int cc=-1;
        for(auto m:performanceCCs)if(i==base()+m.field)cc=m.number;
        if(i>=gestureStart&&a[gestureId(bell,gestureCCs)]){
            int k=gestureCCNumber(gestureField(i));
            if(k>=0)cc=k;
        }
        for(int j=mapStart;j<cpuMeter;++j){
            int code=int(a[j]);
            if(!code)continue;
            if(learnTarget(code)==i)return code%128;
            if(code%128==cc)cc=-1;
        }
        return cc>=0&&Depths::find(a,cc)>=0?-1:cc;
    }
    template<class Write>void assign(int i,int cc,Write write){
        Depths::clear(a,cc,write);
        if(Depths::depth(i)){
            for(int j=mapStart;j<cpuMeter;++j)if(a[j]&&int(a[j])%128==cc)write(j,0);
            write(Depths::map(i),cc+1);
        }else pm::ui::assignCC(a,mapStart,cpuMeter,nextMap,i,learnKey(i),cc,learnTarget,write);
        learn=-1;message=cc<0?"Controller reset":"Controller assigned";
    }
    template<class Write>void type(unsigned key,Write write){
        if(keyEditor.type(key,input,book(),write))return;
        input.key(key,[&](int i,float v){
            if(Depths::depth(i)){write(i,clean(i,v));return;}
            if(i>=StrikePanel::firstEntry)
                strikes.targets[strikes.editingBell].set(i-StrikePanel::firstEntry,v);
            else if(i<total)write(i,clean(i,v));
            else write(stepTarget,stepValue(i-total,v));
        },[&](int i,int cc){assign(i,cc,write);});
    }
    int at(int x,int y)const{
        if(picking)return -1;
        if(!compact&&!page&&pm::ui::auditionDial(true).contains(x,y))return Depths::id(Velocity,bell);
        if(ui::strikePanel.contains(x,y)){
            if(pm::ui::dockChoice().contains(x,y))return gestureId(bell);
            if(pm::ui::dockDial(3).contains(x,y))return base()+8;
            if(pm::ui::dockDial(3,true).contains(x,y))return base()+14;
            return -1;
        }
        if(compact||page==13||page==6||!ui::side.contains(x,y))return -1;
        if(page==12){
            if(ui::stepDial(ui::velocity).contains(x,y))return total;
            if(ui::stepDial(ui::timing).contains(x,y))return total+1;
            return -1;
        }
        for(int j=0;j<7;++j){
            if(page){
                if(ui::row(j).contains(x,y)){
                    int i=id(j),v=variationFor(bell,i);
                    return v>=0&&pm::ui::pairedRow(ui::row(j),true).contains(x,y)?v:i;
                }
            }else{
                if(ui::playDial(j).contains(x,y))return base()+rows[j];
                if(ui::playDial(j,true).contains(x,y))
                    return base()+variations[j];
            }
        }
        return -1;
    }
    int stepTarget=0,stepField=0;
    int stepValue(int field,float v)const{
        auto h=Stroke::decode(int(a[stepTarget]));
        if(!h.velocity)h.velocity=100;
        if(field)h.ms=int(std::round(std::clamp(v,-40.f,40.f)));
        else h.velocity=int(std::round(std::clamp(v,1.f,127.f)));
        return h.pack();
    }
    int beginTurn(int i,int y){
        if(i>=total&&i<Depths::first){
            stepTarget=grid(cell);stepField=i-total;
            auto h=Stroke::decode(int(a[stepTarget]));
            turn={y,float(stepField?h.ms:h.velocity)};
            return stepTarget;
        }
        turn={y,a[i]};return i;
    }
    float turned(int i,int y)const{
        if(i==stepTarget&&stepTarget)
            return stepValue(stepField,stepField?turn.value(y,-40,40):turn.value(y,1,127));
        auto k=spec(i);
        return clean(i,turn.value(y,k.low,k.high));
    }
    pm::ui::Scale units(int i)const{
        auto k=spec(i);
        if(i==base()||i==base()+1){
            auto ratios=profileRatios(bell);
            if(i==base())return {"Hz",1,ratios[0]};
            return {"s",2,ratios[1]};
        }
        if(page==1){
            auto ref=bells[int(a[base()+6])].size;
            switch(fieldOf(i)){
                case 24:return {"mm",2,ref.wall};
                case 27:return {"mm",1,ref.length*.01};
                case 28:return {"mm",1,ref.depth*.01};
                case 29:return {"mm",1,ref.width*.01};
            }
        }
        int digits=k.high<=2||i==part(bell,delayId)||i==gestureId(bell,lipRadius)?2:
                   i==base()+4||i==171||i==base()+38?1:0;
        return {k.unit,digits};
    }
    void shape(foundry::Pose& p,int b){
        p.target=contacts[b];
        p.hovered=!keyEditor.open()&&pointer.point.face&&b==(rack?pointer.item/5:bell)?pointer.point.face:foundry::Areas::classic;
        auto& t=strikes.targets[b];
        p.preview=!keyEditor.open()&&b==bell&&t.preview?t.point:foundry::Contact{};
        auto v=a+baseFor(b);auto size=shellSize(v);p.mode=view;p.layout=int(a[layoutId]);p.standType=int(a[standId]);p.exploded=exploded;
        auto e=a+part(b);p.mount=mountFor(int(v[6]),e);p.dent=e[dentId]*.01f;p.asym=e[asymId]*.01f;p.mic=int(e[micId]);
        // One model unit represents 95 mm. Ring 11 is the outer lip.
        p.length=size.length/(1.99*95);
        p.width=(size.width+2*size.wall)/(1.70*95);
        p.depth=(size.depth+2*size.wall)/(.89*95);
        p.metal=materialOf(v);p.diameter=v[20]/20;p.stick=int(v[18]);p.thickness=size.wall;
        int mode=int(a[gestureId(b)]);
        p.lip=.01f*a[gestureId(b,edgeDepth)];
        if(p.target.face){
            p.lip*=foundry::lipOverlap(p.target,size.length,v[20],a[gestureId(b,lipRadius)],p.angle);
        }else if(mode==OriginalHit||mode==HandBloom)p.lip=0;
        else if(mode==AutomaticEdge)p.lip*=std::clamp(1.3f-1.7f*p.position,0.f,1.f);
        p.slide=p.lip*(!p.target.face&&mode==GlancingEdge?1.f:.005f*a[gestureId(b,slideSpeed)]);
        p.bloom=hasBloom(mode);
        p.micDistance=v[32];p.micAngle=v[33];
        studioPanel.place(p,b,v[33],v[32],p.mic,
            {(size.width+2*size.wall)/20,size.length/20,(size.depth+2*size.wall)/20},1/9.5,1);
        p.heat=unsigned(v[39]);p.hand=v[30];p.wear=v[26];p.scuff=v[22];
        auto ratios=profileRatios(b);
        p.pitchRatio=ratios[0];p.decayRatio=ratios[1];
    }
    std::array<double,2> profileRatios(int b)const{
        auto v=a+baseFor(b);
        int profile=int(v[6]);
        bool fit=v[36]&&a[cal+1];
        int main=cal;
        for(int i=cal+4;i<204;i+=4)if(a[i+1]>a[main+1])main=i;
        double hz=(fit?a[main]:bells[profile].hz)/540.*
            shellPitch(v,0);
        double seconds=materials[materialOf(v)].life*(fit?a[main+2]:bells[profile].seconds)/(.65*(1+v[26]*.012));
        return {hz,seconds};
    }
    template<class Write>void library(int row,Write write){
        if(row==0){slot=slot%8+1;return;}
        if(row==5||row==6){
            clearBloom();
            for(int i=0;i<total;i++)if(!meter(i))write(i,spec(i).start);
            for(int i=Depths::first;i<parameterCount;++i)write(i,0);
            if(row==5){
                bell=0;
                write(6,1);write(160,4);write(163,24);write(171,-5);
                for(int i=164;i<=169;i++)write(i,35);
                write(170,7);
                for(int b=0;b<4;b++)write(stride*b+31,float(b*23-34));
            }
            clampSelection();message=row==5?"Salsa kit ready. Start on Groove.":"Defaults restored";return;
        }
        bool fit=row==3;
        if(row==4){write(base()+36,0);message="Factory modes active";return;}
#ifdef _WIN32
        auto home=std::getenv("USERPROFILE");
#else
        auto home=std::getenv("HOME");
#endif
        if(!home){message="Home folder unavailable";return;}
        char dir[2048],path[2100];
        if(snprintf(dir,sizeof dir,"%s/.foundry",home)>=int(sizeof dir)){message="Path too long";return;}
#ifdef _WIN32
        _mkdir(dir);
#else
        mkdir(dir,0700);
#endif
        snprintf(path,sizeof path,"%s/%s%d.txt",dir,fit?"fit":"kit",slot);
        bool save=row==1;
        FILE* f=fopen(path,save?"w":"r");
        if(!f){message=save?"Cannot save slot":"File missing or unreadable";return;}
        int start=fit?cal:0;
        if(save){
            fprintf(f,"343\n");
            for(int i=0;i<total;i++)fprintf(f,"%.9g\n",meter(i)?0.:a[i]);
            for(int i=Depths::first;i<parameterCount;++i)fprintf(f,"%.9g\n",a[i]);
            message=fclose(f)?"Save failed":"Kit saved";return;
        }
        float data[parameterCount]{};int version=0;
        bool ok=fscanf(f,"%d",&version)==1&&(fit?version==221:version==220||version==222||version==223||version==300||version==310||version==340||version==341||version==342||version==343);
        int end=version>=340?total:version==310?extraBands:version==300?cpuMeter:version>=222?phraseMeter:legacyMap;
        for(int i=start;ok&&i<end;i++){
            auto k=spec(i);
            ok=fscanf(f,"%f",data+i)==1&&std::isfinite(data[i])&&data[i]>=k.low&&data[i]<=k.high;
        }
        if(version==341||version==342||version==343)for(int i=Depths::first;ok&&i<(version==341?Depths::end:version==342?Executions::first:parameterCount);++i)
            ok=fscanf(f,"%f",data+i)==1&&std::isfinite(data[i])&&data[i]==clean(i,data[i]);
        fclose(f);
        if(!ok){message="Invalid file";return;}
        for(int i=start;i<end;i++)if(!meter(i))write(i,data[i]);
        if(!fit)for(int i=Depths::first;i<parameterCount;++i)write(i,data[i]);
        if(!fit)clearBloom();
        if(!fit&&version<300)for(int i=extension;i<cpuMeter;i++)write(i,spec(i).start);
        if(!fit&&version<340)for(int i=gestureStart;i<total;i++)write(i,spec(i).start);
        if(!fit&&version<310)for(int i=slotsId;i<extraBands;i++)if(!meter(i))write(i,spec(i).start);
        clampSelection();
        if(version==222&&!data[legacyMap])write(legacyMap,2);
        if(version==220)write(legacyMap,1);
        if(fit)write(base()+36,1);
        message=fit?"Measured modes loaded":"Kit loaded";
    }
    static ui::Rect choice(int i){
        return {28+i/pickerRows*pickerWidth,86+i%pickerRows*pickerHeight,pickerWidth-6,pickerHeight-4};
    }
    static int flatPad(int x,int y,bool right){
        if(ui::flatPad(0).contains(x,y))return right?3:0;
        if(ui::flatPad(1).contains(x,y))return right?1:2;
        return -1;
    }
    template<class Write>int pressPiano(int x,int y,Write write){
        int note=keyboardLayout().indexAt(x,y);
        int n=pianoAt(x,y);
        if(n>=0)note=noteForAction(a,n);
        auto r=book().route(note);
        if(r.silent())return -1;
        if(r.assigned())return 128+note;
        if(n>=slots(a)*5&&n<phraseBase)write(slotsId,n/5+1);
        return n;
    }
    // Only defer a tap when the keyboard can pan. Dragging over a pattern
    // or an unused key must never trigger a phrase or extend the rack.
    bool beginPianoDrag(int x,int y){
        if(!ui::keyboard.contains(x,y))return false;
        auto layout=keyboardLayout();
        if(!layout.limit)return false;
        grabX=x;grabY=y;grabOffset=layout.offset;
        if(ui::rail.contains(x,y)){
            pianoDrag=scrollbar;
            auto r=layout.thumb();
            if(!r.contains(x,y)){
                grabX=r.cx();
                movePiano(x);
            }
        }else pianoDrag=pressed;
        return true;
    }
    bool movePiano(int x){
        if(pianoDrag==idle)return false;
        int dx=x-grabX;
        if(pianoDrag==pressed&&std::abs(dx)>=5)pianoDrag=panning;
        if(pianoDrag!=pressed)pianoOffset=keyboardLayout().drag(grabOffset,dx,pianoDrag==scrollbar);
        return true;
    }
    template<class Write>int endPianoDrag(int x,int y,Write write){
        movePiano(x);
        bool tap=pianoDrag==pressed&&ui::keys.contains(x,y)&&std::abs(y-grabY)<6;
        pianoDrag=idle;
        return tap?pressPiano(grabX,grabY,write):-1;
    }
    bool scrollPiano(int x,int y,double steps){
        if(!picking&&rackSlots.scroll(x,y,steps))return true;
        if(!ui::keyboard.contains(x,y)||picking)return false;
        auto layout=keyboardLayout();
        if(!layout.limit)return false;
        pianoOffset=layout.wheel(steps);
        return true;
    }
    int beforeBloom[maxSlots]{};
    void clearBloom(){
        std::fill_n(beforeBloom,maxSlots,0);
    }
    template<class Write>bool click(int x,int y,bool threeD,Write write,bool reverse=false){
        input.cancel();
        if(!picking){
            auto piano=keyboardLayout();
            if(int key=piano.configAt(x,y);key>=0){
                auto action=piano.action(key);
                keyEditor.choose(action<0?key:noteForAction(a,action),action>=0&&action<5*slots(a)?action/5:bell);
                pointPad.open=false;return true;
            }
            bool viewControl=ui::focus.contains(x,y)||ui::resetView.contains(x,y)||
                ui::mode.contains(x,y)||ui::model.contains(x,y)||ui::vibration.contains(x,y);
            if(keyEditor.down(x,y,reverse,input,book(),write,viewControl))return true;
        }
        if(picking){
            picking=false;
            for(int i=0;i<bellCount;i++)if(choice(i).contains(x,y))write(base()+6,bellOrder[i]);
            return true;
        }
        if(editPoint(x,y,true,reverse,write))return true;
        if(!page&&!compact){
            int id=Depths::id(Velocity,bell);
            auto outer=pm::ui::auditionDial(true);
            if(outer.contains(x,y)){
                if(learn==-2){learn=id;message="Move a MIDI controller";return true;}
                return outer.start(input,id,x,y,{"%"});
            }
        }
        if(ui::strikePanel.contains(x,y)){
            int i=at(x,y);
            if(i>=0){
                if(learn==-2){learn=i;message="Move a MIDI controller";return true;}
                if(i==gestureId(bell))return pm::ui::dockChoice().start(input,i,x,y);
                if(i==base()+8||i==base()+14)return pm::ui::dockDial(3,i==base()+14).start(input,i,x,y,{"%"});
            }
        }
        for(int j=0;j<3;j++)if(ui::gestureTab(j).contains(x,y)){
            compact=false;page=page==14+j?0:14+j;return true;
        }
        if(!compact&&learn==-1&&page==16&&ui::gestureBadge.contains(x,y)){
            input.begin(gestureId(bell),pm::ui::Entry::Controller);return true;
        }
        if(!compact&&(page==14||page==16)&&ui::gestureSelect.contains(x,y)){
            int i=gestureId(bell),mode=int(a[i]);
            if(learn==-2){learn=i;message="Move a MIDI controller";return true;}
            if(page==14){
                // Reuse the released gesture parameter so kits, CC26 and
                // automation stay in sync. XY handles edge contact separately.
                auto& previous=beforeBloom[bell];
                if(hasBloom(mode)){
                    write(i,mode==HandBloom?OriginalHit:(previous?previous:DirectEdge));
                    previous=0;
                }else{
                    previous=mode;
                    write(i,mode==OriginalHit?HandBloom:EdgeBloom);
                }
            }else{
                beforeBloom[bell]=0;
                bool back=reverse||x<ui::gestureSelect.cx();
                write(i,(mode+(back?6:1))%7);
            }
            return true;
        }
        if(ui::profileName.contains(x,y)){picking=true;return true;}
        if(ui::profile.contains(x,y)){
            int direction=reverse||x<ui::profileName.x?-1:1;
            write(base()+6,stepProfile(int(values()[6]),direction));
            return true;
        }
        if(ui::minusBell.contains(x,y)||ui::plusBell.contains(x,y)){
            int n=std::clamp(slots(a)+(ui::minusBell.contains(x,y)?-1:1),1,int(maxSlots));
            if(n>slots(a))bell=n-1;
            write(slotsId,n);
            if(a[160]!=4&&(int(a[160])>=5?int(a[160])-1:int(a[160]))>=n)write(160,0);
            clampSelection();return true;
        }
        if(int b=rackSlots.hit(x,y);b!=-1){
            if(b<0)return true;
            bell=b;
            if(b>=slots(a))write(slotsId,b+1);
            clampSelection();return true;
        }
        if(threeD&&ui::focus.contains(x,y)){rack=!rack;return true;}
        if(threeD&&ui::mode.contains(x,y)){view=(view+1)%4;return true;}
        if(compact){
            if(ui::tabs.contains(x,y)||ui::restore.contains(x,y)){compact=false;return true;}
            if(ui::transport.contains(x,y)){write(162,a[162]?0:1);return true;}
            return false;
        }
        for(int j=0;j<8;j++)if(ui::tab(j).contains(x,y)){
            pointPad.open=false;bool more=page>=7&&page<14;page=j==7?(more?0:7):j+(more?7:0);return true;
        }
        if(page==12){
            int i=at(x,y);
            if(i>=total&&i<Depths::first){
                stepTarget=grid(cell);
                auto dial=ui::stepDial(i==total?ui::velocity:ui::timing);
                return dial.start(input,i,x,y);
            }
        }
        if(studioClick(x,y,write))return true;
        if(page==5&&ui::sideAction.contains(x,y)){
            write(legacyMap,(int(a[legacyMap])+1)%4);return true;
        }
        if(page==1&&ui::sideAction.contains(x,y)){
            for(int j=23;j<=29;j++)write(base()+j,controls[j].start);
            return true;
        }
        if(page==6){
            for(int j=0;j<7;j++)if(ui::rowButton(j).contains(x,y)){library(j,write);return true;}
        }
        int i=at(x,y);
        if(i<0)return false;
        if(learn==-2&&!meter(i)){learn=i;message="Move a MIDI controller";return true;}
        if(!page){
            for(int j=0;j<7;++j){
                auto dial=ui::playDial(j,i==base()+variations[j]);
                if(dial.contains(x,y))return dial.start(input,i,x,y,units(i));
            }
        }
        for(int j=0;j<7;++j)if(ui::row(j).contains(x,y)){
            auto r=ui::row(j);
            if(!discrete(i)){
                int v=variationFor(bell,id(j));
                auto dial=v>=0?pm::ui::pairedRow(r,i==v):ui::rowDial(r);
                return !dial.contains(x,y)||dial.start(input,i,x,y,units(i));
            }
            if(ui::choiceCC(j).contains(x,y)){
                input.begin(i,pm::ui::Entry::Controller);return true;
            }
        }
        if(discrete(i)){
#ifdef SDL_MAIN_HANDLED
            if(i==162){write(i,a[i]?0:1);return true;}
#endif
            if(fieldOf(i)==36&&!a[cal+1]){page=6;message="Load a fit file first";return true;}
            float next=a[i]>=spec(i).high?spec(i).low:a[i]+1;
            if(i==160){
                if(next<4&&next>=slots(a))next=4;
                if(next>4&&next>slots(a))next=0;
                if(next!=4){bell=int(next)-(next>4);clampSelection();}
            }
            write(i,next);return true;
        }
        return false;
    }
    // Keep conditional settings editable even when their source is silent.
    const char* context(int i)const{
        auto v=a+base();
        auto ext=a+part(bell);
        int mount=mountFor(int(v[6]),ext);
        if(page==3){
            constexpr const char* hints[]={"Strong / light","Shifts aim","Recalls aim","Fast repeats",
                                           "Dynamics","Long runs","Patterns only"};
            return hints[i-164];
        }
        if(page>=14){
            if(i==gestureId(bell,pairSensitivity))return "Double / Auto";
        }
        if(i==base()+30&&!v[8]&&!v[14])return "Add grip";
        if(i==part(bell,releaseId)&&mount!=1)return "Handheld only";
        if(i==part(bell,tensionId)&&mount!=0)return "Clamped only";
        if(i==part(bell,padId)&&mount!=0&&!(mount==2&&a[linkId]))return "Use clamp";
        if(i==linkId&&!a[linkId])return "No transfer";
        if(i==part(bell,bleedId)||i==163)return "Other bells";
        if(i>=roomId&&i<=roomPan&&!a[spaceId])return "Room off";
        if(i==161&&a[162]==2)return "Host tempo";
        return nullptr;
    }
    void background(ui::Painter& g,int active,bool threeD)const{
        using namespace ui;
        g.fill({0,0,Canvas::width,Canvas::height},backgroundColor);
        g.frame(viewport,well,13);
        if(!threeD)for(int i=0;i<2;i++){
            auto r=ui::flatPad(i);
            bool lit=active==2*i||active==(i?1:3);
            g.frame(r,lit?amber:raised,10,lit?amber:edge);
            g.center({r.x,r.cy()-26,r.w,30},i?"BODY":"MOUTH",lit?ink:paper,title);
            g.center({r.x,r.cy()+4,r.w,30},i?"High tap":"Low accent",lit?ink:sand,regular);
        }
    }
    void header(ui::Painter& g)const{
        using namespace ui;
        pm::ui::brand(g,"FOUNDRY",bells[int(a[base()+6])].name);
        g.button(minusBell,"-");g.button(plusBell,"+");
        rackSlots.arrows(g);
        for(int b=rackSlots.first;b<rackSlots.first+rackSlots.visible;++b){
            auto v=a+baseFor(b);
            float energy=(unsigned(v[39])&63)/63.f;
            rackSlots.draw(g,b,bell,slots(a),codes[int(v[6])],energy);
        }
    }
    void toolbar(ui::Painter& g,const foundry::Pose& pose,bool threeD)const{
        using namespace ui;
        constexpr const char* actions[]={"Hand Bloom","Edge","Contact"};
        for(int j=0;j<3;j++)g.button(gestureTab(j),actions[j],page==14+j);
        int gesture=int(a[gestureId(bell)]);
        if(hasBloom(gesture))g.fill({168,124,81,2},amber);
        if(!contacts[bell].face&&gesture!=OriginalHit&&gesture!=HandBloom)g.fill({274,124,54,2},amber);
        g.frame({28,86,threeD?121:82,39},surface,7);
        g.fill(model,threeD?teal:raised,4);
        g.fill(vibration,pose.vibrate?teal:raised,4);
        unsigned cube=threeD?ink:teal;
        int x=model.cx(),y=model.cy();
        for(int sign:{-1,1}){
            g.line(x,y-6,x+sign*5,y-3,cube);
            g.line(x,y,x+sign*5,y-3,cube);
            g.line(x+sign*5,y-3,x+sign*5,y+3,cube);
            g.line(x,y+6,x+sign*5,y+3,cube);
        }
        g.line(x,y,x,y+6,cube);
        constexpr int heights[]={2,4,7,4,2};
        for(int i=0;i<5;i++){
            x=vibration.cx()+(i-2)*3;
            g.line(x,y-heights[i],x,y+heights[i],pose.vibrate?ink:teal);
        }
        if(threeD){
            g.fill(mode,raised,4);x=mode.cx();
            if(view==0){
                for(int s:{-1,1})for(int d:{-1,1})g.line(x+d*7,y,x,y+4*s,teal);
            }else if(view==1){
                for(int i=0;i<8;i++){
                    int u=int(std::lround(7*std::cos(i*.785398))),v=int(std::lround(7*std::sin(i*.785398)));
                    g.line(x+u/2,y+v/2,x+u,y+v,teal);
                }
            }else{
                g.fill({x-7,y-7,14,14},teal,7);g.fill({x-5,y-5,10,10},raised,5);
                if(view==3){g.line(x,y,x,y-3,teal);g.line(x,y,x+3,y+2,teal);}
            }
            if(view!=3)g.fill({x-2,y-2,4,4},teal,2);
            constexpr const char* styles[]={"Natural","Impact","Resonance","Slow motion"};
            if(pointer.point.face){
                for(int d:{-1,1}){
                    g.line(crossX+3*d,crossY,crossX+9*d,crossY,teal,2);
                    g.line(crossX,crossY+3*d,crossX,crossY+9*d,teal,2);
                }
            }
            if(modeHover)g.text(28,561,styles[view],teal,regular);
            g.frame(focus,raised,8);
            g.center({focus.x+14,focus.y,focus.w-14,focus.h},rack?"Focus bell":"Show kit",paper);
            x=focus.x+16;y=focus.cy();
            for(int u:{-5,5})for(int v:{-5,5}){
                g.line(x+u,y+v,x+u/2,y+v,amber);
                g.line(x+u,y+v,x+u,y+v/2,amber);
            }
            g.fill({x-2,y-2,4,4},amber,2);
            g.frame(resetView,surface,8);
            g.center(resetView,"Reset view",sand,regular);
        }
        g.fill({28,523,604,1},edge);
        if(threeD&&keyEditor.open()){
            keyEditor.legend(g,book(),543);
            g.text(32,562,"Drag to position   /   MMB orbit   /   Shift + MMB pan   /   Wheel zoom",sand);
            return;
        }
        const auto& t=strikes.targets[bell];
        bool aiming=pointer.point.face||t.preview;
        auto point=pointer.point.face?pointer.point:t.preview?t.point:contacts[bell];
        if(threeD&&point.face){
            int slot=rack&&pointer.point.face?pointer.item/5:bell;
            char info[48];
            snprintf(info,sizeof info,"%s %d  %s  X %03d  Y %03d",aiming?"AIM":"HIT",
                     slot+1,point.face==foundry::Areas::front?"FRONT":
                            point.face==foundry::Areas::bend?"BEND":"SIDE",point.x,point.y);
            g.text(28,543,info,aiming?teal:amber,mono);
            g.text(274,543,"MMB orbit  /  Shift + MMB pan  /  Wheel zoom",sand);
        }else g.text(28,543,threeD?"MMB orbit  /  Shift + MMB pan  /  Ctrl + MMB or wheel zoom":"Click to play  /  Right-click to mute",sand);
        char status[24];
        snprintf(status,sizeof status,"BELL %d %s",bell+1,a[base()+35]?"MUTED":"ACTIVE");
        g.right(632,543,status,a[base()+35]?amber:teal);
    }
    void playPanel(ui::Painter& g,const foundry::Pose& pose,bool active)const{
        using namespace ui;
        char s[64];
        snprintf(s,sizeof s,"Play    /    BELL %d    /    CH %d",bell+1,bell+1);
        g.text(665,99,s,sand,bold);
        g.frame({660,120,444,452},surface,11);
        pm::ui::playGrid(g,input,nullptr,true);
        pm::ui::pairTitle(g,7,"Velocity");
        int depth=Depths::id(Velocity,bell);
        pm::ui::auditionDial(true).paint(g,input,depth,a[depth],0,100,{"%"},controller(depth));
        pm::ui::auditionDial().paint(g,input,StrikePanel::firstEntry+2,strikes.targets[bell].velocity,1,127,{});
        for(int j=0;j<7;++j){
            int f=rows[j],i=base()+f,var=base()+variations[j];
            auto k=spec(i);
            pm::ui::pairTitle(g,j,f==3?"Classic position":k.name);
            double contact=-1;
            if(active&&a[var]>0&&!(f==3&&pose.target.face)){
                float actual=f==0?pose.hz:f==1?pose.decay:f==2?pose.hardness*100:
                    f==3?pose.position*100:f==9?pose.angle*57.29578f:
                    f==8?pose.grip*100:a[i]+pose.level;
                contact=std::clamp((actual-k.low)/(k.high-k.low),0.f,1.f);
            }
            playDial(j).paint(g,input,i,a[i],k.low,k.high,units(i),controller(i),amber,contact);
            playDial(j,true).paint(g,input,var,a[var],0,100,{"%"},controller(var),teal);
        }
    }
    void draw(ui::Painter& g,foundry::Pose& camera,bool activeNote,bool modelView){
        if(keyEditor.open()&&modelView&&!picking){
            keyEditor.project(g,ui::stage,book(),[&](auto& guide,pm::play::Kind){
                foundry::Mesh mesh;
                mesh.prepare(camera,true);
                int b=guide.part;
                auto start=mesh.rack?mesh.ranges[b].start:0;
                const auto& pose=mesh.rack?mesh.shells[b]:mesh.pose;
                using namespace foundry;
                Wall walls[]={{start,pose,Areas::front,mesh.rack},{start,pose,Areas::bend,mesh.rack},
                              {start,pose,Areas::side,mesh.rack}};
                guide.raster(mesh.triangles,mesh.triangles.size(),[&](pm::ui::Hit h)->pm::ui::ExecutionSurface::Point{
                    for(int face=0;face<3;++face){
                        auto p=walls[face].resolve(h);
                        if(p.face)return {float(p.x),float(p.y),face};
                    }
                    return {};
                });
            });
        }else keyEditor.guide.clear();
        drawContent(g,camera,activeNote,modelView);
        if(stripVisible())studioPanel.paint(g,micStrip());
    }
    void drawContent(ui::Painter& g,foundry::Pose& pose,bool active,bool threeD){
        using namespace ui;
        header(g);
        piano(g);
        constexpr const char* names[]={"Play","Shell","Mallet","Player","Mix","Groove","Library","Mount","Metal","Mics","Room","Arrange","Steps","System"};
        int start=page>=7&&page<14?7:0;
        g.frame(tabs,well,8);
        if(compact)g.button(tabs.inset(5),"Restore controls",true);
        else for(int j=0;j<8;j++){
            bool on=page==j+start&&j<7;
            g.fill(tab(j),on?teal:surface,4);
            g.center(tab(j),j==7?(start?"Back":"More"):names[j+start],on?ink:paper);
        }
        if(picking){
            g.frame({16,73,1088,486},well,12);
            for(int i=0;i<bellCount;i++){
                auto r=choice(i);
                int id=bellOrder[i];
                bool on=int(values()[6])==id;
                g.frame(r,on?teal:raised,6,on?teal:edge);
                g.text(r.x+11,r.cy()+5,bells[id].name,on?ink:paper,bold);
                if(bells[id].bank)g.right(r.x+r.w-11,r.cy()+5,"NEW",on?ink:amber);
            }
            return;
        }
        toolbar(g,pose,threeD);
        if(keyEditor.open()){keyEditor.paint(g,input,book());return;}
        if(pointPad.open){pointPad.paint(g,input,pointData(bell),true);return;}
        if(!page&&!compact){playPanel(g,pose,active);return;}
        g.frame(side,surface,12);
        if(compact){
            g.text(664,89,"PERFORMANCE",sand);
            g.button(restore,"Restore controls");
            for(int i=0;i<4&&bank()+i<slots(a);i++){
                int y=220+68*i;
                g.text(672,y,instruments[bank()+i],paper,bold);
                for(int j=0;j<4;j++){
                    int peak=(unsigned(a[baseFor(bank()+i)+39])>>(6*j))&63;
                    g.fill({772+j*80,y-13,70,14},well,3);
                    g.fill({772+j*80,y-13,peak*70/63,14},teal,3);
                }
            }
            g.button(transport,a[162]?"Stop":"Start",a[162]);return;
        }
        if(page==12||page==13){studioDraw(g);return;}
        if(page>=14){
            int mode=int(a[gestureId(bell)]);
            if(page==14){
                g.text(664,90,learn!=-1?message:"Grip after impact",teal);
                g.button(gestureSelect,hasBloom(mode)?"Hand Bloom   On":"Hand Bloom   Off",hasBloom(mode));
            }else if(page==15){
                g.text(664,90,learn!=-1?message:"XY hits follow the lip automatically",teal);
            }else{
                int i=gestureId(bell);
                if(learn!=-1)g.text(664,90,message,teal);
                else{
                    g.text(664,90,"Classic gesture",teal);
                    input.badge(g,gestureBadge,i,controller(i));
                }
                char text[64];snprintf(text,sizeof text,"<   %s   >",gestureNames[mode]);
                g.button(gestureSelect,text,mode!=OriginalHit);
            }
        }
        if(page==5)g.button(sideAction,a[legacyMap]==3?"Patterns 54-59":a[legacyMap]==1?"Legacy MIDI 56":a[legacyMap]==0?"Split MIDI 60":"C4  /  MIDI 60");
        if(page==1)g.button(sideAction,"Reset shell");
        if(page<14)g.text(664,90,learn!=-1||page==6?message:page==3?"PLAYER   /   All bells    -    Repeat Q to compare":page==5?"GROOVE   /   Two bars in 4/4":bells[int(values()[6])].tone,teal);
        for(int j=0;j<7;j++){
            int y=row(j).y+19;char s[80];
            if(page==6){
                const char* actions[]={"Slot  %d   >","Save kit%d.txt","Load kit%d.txt","Import fit%d.txt   /   Shared measurement","Use factory modes on this bell","Factory salsa kit","Reset all bells"};
                snprintf(s,sizeof s,actions[j],slot);g.button(rowButton(j),s);continue;
            }
            int i=id(j);auto k=spec(i);float v=a[i];
            if(discrete(i)){
                const char* options[]={"Off","On","Off","Off","Off"};
                const char* wood[]={"Wood","Rubber","Nylon","Felt"};
                const char* clocks[]={"Stopped","Internal","Host"};
                const char* choice=i==gestureId(bell,openingCurve)?curveNames[int(v)]:
                    i==gestureId(bell,stickZone)?zoneNames[int(v)]:i==gestureId(bell,gestureCCs)?options[int(v)]:
                    i==part(bell,mountId)&&v==0?(bells[int(values()[6])].handheld?"Handheld (profile)":"Clamped (profile)"):i==160?sectionNames[int(v)+(v>4?3:0)]:i==162?clocks[int(v)]:
                    fieldOf(i)==18?wood[int(v)]:fieldOf(i)==23?materials[materialOf(values())].name:
                    slotOf(i)>=0?options[int(v)]:studioOption(partAlias(i),int(v));
                snprintf(s,sizeof s,"%s     /     %s%s    >",k.name,choice,fieldOf(i)==23&&!v?" (profile)":"");
                auto r=rowButton(j);r.w-=76;
                g.button(r,s,i==162&&v);
                input.badge(g,choiceCC(j),i,controller(i));continue;
            }
            int field=fieldOf(i);
            const auto& shell=bells[int(values()[6])];
            bool estimated=shell.handheld||shell.bank;
            const char* name=page==1&&field==24?(values()[6]==3||estimated?"Thickness (est.)":"Thickness"):
                page==1&&field==28?(estimated?"Depth (est.)":"Mouth depth"):
                page==1&&field==29&&estimated?"Width (est.)":k.name;
            auto hint=context(i);
            g.text(672,y+(hint?0:10),name,paper,bold);
            if(hint)g.text(672,y+19,hint,sand);
            int var=variationFor(bell,i);
            auto dial=var>=0?pm::ui::pairedRow(row(j),false):rowDial(row(j));
            dial.paint(g,input,i,v,k.low,k.high,units(i),controller(i));
            if(var>=0)pm::ui::pairedRow(row(j),true).paint(g,input,var,a[var],0,100,{"%"},controller(var));
        }
    }
};
