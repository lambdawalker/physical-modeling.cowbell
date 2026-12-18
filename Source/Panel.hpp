// SPDX-License-Identifier: MIT
#pragma once
#include "EditorLayout.hpp"

struct Workshop {
    bool modeHover=false,rack=true,picking=false;
    static constexpr int pickerRows=(bellCount+2)/3, pickerWidth=356, pickerHeight=464/pickerRows;
    foundry::Pose group[maxSlots];
    foundry::Contact contacts[maxSlots]{};
    foundry::Mesh picker;
    foundry::Pick pointer;
    int crossX=0,crossY=0,tapVelocity=112;
    bool pickerReady=false,velocityDrag=false;
    foundry::Pick pick(const foundry::Pose& camera,int x,int y){
        if(picking||!ui::stage.contains(x,y))return {};
        if(!pickerReady){picker.prepare(camera,true);pickerReady=true;}
        return picker.pick(x-ui::stage.cx(),ui::stage.cy()-y);
    }
    bool aim(const foundry::Pose& camera,int x,int y,bool enabled){
        auto previous=pointer;
        pointer=enabled?pick(camera,x,y):foundry::Pick{};
        crossX=x;crossY=y;
        return pointer.point.face||previous.point.face;
    }
    void setVelocity(int x){tapVelocity=1+int(std::lround(126*ui::velocityTrack.fraction(x)));}
    bool stageControl(foundry::Pose& camera,int x,int y){
        if(picking)return false;
        pointer={};
        if(ui::velocityArea.contains(x,y)){velocityDrag=true;setVelocity(x);return true;}
        if(ui::focus.contains(x,y)&&!rack)camera.resetView();
        bool side=ui::sideView.contains(x,y);
        if(!side&&!ui::frontView.contains(x,y))return false;
        rack=false;
        camera.yaw=side?1.57079633f:0.f;camera.pitch=-.12f;camera.zoom=1.17f;
        return true;
    }
    foundry::SurfaceStrike tap(foundry::Pick hit,bool muted){
        if(rack){bell=hit.item/5;clampSelection();}
        int art=hit.item%5;
        if(muted)art=art==0?3:1;
        return {5*bell+art,tapVelocity,hit.point};
    }
    using Time=std::chrono::steady_clock;
    Time::time_point hits[maxSlots]{};
    static constexpr const char* letters="QWERTYUIOPASDFGHJKLZXCVBNM";
    static constexpr const char* strokes[]={"Open mouth","Muted body","Open body","Muted mouth","Choke"};
    static constexpr const char* instruments[]={"Bell 1","Bell 2","Bell 3","Bell 4","Bell 5","Bell 6","Bell 7","Bell 8","Bell 9","Bell 10","Bell 11","Bell 12","Bell 13"};
    // Ten bell groups and the six phrase notes fill the full-width keyboard.
    // Larger racks extend to the right without shrinking the playing surface.
    struct Piano {
        struct Key { ui::Rect rect; bool black; };
        Key keys[phraseBase+6];
        static constexpr int unit=33,halfSharp=8;
        int count,limit,offset;
        static int action(int j){return j<6?phraseBase+j:j-6;}
        Piano(int bells,int height,int scroll=0){
            count=6+std::min(int(phraseBase),std::max(50,(bells+1)*5));
            constexpr bool sharp[]={false,true,false,true,false,false,true,false,true,false,true,false};
            auto black=[&](int j){return sharp[(54+j)%12];};
            int whites=0;
            for(int j=0;j<count;j++)if(!black(j))whites++;
            int width=whites*unit+halfSharp+(black(count-1)?halfSharp:0);
            limit=std::max(0,width-ui::keys.w);
            offset=std::clamp(scroll,0,limit);
            if(limit)height=std::min(height,ui::keys.h-18);
            int start=ui::keys.x-offset,cursor=start+halfSharp;
            for(int j=0;j<count;j++){
                bool raised=black(j);
                int x=raised?cursor-halfSharp:cursor;
                int right=cursor+(raised?halfSharp:unit);
                // Fill the space below a sharp at either end of the range.
                if(j==1)x=start;
                if(j==count-2&&black(count-1))right=start+width;
                keys[j]={{x,ui::keys.y,right-x,raised?height*62/100:height},raised};
                if(!raised)cursor+=unit;
            }
        }
        ui::Rect thumb()const{
            auto rail=ui::keyboardScroll;
            int w=rail.w*rail.w/(rail.w+limit);
            return {rail.x+(limit?offset*(rail.w-w)/limit:0),rail.y,w,rail.h};
        }
    };
    int pianoOffset=0,grabX=0,grabY=0,grabOffset=0;
    enum PianoDrag {idle,pressed,panning,scrollbar} pianoDrag=idle;
    Piano keyboardLayout()const{return Piano(slots(a),keyHeight,pianoOffset);}
    void revealBell(){
        auto layout=keyboardLayout();
        int first=6+5*bell;
        auto left=layout.keys[first].rect,right=layout.keys[first+4].rect;
        pianoOffset=layout.offset+std::min(0,left.x-ui::keys.x)
                    +std::max(0,right.x+right.w-ui::keys.x-ui::keys.w);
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
    int pianoAt(int x,int y)const{
        if(!ui::keys.contains(x,y))return -1;
        auto piano=keyboardLayout();
        for(bool black:{true,false})for(int j=0;j<piano.count;j++){
            auto k=piano.keys[j];
            if(k.black==black&&k.rect.contains(x,y))return Piano::action(j);
        }
        return -1;
    }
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
            if(point.face==foundry::Contact::front)name=muted?"Front  /  Muted":"Front  /  Open";
            else name=muted?"Side  /  Muted":"Side  /  Open";
        }else if(mode&&lastKey%5!=4)name=gestureNames[mode];
        g.text(ui::caption.x+90,ui::caption.y+21,name,ui::paper,ui::bold);
    }
    void piano(ui::Painter& g)const{
        using namespace ui;
        g.frame(keyboard,well);
        auto now=Time::now();
        auto layout=keyboardLayout();
        if(layout.limit){
            auto r=layout.thumb();
            g.fill({keys.x,r.cy()-3,keys.w,6},surface,3);
            g.fill({r.x,r.cy()-5,r.w,10},0x454849,5);
            for(int i:{-1,0,1})g.fill({r.cx()+5*i-1,r.cy()-3,2,6},teal,1);
        }
        for(bool black:{false,true})for(int j=0;j<layout.count;j++){
            auto k=layout.keys[j];
            if(k.black!=black)continue;
            int n=Piano::action(j);
            bool phrase=n>=phraseBase,unused=!phrase&&n>=slots(a)*5;
            bool lit=phrase?int(a[phraseMeter])==n-phraseBase+1:
                            std::chrono::duration<float>(now-played[n]).count()<.19f;
            bool selected=!phrase&&n/5==bell;
            unsigned accent=selected?amber:teal;
            unsigned face=lit?amber:unused?(black?well:raised):black?well:phrase?teal:0xe6e5e9;
            unsigned color=lit?ink:unused?sand:black?(phrase?paper:accent):ink;
            Rect r=k.rect;
            int right=std::min(keys.x+keys.w,r.x+r.w);
            r.x=std::max(keys.x,r.x);
            r.w=right-r.x;
            if(r.w<=2)continue;
            // The key bed remains playable through the hairline between caps.
            if(!black){r.x+=1;r.w-=2;}
            g.fill(r,unused?edge:lit?0xc98539:!black||selected?accent:0x373638,3);
            g.fill({r.x,r.y,r.w,r.h-(black?1:4)},face,3);
            if(r.w<12)continue;
            int index=phrase?20+n-phraseBase:n-bank()*5;
            if(!unused&&!phrase&&(index<0||index>=20))continue;
            char shortcut[]={unused?'+':letters[index],0};
            g.center({r.x,r.y+r.h-21,r.w,17},shortcut,color,mono);
        }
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
        shape(camera,bell);
        camera.count=slots(a);camera.group=rack?group:nullptr;camera.selected=bell;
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
                q.response(unsigned(v[16]));q.ring(unsigned(v[17]));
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
    float a[total]{};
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
                    gestureId(bell,openingCurve),gestureId(bell,handArea),gestureId(bell,openingVar)},
                {gestureId(bell,edgeDepth),gestureId(bell,lipRadius),gestureId(bell,stickZone),base()+9,
                    gestureId(bell,slideSpeed),gestureId(bell,lipStiffness),gestureId(bell,lipWear)},
                {base()+30,part(bell,flexId),base()+21,part(bell,frictionId),gestureId(bell,pairSensitivity),
                    part(bell,glanceId),gestureId(bell,gestureCCs)}
            };
            return extraRows[page-14][row];
        }
        int k=map[page][row];return k<global?base()+k:k>=extension&&k<standId?part(bell,k-extension):k;
    }
    int at(int x,int y)const{
        if(compact||picking||page==12||page==13||page==6||!ui::side.contains(x,y))return -1;
        if(!page){
            int j=ui::playRow(y);
            if(j<0)return -1;
            return base()+(x>=960?variations[j]:rows[j]);
        }
        for(int j=0;j<7;j++)if(ui::row(j).contains(x,y))return id(j);
        return -1;
    }
    // Extend the common ruler for outlying shells so every profile can
    // reach both ends of its original automation range.
    struct Ruler {
        double low,high,unit;
        int pixel(double v)const{return ui::wideTrack.pixel((v*unit-low)/(high-low));}
    };
    Ruler ruler(int i){
        auto k=spec(i);
        if(page==1){
            auto ref=bells[int(values()[6])].size;
            auto range=[&](double low,double high,double unit)->Ruler{
                return {std::min(low,unit*k.low),std::max(high,unit*k.high),unit};
            };
            switch(fieldOf(i)){
            case 24:return range(.6,3.8,ref.wall);
            case 27:return range(95,281,ref.length/100);
            case 28:return range(38,115,ref.depth/100);
            case 29:return range(66,203,ref.width/100);
            }
        }
        return {k.low,k.high,1};
    }
    float slider(int i,int x){
        if(!page){
            int field=fieldOf(i);
            auto span=(field==7||field>=10)?ui::variationTrack:ui::valueTrack;
            auto k=spec(i);
            return clean(i,k.low+span.fraction(x)*(k.high-k.low));
        }
        auto r=ruler(i);return clean(i,(r.low+ui::wideTrack.fraction(x)*(r.high-r.low))/r.unit);
    }
    void shape(foundry::Pose& p,int b){
        p.target=contacts[b];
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
            p.lip*=p.target.lipOverlap(size.length,v[20],a[gestureId(b,lipRadius)],p.angle);
        }else if(mode==OriginalHit||mode==HandBloom)p.lip=0;
        else if(mode==AutomaticEdge)p.lip*=std::clamp(1.3f-1.7f*p.position,0.f,1.f);
        p.slide=p.lip*(!p.target.face&&mode==GlancingEdge?1.f:.005f*a[gestureId(b,slideSpeed)]);
        p.bloom=hasBloom(mode);
        p.micDistance=v[32];p.micAngle=v[33];
        p.heat=unsigned(v[39]);p.hand=v[30];p.wear=v[26];p.scuff=v[22];
        int profile=int(v[6]);
        bool fit=v[36]&&a[cal+1];
        int main=cal;
        for(int i=cal+4;i<204;i+=4)if(a[i+1]>a[main+1])main=i;
        p.pitchRatio=(fit?a[main]:bells[profile].hz)/540.*
            shellPitch(v,0);
        p.decayRatio=materials[p.metal].life*(fit?a[main+2]:bells[profile].seconds)/(.65*(1+v[26]*.012));
    }
    template<class Write>void library(int row,Write write){
        if(row==0){slot=slot%8+1;return;}
        if(row==5||row==6){
            clearRecall();
            for(int i=0;i<total;i++)if(!meter(i))write(i,spec(i).start);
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
            fprintf(f,"340\n");
            for(int i=0;i<total;i++)fprintf(f,"%.9g\n",meter(i)?0.:a[i]);
            message=fclose(f)?"Save failed":"Kit saved";return;
        }
        float data[total];int version=0;
        bool ok=fscanf(f,"%d",&version)==1&&(fit?version==221:version==220||version==222||version==223||version==300||version==310||version==340);
        int end=version==340?total:version==310?extraBands:version==300?cpuMeter:version>=222?phraseMeter:legacyMap;
        for(int i=start;ok&&i<end;i++){
            auto k=spec(i);
            ok=fscanf(f,"%f",data+i)==1&&std::isfinite(data[i])&&data[i]>=k.low&&data[i]<=k.high;
        }
        fclose(f);
        if(!ok){message="Invalid file";return;}
        for(int i=start;i<end;i++)if(!meter(i))write(i,data[i]);
        if(!fit)clearRecall();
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
        int n=pianoAt(x,y);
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
        if(ui::keyboardScroll.contains(x,y)){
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
        auto layout=keyboardLayout();
        if(pianoDrag==scrollbar&&layout.limit)
            dx=-int(std::lround(double(dx)*layout.limit/(ui::keyboardScroll.w-layout.thumb().w)));
        if(pianoDrag!=pressed)pianoOffset=std::clamp(grabOffset-dx,0,layout.limit);
        return true;
    }
    template<class Write>int endPianoDrag(int x,int y,Write write){
        movePiano(x);
        bool tap=pianoDrag==pressed&&ui::keys.contains(x,y)&&std::abs(y-grabY)<6;
        pianoDrag=idle;
        return tap?pressPiano(grabX,grabY,write):-1;
    }
    bool scrollPiano(int x,int y,double steps){
        if(!ui::keyboard.contains(x,y)||picking)return false;
        auto layout=keyboardLayout();
        if(!layout.limit)return false;
        pianoOffset=std::clamp(layout.offset-int(std::lround(steps*Piano::unit*2)),0,layout.limit);
        return true;
    }
    // A switch writes the existing automatable amount. Only its recall
    // value is local to this editor, independent for each bell and row.
    float recall[maxSlots][7]{};
    int beforeBloom[maxSlots]{};
    void clearRecall(){
        for(auto& bank:recall)std::fill_n(bank,7,0.f);
        std::fill_n(beforeBloom,maxSlots,0);
    }
    template<class Write>bool click(int x,int y,bool threeD,Write write,bool reverse=false){
        if(picking){
            picking=false;
            for(int i=0;i<bellCount;i++)if(choice(i).contains(x,y))write(base()+6,bellOrder[i]);
            return true;
        }
        for(int j=0;j<3;j++)if(ui::gestureTab(j).contains(x,y)){
            compact=false;page=page==14+j?0:14+j;return true;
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
        for(int b=0;b<maxSlots;b++)if(ui::slot(b).contains(x,y)){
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
            bool more=page>=7&&page<14;page=j==7?(more?0:7):j+(more?7:0);return true;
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
            int j=ui::playRow(y);
            if(ui::variationSwitch(j).inset(-3).contains(x,y)){
                auto& saved=recall[bell][j];
                if(a[i]>0){saved=a[i];write(i,0);}
                else write(i,saved>0?saved:35.f);
                return true;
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
    int gestureController(int field)const{
        int cc=a[gestureId(bell,gestureCCs)]?gestureCCNumber(field):-1;
        for(int i=mapStart;i<cpuMeter;i++){
            int code=int(a[i]);
            if(learnTarget(code)==gestureId(bell,field))return code%128;
            if(code%128==cc)cc=-1;
        }
        return cc;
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
            if(i==base()+8)return "CC 1";
            if(i==base()+9)return "CC 21";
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
        g.fill({0,0,Canvas::width,Canvas::height},ui::background);
        g.fill({0,0,Canvas::width,58},surface);
        g.fill({0,57,Canvas::width,1},edge);
        g.fill({0,574,Canvas::width,226},surface);
        g.fill({0,574,Canvas::width,1},edge);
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
        g.text(16,34,"FOUNDRY",paper,title);
        g.frame(profile,well,8);
        const char* name=bells[int(a[base()+6])].name;
        g.center(profileName,name,paper,g.measure(name,smallBold)>profileName.w?regular:smallBold);
        for(int sign:{-1,1}){
            int x=profile.cx()+sign*87;
            for(int dy:{-3,3})g.line(x,profile.cy(),x-3*sign,profile.cy()+dy,amber,2);
        }
        g.button(minusBell,"-");g.button(plusBell,"+");
        constexpr const char* actions[]={"Hand Bloom","Edge","Contact"};
        for(int j=0;j<3;j++)g.button(gestureTab(j),actions[j],page==14+j);
        int mode=int(a[gestureId(bell)]);
        if(hasBloom(mode))g.fill({411,46,76,2},amber);
        if(!contacts[bell].face&&mode!=OriginalHit&&mode!=HandBloom)g.fill({510,46,51,2},amber);
        for(int b=0;b<maxSlots;b++){
            auto r=ui::slot(b);
            bool on=bell==b,inKit=b<slots(a);
            g.frame(r,on?teal:inKit?raised:surface,5,on?teal:edge);
            g.center(r,instruments[b]+5,on?ink:inKit?paper:sand,mono);
        }
    }
    void toolbar(ui::Painter& g,const foundry::Pose& pose,bool threeD)const{
        using namespace ui;
        g.frame({28,86,threeD?121:82,39},surface,7);
        g.fill(model,threeD?amber:raised,4);
        g.fill(vibration,pose.vibrate?0xf5a412:raised,4);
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
            g.button(frontView,"Front",!rack&&std::abs(pose.yaw)<.01f);
            g.button(sideView,"Side",!rack&&std::abs(pose.yaw-1.57079633f)<.01f);
            char force[16];snprintf(force,sizeof force,"VEL %3d",tapVelocity);
            g.text(282,110,force,amber,mono);
            int thumb=velocityTrack.pixel((tapVelocity-1)/126.);
            g.fill({velocityTrack.left,103,velocityTrack.right-velocityTrack.left,4},edge,2);
            g.fill({velocityTrack.left,103,thumb-velocityTrack.left,4},amber,2);
            g.fill({thumb-5,100,10,10},amber,5);
            if(pointer.point.face){
                for(int d:{-1,1}){
                    g.line(crossX+3*d,crossY,crossX+9*d,crossY,teal,2);
                    g.line(crossX,crossY+3*d,crossX,crossY+9*d,teal,2);
                }
            }
            if(modeHover)g.text(160,131,styles[view],teal,regular);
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
        auto point=pointer.point.face?pointer.point:contacts[bell];
        if(threeD&&point.face){
            int slot=rack&&pointer.point.face?pointer.item/5:bell;
            char info[48];
            snprintf(info,sizeof info,"%s %d  %s  X %03d  Y %03d",pointer.point.face?"AIM":"HIT",
                     slot+1,point.face==foundry::Contact::front?"FRONT":"SIDE",point.x,point.y);
            g.text(28,543,info,pointer.point.face?teal:amber,mono);
            g.text(274,543,"Drag to rotate  /  Right-click to mute",sand);
        }else g.text(28,543,threeD?"Click a face  /  Drag to rotate  /  Scroll to zoom  /  Right-click to mute":"Click to play  /  Right-click to mute",sand);
        char status[24];
        snprintf(status,sizeof status,"BELL %d %s",bell+1,a[base()+35]?"MUTED":"ACTIVE");
        g.right(632,543,status,a[base()+35]?amber:teal);
    }
    void playPanel(ui::Painter& g,const foundry::Pose& pose,bool active)const{
        using namespace ui;
        g.text(664,89,"PARAMETER",sand);
        char s[48];
        snprintf(s,sizeof s,"MIDI CH %d",bell+1);
        Rect channel{752,73,88,24};
        g.frame(channel,raised,4);g.center(channel,s,teal,mono);
        g.right(1100,89,"VARIATION",teal,regular);
        g.frame({660,108,444,117},surface,12);
        g.text(672,131,"TONE & BODY",sand);
        g.frame({660,236,444,195},surface,12);
        g.text(672,259,"STRIKE & MALLET",sand);
        g.frame({660,442,444,52},surface,12);
        for(int j=0;j<7;j++){
            int i=rows[j],y=playY[j];
            const auto& k=controls[i];
            float value=a[base()+i],amount=a[base()+variations[j]];
            auto pos=[&](float f){return valueTrack.pixel((f-k.low)/(k.high-k.low));};
            g.text(672,y-11,k.name,paper,bold);
            for(auto mapping:performanceCCs)if(mapping.field==i){
                snprintf(s,sizeof s,"CC %d",mapping.number);
                Rect tag{679+g.measure(k.name,bold),y-24,g.measure(s,mono)+10,18};
                g.fill(tag,raised,3);g.center(tag,s,teal,mono);
            }
            double shown=i==0?value*pose.pitchRatio:i==1?value*pose.decayRatio:value;
            snprintf(s,sizeof s,i==1?"%.2f %s":i==4?"%.1f %s":"%.0f %s",shown,k.unit);
            g.right(948,y-11,s,amber);
            g.track(valueTrack,y,pos(value),amber);
            g.fill({960,y-24,1,29},edge);
            bool on=amount>0;
            auto toggle=variationSwitch(j);
            g.fill(toggle,on?teal:0x393837,6);
            g.fill({toggle.x+(on?18:2),toggle.y+2,8,8},on?ink:sand,4);
            snprintf(s,sizeof s,"%.0f %%",amount);
            g.right(1092,y-12,s,on?teal:sand);
            g.track(variationTrack,y,variationTrack.pixel(amount/100.),on?teal:0x32776d);
            if(active&&on){
                float actual=i==0?pose.hz:i==1?pose.decay:i==2?pose.hardness*100:
                             i==3?pose.position*100:i==9?pose.angle*57.29578f:
                             i==8?pose.grip*100:value+pose.level;
                g.fill({pos(actual)-2,y+6,5,3},teal,1);
            }
        }
    }
    void draw(ui::Painter& g,foundry::Pose& pose,bool active,bool threeD){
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
                int cc=gestureController(gestureMode);
                char text[64];
                if(cc>=0)snprintf(text,sizeof text,"Classic gesture   /   CC %d",cc);
                else snprintf(text,sizeof text,"Classic gesture");
                g.text(664,90,learn!=-1?message:text,teal);
                snprintf(text,sizeof text,"<   %s   >",gestureNames[mode]);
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
            int cc=i>=gestureStart?gestureController(gestureField(i)):-1;
            if(discrete(i)){
                const char* options[]={"Off","On","Off","Off","Off"};
                const char* wood[]={"Wood","Rubber","Nylon","Felt"};
                const char* clocks[]={"Stopped","Internal","Host"};
                const char* choice=i==gestureId(bell,openingCurve)?curveNames[int(v)]:
                    i==gestureId(bell,stickZone)?zoneNames[int(v)]:i==gestureId(bell,gestureCCs)?options[int(v)]:
                    i==part(bell,mountId)&&v==0?(bells[int(values()[6])].handheld?"Handheld (profile)":"Clamped (profile)"):i==160?sectionNames[int(v)+(v>4?3:0)]:i==162?clocks[int(v)]:
                    fieldOf(i)==18?wood[int(v)]:fieldOf(i)==23?materials[materialOf(values())].name:
                    slotOf(i)>=0?options[int(v)]:studioOption(partAlias(i),int(v));
                if(cc>=0)snprintf(s,sizeof s,"%s   CC %d     /     %s    >",k.name,cc,choice);
                else snprintf(s,sizeof s,"%s     /     %s%s    >",k.name,choice,fieldOf(i)==23&&!v?" (profile)":"");
                g.button(rowButton(j),s,i==162&&v);continue;
            }
            int field=fieldOf(i);
            const auto& shell=bells[int(values()[6])];
            bool estimated=shell.handheld||shell.bank;
            const char* name=page==1&&field==24?(values()[6]==3||estimated?"Thickness (est.)":"Thickness"):
                page==1&&field==28?(estimated?"Depth (est.)":"Mouth depth"):
                page==1&&field==29&&estimated?"Width (est.)":k.name;
            g.text(672,y,name,paper,bold);
            if(cc>=0){
                snprintf(s,sizeof s,"CC %d",cc);
                g.text(852,y,s,teal);
            }else if(auto hint=context(i))g.text(852,y,hint,teal);
            snprintf(s,sizeof s,k.high<=2||i==part(bell,delayId)||i==gestureId(bell,lipRadius)?"%.2f %s":"%.0f %s",v,k.unit);
            if(page==1){
                auto size=shellSize(values());
                if(field==24)snprintf(s,sizeof s,"%.2f mm",size.wall);
                if(field>=27)snprintf(s,sizeof s,"%.1f mm",field==27?size.length:field==28?size.depth:size.width);
            }
            g.right(1092,y,s,amber);
            auto r=ruler(i);
            int lo=r.pixel(k.low),hi=r.pixel(k.high);
            g.track(wideTrack,y+17,r.pixel(v),amber);
            if(lo>wideTrack.left)g.fill({wideTrack.left-6,y+14,lo-wideTrack.left,6},edge,3);
            if(hi<wideTrack.right)g.fill({hi+6,y+14,wideTrack.right-hi,6},edge,3);
        }
    }
};
