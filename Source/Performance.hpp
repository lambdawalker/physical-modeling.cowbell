MidiDrag dragFile;
// Shared editor state. All file operations happen on the UI thread.
int cell=0,learn=-1,nextMap=0,micDrag=-1,keyHeight=118;
bool exploded=false,compact=false,recording=false;
struct Take {double ms;int action,velocity;};
std::vector<Take> take;
Time::time_point takeStart;
char midiPath[2200]{};
template<class Write>void receive(int packed,Write write){
    int cc=(packed/128)%128;
    if(cc>=120)return;
    if(learn>=0){
        int slot=-1;
        for(int i=mapStart;i<cpuMeter;i++){
            if(int(a[i])/128==learn+1){slot=i;break;}
            if(!a[i]&&slot<0)slot=i;
        }
        if(slot<0)slot=mapStart+(nextMap++%16);
        write(slot,(learn+1)*128+cc);learn=-1;message="Controller assigned";
    }
    for(int i=mapStart;i<cpuMeter;i++){
        int j=int(a[i])/128-1;
        if(j>=0&&(j<chainStart||(j>=extra&&j<extraGrid))&&int(a[i])%128==cc){
            auto c=spec(j);write(j,clean(j,c.low+(c.high-c.low)*(packed%128)/127.f));
        }
    }
}
void saveMidi(bool live){
#ifdef _WIN32
    auto home=std::getenv("USERPROFILE");
#else
    auto home=std::getenv("HOME");
#endif
    message="MIDI save failed";
    if(!home||std::strlen(home)>1900)return;
    char dir[2000];snprintf(dir,sizeof dir,"%s/.foundry",home);
#ifdef _WIN32
    _mkdir(dir);
#else
    mkdir(dir,0700);
#endif
    snprintf(midiPath,sizeof midiPath,"%s/%s%d.mid",dir,live?"take":"groove",slot);
    struct Event{int tick,note,vel;};
    std::vector<Event> events;
    double scale=a[161]*.008;
    auto add=[&](double t,int action,int v){
        int tick=std::max(0,int(t+.5)),note=noteForAction(a,action);
        events.push_back({tick,note,std::max(1,v)});events.push_back({tick+48,note,0});
    };
    int length=0;
    if(live){
        for(auto h:take)add(h.ms*scale,h.action,h.velocity);
    }else{
        int steps=16*(a[sequenceMode]==2?int(a[chainLength]):1<<int(a[fillId]));
        length=steps*240;
        for(int i=0;i<steps;i++)for(int b=0;b<slots(a);b++){
            auto s=score(a,i,b,sectionFor(a,i));
            if(s.velocity)add(i*240+s.ms*scale,b*5+s.art,s.velocity);
        }
    }
    std::sort(events.begin(),events.end(),[](auto x,auto y){return x.tick<y.tick;});
    using Byte=unsigned char;
    int tempo=int(60000000./a[161]);
    std::vector<Byte> track={0,255,81,3,Byte(tempo>>16),Byte(tempo>>8),Byte(tempo)};
    auto delta=[&](int n){
        for(int i=21;i>0;i-=7)if(n>>i)track.push_back(128|((n>>i)&127));
        track.push_back(n&127);
    };
    int prev=0;
    for(auto e:events){
        delta(e.tick-prev);prev=e.tick;track.push_back(144);track.push_back(e.note);track.push_back(e.vel);
    }
    delta(std::max(0,length-prev));track.insert(track.end(),{255,47,0});
    unsigned n=track.size();
    Byte header[]={'M','T','h','d',0,0,0,6,0,0,0,1,1,224,'M','T','r','k',Byte(n>>24),Byte(n>>16),Byte(n>>8),Byte(n)};
    if(auto f=fopen(midiPath,"wb")){
        bool ok=fwrite(header,1,sizeof header,f)==sizeof header&&fwrite(track.data(),1,n,f)==n;
        if(!fclose(f)&&ok){
            message=live?"Saved take in ~/.foundry":"Saved groove in ~/.foundry";
            dragFile.start(midiPath);
        }
    }
}
template<class Write>bool studioClick(int x,int y,Write write){
    if(x<542||x>950||y<54||y>=406)return false;
    if(page==13){
        if(y<155)return true;
        if(y<191){learn=learn==-1?-2:-1;message=learn==-2?"Touch a control, then move a CC":"Learn cancelled";}
        else if(y<227){for(int i=mapStart;i<cpuMeter;i++)write(i,0);learn=-1;message="Mappings cleared";}
        else if(y<263){exploded=!exploded;}
        else if(y<299){keyHeight=keyHeight==118?98:keyHeight==98?80:118;}
        else if(y<335){recording=!recording;if(recording){take.clear();takeStart=Time::now();message="Recording strokes";}else saveMidi(true);}
        else if(y<371)saveMidi(false);
        else compact=true;
        return true;
    }
    if(page!=12)return false;
    if(y>=88&&y<200&&x>=584&&x<936){
        int previousCell=cell;cell=bank()*16+(y-88)/28*16+(x-584)/22;
        if(cell/16>=slots(a)){cell=previousCell;return true;}
        int id=grid(cell);
        if(!a[id])write(id,Stroke{0,100,0}.pack());
        else if(previousCell==cell)write(id,0);
    }else if(y>=204&&y<240){
        auto s=Stroke::decode(int(a[grid(cell)]));
        if(!s.velocity)s.velocity=100;
        if(x<705)s.art=(s.art+1)%5;
        else if(x<822)s.velocity=std::clamp((x-705)*127/112,1,127);
        else s.ms=std::clamp((x-822)*80/112-40,-40,40);
        write(grid(cell),s.pack());
    }else if(y>=270&&y<338&&x>=552&&x<940){
        int i=chainStart+(y-270)/34*4+(x-552)/97;int next=(int(a[i])+1)%17;
        if(next<4&&next>=slots(a))next=4;
        if(next>=8&&next-4>=slots(a))next=0;
        write(i,next);
    }else if(y>=346){
        if(x<670){
            for(int j=0;j<slots(a)*16;j++)write(grid(j),score(a,(j%16+(a[claveId]==2?8:0))%16,j/16,int(a[160])+(a[160]>4?3:0),false).pack());
            write(sequenceMode,1);message="Copied Groove into Edited";
        }else if(x<790)write(162,a[162]?0:1);
        else saveMidi(false);
    }
    return true;
}
template<class Box,class Label,class Button>void studioDraw(Box box,Label label,Button button){
    char str[100];constexpr unsigned mint=0x70dbca,gold=0xffab62;
    if(page==13){
        label(555,75,message,mint,false);
        snprintf(str,sizeof str,"DSP %.1f%%     Active modes %d / %d",a[cpuMeter],int(a[modeMeter]),slots(a)*16);
        label(555,101,str,0xeeeae0,true);
        box(555,112,380,7,0x33353a);box(555,112,int(380*std::min(1.f,a[peakMeter])),7,gold);
        for(int i=0;i<16;i++){
            int h=(unsigned(a[band(bell)+i/4])>>(6*(i%4)))&63;
            box(555+i*24,123,19,26,0x33353a);
            box(555+i*24,149-h*26/63,19,h*26/63,mint);
        }
        button(555,155,380,learn!=-1?"Cancel MIDI learn":"MIDI learn",learn!=-1);
        button(555,191,380,"Clear controller assignments",false);
        button(555,227,380,"Exploded view",exploded);
        snprintf(str,sizeof str,"Key height    %d px",keyHeight);
        button(555,263,380,str,false);
        button(555,299,380,recording?"Stop and save take":"Record MIDI take",recording);
        button(555,335,380,"Export groove MIDI",false);
        button(555,371,380,"Performance view",false);
        return;
    }
    label(555,74,"EDITED    /    2 bars",mint,true);
    label(745,74,a[sequenceMode]==1?"Edited selected":a[sequenceMode]==2?"Chain selected":"Preset selected",gold,false);
    for(int i=bank()*16;i<std::min(bank()+4,slots(a))*16;i++){
        int x=584+i%16*22,y=88+(i/16-bank())*28;
        if(i%16==0)label(551,y+18,instruments[i/16]+5,mint,false);
        auto s=Stroke::decode(int(a[grid(i)]));
        box(x,y,19,24,s.velocity?(s.art%2?gold:mint):i%4==0?0x474950:0x303238);
        if(s.velocity){char c[]={"OtTmc"[s.art],0};label(x+4,y+17,c,0x17181b,false);}
        if(cell==i)box(x,y+21,19,3,0xffffff);
        if(a[stepMeter]&&(int(a[stepMeter])-1+(a[claveId]==2?8:0))%16==i%16)box(x,y,19,3,0xffffff);
    }
    auto s=Stroke::decode(int(a[grid(cell)]));
    button(552,206,147,strokes[s.art],false);
    snprintf(str,sizeof str,"Vel %d",s.velocity);button(705,206,111,str,false);
    snprintf(str,sizeof str,"%+d ms",s.ms);button(822,206,112,str,false);
    box(705,233,s.velocity*110/127,3,mint);box(822,233,(s.ms+40)*110/80,3,gold);
    label(555,259,"CHAIN    /    2 bars per section",mint,false);
    for(int i=0;i<8;i++)button(552+i%4*97,270+i/4*34,94,sectionNames[int(a[chainStart+i])],i<a[chainLength]);
    button(552,348,112,"Copy preset",false);button(670,348,114,a[162]?"Stop":"Start",a[162]);
    button(790,348,147,"Export MIDI",false);label(555,400,message,mint,false);
}
