#pragma once
// Shared logical canvas, controls and pointer mapping for the two hosts.
struct Canvas {
    int w,h;
    double scale()const{return std::min(w/960.,h/580.);}
    int x()const{return (w-int(960*scale()))/2;}
    int y()const{return (h-int(580*scale()))/2;}
    int localX(double px)const{return int((px-x())/scale());}
    int localY(double py)const{return int((py-y())/scale());}
};
template<class Read,class Box,class Label>
void panel(Read read,Box box,Label label,const foundry::Pose& pose,int profile,bool active,int channel){
    constexpr unsigned teal=0x70dbca,amber=0xffab62,cream=0xf7ebd9;
    label(555,76,"PARAMETER",0xaca9a5,false);
    char channelText[20];snprintf(channelText,sizeof channelText,"MIDI CH %d",channel);
    label(705,76,channelText,teal,false);
    label(819,76,"VARIATION",teal,false);
    box(798,67,1,327,0x383a40);
    for(int row=0;row<7;row++){
        int i=rows[row],v=variations[row],y=103+row*46;
        const auto& k=controls[i];
        float value=read(i),amount=read(v);
        auto dx=[&](float f){return int(222*std::clamp((f-k.low)/(k.high-k.low),0.f,1.f));};
        char s[40];
        snprintf(s,sizeof s,i==1?"%.2f %s":i==4?"%.1f %s":"%.0f %s",i==0?value*pose.pitchRatio:i==1?value*pose.decayRatio:displayed(i,value,profile),k.unit);
        label(555,y,k.name,cream,true);label((i==3||i==9||i==8)?741:705,y,s,amber,false);
        for(auto mapping:performanceCCs)if(mapping.field==i){
            snprintf(s,sizeof s,"CC %d",mapping.number);
            label(692,y,s,teal,false);
        }
        snprintf(s,sizeof s,"%.0f %%",amount);label(819,y,s,teal,false);
        auto track=[&](int x,int w,int pos,unsigned color){
            box(x,y+15,w,3,0x46494d);box(x,y+15,pos,3,color);
            box(x+pos-3,y+10,6,13,color);
        };
        track(555,222,dx(value),amber);
        track(819,117,int(1.17f*amount+.5f),teal);
        if(active&&amount>0){
            float actual=i==0?pose.hz:i==1?pose.decay:i==2?pose.hardness*100:
                         i==3?pose.position*100:i==9?pose.angle*57.29578f:
                         i==8?pose.grip*100:value+pose.level;
            box(553+dx(actual),y+6,5,4,teal);
        }
    }
}

// Shared viewport buttons, in logical canvas coordinates.
struct ViewButton {
    int x;
    bool contains(int px,int py)const{return px>=x&&px<x+40&&py>=62&&py<96;}
    template<class Box>void paint(Box box,bool on,bool cube)const{
        unsigned bg=on?0xffab62:0x40444b,fg=on?0x17181b:0xe3e4e6;
        box(x,65,40,28,bg);
        box(x+1,63,38,2,bg);box(x+1,93,38,2,bg);
        box(x+3,62,34,1,bg);box(x+3,95,34,1,bg);
        auto bar=[&](int u,int half){box(x+u-1,79-half,2,2*half,fg);};
        if(cube){
            for(int i=0;i<10;i++){
                int dy=i/2;
                for(int u:{19-i,20+i}){
                    box(x+u,68+dy,1,2,fg);
                    box(x+u,78-dy,1,2,fg);
                    box(x+u,88-dy,1,2,fg);
                }
            }
            for(int u:{10,28})box(x+u,73,2,12,fg);
            box(x+19,79,2,10,fg);
        }else{
            constexpr int heights[]={3,7,4,11,6,8,3};
            for(int i=0;i<7;i++)bar(8+4*i,heights[i]);
        }
    }
};
constexpr ViewButton modelButton{18},vibrationButton{64},modeButton{110};

template<class Box>void paintMode(Box box,int mode){
    constexpr unsigned ink=0x70dbca,bg=0x303238;
    int x=modeButton.x;
    box(x,65,40,28,bg);
    box(x+1,63,38,32,bg);box(x+3,62,34,34,bg);
    // Draw horizontal spans so the two editors use the same glyphs.
    for(int y=-12;y<=12;y++){
        int start=-13;
        for(int u=-13;u<=14;u++){
            int r=u*u+y*y,a=std::abs(u),b=std::abs(y);
            bool lit=false;
            switch(mode){
            case 0:{
                int lid=u*u+(b+7)*(b+7);
                lit=r<=14||(b<=8&&lid>=169&&lid<=225);
                break;
            }
            case 1:
                lit=r<=10||(r>=32&&r<=144&&(a<=1||b<=1||std::abs(a-b)<=1));
                break;
            case 2:
                lit=r<=5||(r>=25&&r<=45)||(r>=100&&r<=144);
                break;
            case 3:
                lit=(r>=90&&r<=125)||(u>=-1&&u<=0&&y>=-7&&y<=0)
                    ||(u>=0&&u<=5&&std::abs(2*y-u)<=2);
                break;
            }
            if(!lit){
                if(start<u)box(x+20+start,79+y,u-start,1,ink);
                start=u+1;
            }
        }
    }
}

struct Workshop {
    bool modeHover=false,rack=true,picking=false;
    static constexpr int pickerRows=(bellCount+2)/3, pickerWidth=308, pickerHeight=350/pickerRows;
    foundry::Pose group[maxSlots];
    using Time=std::chrono::steady_clock;
    Time::time_point hits[maxSlots]{};
    static constexpr const char* letters="QWERTYUIOPASDFGHJKLZXCVBNM";
    static constexpr const char* strokes[]={"Open mouth","Muted body","Open body","Muted mouth","Choke"};
    static constexpr const char* instruments[]={"Bell 1","Bell 2","Bell 3","Bell 4","Bell 5","Bell 6","Bell 7","Bell 8","Bell 9","Bell 10","Bell 11","Bell 12","Bell 13"};
    // Generate both painting and hit testing from one chromatic layout.
    struct Key {int x,width;bool black;};
    Key pianoKey(int n)const{
        constexpr int white=18,black=12;
        constexpr bool sharp[]={false,true,false,true,false,false,true,false,true,false,true,false};
        int first=54;
        n=n>=phraseBase?n-phraseBase:n+6;
        int x=193;
        for(int j=0;j<n;j++)if(!sharp[(first+j)%12])x+=white;
        if(sharp[(first+n)%12])return {x-black/2,black,true};
        return {x,white,false};
    }
    int bank()const{return bell/4*4;}
    void clampSelection(){
        bell=std::min(bell,slots(a)-1);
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
        if(y<450||y>=568)return -1;
        for(int i=0;i<6;i++)if(x>=padX(i)&&x<padX(i)+76&&y>=padY(i)&&y<padY(i)+34)return phraseBase+i;
        for(bool black:{true,false})for(int i=0;i<phraseBase+6;i++){
            auto key=pianoKey(i);
            if(y<450+keyHeight&&key.black==black&&(!black||y<450+keyHeight*61/100)&&x>=key.x&&x<key.x+key.width)return i;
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
    static constexpr int captionY=344;
    template<class Box,class Label>void caption(Box box,Label label){
        box(145,captionY,240,32,0x151719);
        box(145,captionY,3,32,0xffab62);
        label(158,captionY+21,instruments[lastKey/5],0x70dbca,false);
        label(241,captionY+21,strokes[lastKey%5],0xffedd7,true);
    }
    static int padX(int i){return 18+(i&1)*80;}
    static int padY(int i){return 451+(i/2)*41;}
    template<class Box,class Label>void piano(Box box,Label label){
        auto now=Time::now();
        auto key=[&](int n,int x,int w,bool black){
            if(n>=phraseBase){
                int i=n-phraseBase,h=black?keyHeight*61/100:keyHeight;
                bool on=int(a[phraseMeter])==i+1;
                box(x,450,w,h,0x141518);
                box(x+1,450,w-2,h-3,on?0xffab62:black?0x193f40:0x99d6ca);
                char shortcut[]={letters[20+i],0};
                label(x+(black?1:4),450+h-14,shortcut,black&&!on?0xffffff:0x142326,false);
                return;
            }
            if(n>=slots(a)*5){
                int h=black?keyHeight*61/100:keyHeight;
                box(x,450,w,h,0x141518);
                box(x+1,450,w-2,h-3,black?0x1e2024:0x36383e);
                if(n%5==0)label(x+2,450+h-12,"+",0x878c94,false);
                return;
            }
            bool lit=std::chrono::duration<float>(now-played[n]).count()<.19f;
            unsigned face=lit?0xffab62:black?0x292c32:0xeee9de;
            unsigned ink=lit||!black?0x202327:0xfff4de;
            int h=black?keyHeight*61/100:keyHeight;
            box(x,450,w,h,black?0x0b0c0e:0x222428);
            box(x+1,450,w-2,h-2,lit?0xb46731:black?0x111215:0xafa99e);
            box(x+1,450,w-2,h-(lit?3:7),face);
            if(!lit)box(x+2,451,w-4,2,black?0x424750:0xfffcf4);
            box(x+1,450+h-9,w-2,4,n/5==bell?0xffab62:(n/5)%2?0x419793:0x596987);
            int k=n-bank()*5;
            if(k<0||k>=20)return;
            char s[]={letters[k],0};
            label(x+(black?1:4),450+h-14,s,ink,false);
        };
        for(int i=0;i<6;i++){
            int x=padX(i),y=padY(i);bool on=int(a[phraseMeter])==i+1;
            box(x,y,76,34,on?0x70dbca:0x2b2e33);
            char keyName[]={letters[i+20],0},info[24];
            snprintf(info,sizeof info,"%s %s",i<2?"C":i<4?"M":"D",i&1?"3-2":"2-3");
            label(x+4,y+22,keyName,on?0x17181b:0xffab62,true);
            label(x+23,y+22,info,on?0x17181b:0xf7ebd9,false);
        }
        for(bool black:{false,true})for(int i=0;i<phraseBase+6;i++){
            auto k=pianoKey(i);
            if(k.black==black)key(i,k.x,k.width,k.black);
        }
    }
    void strike(int b,unsigned code){
        if(recording&&code)take.push_back({std::chrono::duration<double,std::milli>(Time::now()-takeStart).count(),5*b+int((code>>7)&7),int(code&127)});
        hits[b]=Time::now();announce(5*b+((code>>7)&7));
    }
    bool moving()const{
        if(!rack)return false;
        auto now=Time::now();
        for(auto t:hits)if(std::chrono::duration<float>(now-t).count()<(view==3?2.6f:.85f))return true;
        return false;
    }
    void scene(foundry::Pose& camera){
        shape(camera,bell);
        camera.count=slots(a);camera.group=rack?group:nullptr;camera.selected=bell;
        if(!rack)return;
        auto now=Time::now();
        for(int b=0;b<slots(a);b++){
            auto& q=group[b];q=camera;q.group=nullptr;
            if(b==bell)continue;
            shape(q,b);
            auto v=a+baseFor(b);
            unsigned code=unsigned(v[5]);int art=(code>>7)&7;
            float t=std::chrono::duration<float>(now-hits[b]).count();
            q.striker=code&&art!=4&&t<(view==3?1.3f:.40f);
            q.position=v[3]*.01f;q.grip=v[8]*.01f;q.body=art==1||art==2;
            q.hit=q.wavePower=q.vibration=q.flash=0;
            if(code&&t<(view==3?2.6f:.85f)){
                q.contact(code);q.response(unsigned(v[16]));q.ring(unsigned(v[17]));
                foundry::swing(q,t,(code&127)/127.f,art==1||art==3,art==4);
            }
        }
    }
    bool hover(int x,int y){
        bool was=modeHover;modeHover=modeButton.contains(x,y);return was!=modeHover;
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
        int k=map[page][row];return k<global?base()+k:k>=extension&&k<standId?part(bell,k-extension):k;
    }
    int at(int x,int y)const{
        if(compact||page>=12||page==6||x<542||x>950||y<84||y>=406)return -1;
        return page?id((y-84)/46):base()+controlAt(x,y);
    }
    // Extend the common ruler for outlying shells so every profile can
    // reach both ends of its original automation range.
    struct Ruler {
        double low,high,unit;
        int pixel(double v)const{return std::clamp(int(380*(v*unit-low)/(high-low)+.5),0,380);}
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
        if(!page)return sliderValue(i-base(),x);
        auto r=ruler(i);return clean(i,(r.low+std::clamp((x-555)/380.,0.,1.)*(r.high-r.low))/r.unit);
    }
    void shape(foundry::Pose& p,int b){
        auto v=a+baseFor(b);auto size=shellSize(v);p.mode=view;p.layout=int(a[layoutId]);p.standType=int(a[standId]);p.exploded=exploded;
        auto e=a+part(b);p.mount=mountFor(int(v[6]),e);p.dent=e[dentId]*.01f;p.asym=e[asymId]*.01f;p.mic=int(e[micId]);
        // One model unit represents 95 mm. Ring 11 is the outer lip.
        p.length=size.length/(1.99*95);
        p.width=(size.width+2*size.wall)/(1.70*95);
        p.depth=(size.depth+2*size.wall)/(.89*95);
        p.metal=materialOf(v);p.diameter=v[20]/20;p.stick=int(v[18]);p.thickness=size.wall;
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
            fprintf(f,"310\n");
            for(int i=0;i<extraBands;i++)fprintf(f,"%.9g\n",meter(i)?0.:a[i]);
            message=fclose(f)?"Save failed":"Kit saved";return;
        }
        float data[total];int version=0;
        bool ok=fscanf(f,"%d",&version)==1&&(fit?version==221:version==220||version==222||version==223||version==300||version==310);
        int end=version==310?extraBands:version==300?cpuMeter:version>=222?phraseMeter:legacyMap;
        for(int i=start;ok&&i<end;i++){
            auto k=spec(i);
            ok=fscanf(f,"%f",data+i)==1&&std::isfinite(data[i])&&data[i]>=k.low&&data[i]<=k.high;
        }
        fclose(f);
        if(!ok){message="Invalid file";return;}
        for(int i=start;i<end;i++)if(!meter(i))write(i,data[i]);
        if(!fit&&version<300)for(int i=extension;i<cpuMeter;i++)write(i,spec(i).start);
        if(!fit&&version<310)for(int i=slotsId;i<extraBands;i++)if(!meter(i))write(i,spec(i).start);
        clampSelection();
        if(version==222&&!data[legacyMap])write(legacyMap,2);
        if(version==220)write(legacyMap,1);
        if(fit)write(base()+36,1);
        message=fit?"Measured modes loaded":"Kit loaded";
    }
    template<class Write>bool click(int x,int y,bool threeD,Write write){
        if(picking){
            picking=false;
            int col=(x-18)/pickerWidth,row=(y-55)/pickerHeight;
            int profile=col*pickerRows+row;
            if(x>=18&&y>=55&&col<3&&row<pickerRows&&profile<bellCount)
                write(base()+6,bellOrder[profile]);
            return true;
        }
        if(y>=10&&y<44&&x>=187&&x<365){picking=true;return true;}
        if(y>=450){
            int n=pianoAt(x,y);
            if(n>=slots(a)*5&&n<phraseBase)write(slotsId,n/5+1);
            return false;
        }
        if(y>=10&&y<44&&x>=409&&x<941){
            if(x<486){
                int n=std::clamp(slots(a)+(x<447?-1:1),1,int(maxSlots));
                if(n>slots(a))bell=n-1;
                write(slotsId,n);
                if(a[160]!=4&&(int(a[160])>=5?int(a[160])-1:int(a[160]))>=n)write(160,0);
            }else{
                bell=(x-486)/35;
                if(bell>=slots(a))write(slotsId,bell+1);
            }
            clampSelection();return true;
        }
        if(y>=408&&y<444&&x>=18&&x<942){int j=(x-18)*8/924;
            if(compact)compact=false;
            else {page=j==7?(page>=7?0:7):j+(page>=7?7:0);}return true;}
        if(compact&&x>=540&&y>=55&&y<408){if(y<130)compact=false;else if(y>=320)write(162,a[162]?0:1);return true;}
        if(studioClick(x,y,write))return true;
        if(page==5&&x>=803&&x<939&&y>=55&&y<84){
            write(legacyMap,(int(a[legacyMap])+1)%4);return true;
        }
        if(page==1&&x>=803&&x<939&&y>=55&&y<84){
            for(int j=23;j<=29;j++)write(base()+j,controls[j].start);
            return true;
        }
        if(threeD&&x>=280&&x<403&&y>=64&&y<94){rack=!rack;return true;}
        if(threeD&&modeButton.contains(x,y)){view=(view+1)%4;return true;}
        if(x>=542&&x<=950&&y>=84&&y<406){
            int row=(y-84)/46;
            if(page==6){library(row,write);return true;}
            int i=at(x,y);
            if(learn==-2&&i>=0&&!meter(i)){learn=i;message="Move a MIDI controller";return true;}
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
    template<class Box,class Label>void draw(Box box,Label label,foundry::Pose& pose,bool active,bool threeD){
        constexpr unsigned gold=0xffab62,white=0xf7ebd9,teal=0x70dbca;
        piano(box,label);
        constexpr const char* tabs[]={"Play","Shell","Mallet","Player","Mix","Groove","Library","Mount","Metal","Mics","Room","Arrange","Steps","System"};
        constexpr const char* styles[]={"Natural","Impact","Resonance","Slow motion"};
        auto button=[&](int x,int y,int w,const char* s,bool on){
            box(x,y,w,30,on?teal:0x303238);
            label(x+4,y+20,s,on?0x17181b:white,false);
        };
        button(409,12,34," -",false);button(447,12,34," +",false);
        for(int b=0;b<maxSlots;b++){
            int x=486+b*35;
            if(b<slots(a))button(x,12,31,instruments[b]+5,bell==b);
            else {box(x,12,31,30,0x202226);label(x+4,32,instruments[b]+5,0x777c83,false);}
        }
        if(picking){
            box(10,51,938,358,0x17181b);
            for(int i=0;i<bellCount;i++){
                int x=18+i/pickerRows*pickerWidth,y=55+i%pickerRows*pickerHeight;
                int id=bellOrder[i];
                bool selected=int(values()[6])==id;
                box(x,y,pickerWidth-3,pickerHeight-2,selected?teal:0x303238);
                label(x+10,y+19,bells[id].name,selected?0x17181b:white,true);
                if(bells[id].bank)label(x+261,y+19,"NEW",selected?0x17181b:gold,false);
            }
            return;
        }
        int start=page>=7?7:0;
        if(compact)button(18,411,924,"Restore controls",true);
        else for(int j=0;j<8;j++)button(18+(j*924+7)/8,411,111,j==7?(start?"Back":"More"):tabs[j+start],page==j+start&&j<7);
        modelButton.paint(box,threeD,true);
        vibrationButton.paint(box,pose.vibrate,false);
        if(threeD){
            paintMode(box,view);
            button(280,64,123,rack?"Focus bell":"Show kit",false);
            if(modeHover)button(156,64,116,styles[view],false);
        }
        if(compact){
            box(542,55,406,350,0x202226);
            button(555,75,380,"Restore controls",false);
            for(int i=0;i<4&&bank()+i<slots(a);i++){
                label(555,160+40*i,instruments[bank()+i],white,true);
                for(int j=0;j<4;j++)box(665+j*67,146+40*i,(unsigned(a[baseFor(bank()+i)+39])>>(6*j))&63,14,teal);
            }
            button(555,340,380,a[162]?"Stop":"Start",a[162]);return;
        }
        if(page>=12){studioDraw(box,label,button);return;}
        if(!page){panel([&](int i){return values()[i];},box,label,pose,int(values()[6]),active,bell+1);return;}
        if(page==5){
            box(803,56,136,27,0x303238);
            label(813,75,a[legacyMap]==3?"Patterns 54-59":a[legacyMap]==1?"Legacy MIDI 56":a[legacyMap]==0?"Split MIDI 60":"C4  /  MIDI 60",teal,false);
        }
        if(page==1){
            box(803,56,136,27,0x303238);
            label(815,75,"Reset shell",teal,false);
        }
        label(555,76,learn!=-1?message:page==6?message:page==3?"PLAYER   /   All bells    -    Repeat Q to compare":page==5?"GROOVE   /   Two bars in 4/4":bells[int(values()[6])].tone,teal,false);
        for(int j=0;j<7;j++){
            int y=103+j*46;char s[80];
            if(page==6){
                const char* actions[]={"Slot  %d   >","Save kit%d.txt","Load kit%d.txt","Import fit%d.txt   /   Shared measurement","Use factory modes on this bell","Factory salsa kit","Reset all bells"};
                snprintf(s,sizeof s,actions[j],slot);button(555,y-15,380,s,false);continue;
            }
            int i=id(j);auto k=spec(i);float v=a[i];
            if(discrete(i)){
                const char* options[]={"Off","On","Off","Off","Off"};
                const char* wood[]={"Wood","Rubber","Nylon","Felt"};
                const char* clocks[]={"Stopped","Internal","Host"};
                const char* choice=i==part(bell,mountId)&&v==0?(bells[int(values()[6])].handheld?"Handheld (profile)":"Clamped (profile)"):i==160?sectionNames[int(v)+(v>4?3:0)]:i==162?clocks[int(v)]:
                    fieldOf(i)==18?wood[int(v)]:fieldOf(i)==23?materials[materialOf(values())].name:
                    slotOf(i)>=0?options[int(v)]:studioOption(partAlias(i),int(v));
                snprintf(s,sizeof s,"%s     /     %s%s    >",k.name,choice,fieldOf(i)==23&&!v?" (profile)":"");
                button(555,y-15,380,s,i==162&&v);continue;
            }
            int field=fieldOf(i);
            const auto& shell=bells[int(values()[6])];
            bool estimated=shell.handheld||shell.bank;
            const char* name=page==1&&field==24?(values()[6]==3||estimated?"Thickness (est.)":"Thickness"):
                page==1&&field==28?(estimated?"Depth (est.)":"Mouth depth"):
                page==1&&field==29&&estimated?"Width (est.)":k.name;
            label(555,y,name,white,true);
            if(auto hint=context(i))label(712,y,hint,teal,false);
            snprintf(s,sizeof s,k.high<=2||i==part(bell,delayId)?"%.2f %s":"%.0f %s",v,k.unit);
            if(page==1){
                auto size=shellSize(values());
                if(field==24)snprintf(s,sizeof s,"%.2f mm",size.wall);
                if(field>=27)snprintf(s,sizeof s,"%.1f mm",field==27?size.length:field==28?size.depth:size.width);
            }
            label(835,y,s,gold,false);
            auto r=ruler(i);
            int dx=r.pixel(v),lo=r.pixel(k.low),hi=r.pixel(k.high);
            box(555,y+15,380,3,0x303238);box(555+lo,y+15,hi-lo,3,0x56595d);
            box(555+lo,y+15,dx-lo,3,gold);box(552+dx,y+10,6,13,gold);
        }
    }
};
