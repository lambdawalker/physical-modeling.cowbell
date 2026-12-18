MidiDrag dragFile;
// Shared editor state. All file operations happen on the UI thread.
int cell=0,learn=-1,nextMap=0,micDrag=-1,keyHeight=ui::keys.h;
bool exploded=false,compact=false,recording=false;
struct Take {double ms;int action,velocity;foundry::Contact point{};};
std::vector<Take> take;
Time::time_point takeStart;
char midiPath[2200]{};
template<class Write>void receive(int packed,Write write){
    int cc=(packed/128)%128;
    if(cc>=120)return;
    if(learn>=0){
        int slot=-1;
        for(int i=mapStart;i<cpuMeter;i++){
            if(learnTarget(int(a[i]))==learn){slot=i;break;}
            if(!a[i]&&slot<0)slot=i;
        }
        if(slot<0)slot=mapStart+(nextMap++%16);
        write(slot,(learnKey(learn)+1)*128+cc);learn=-1;message="Controller assigned";
    }
    for(int i=mapStart;i<cpuMeter;i++){
        int j=learnTarget(int(a[i]));
        if(j>=0&&int(a[i])%128==cc){
            auto c=spec(j);
            float value=j>=gestureStart?gestureCCValue(gestureField(j),packed%128):c.low+(c.high-c.low)*(packed%128)/127.f;
            write(j,clean(j,value));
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
    struct Event{int tick,status,note,vel;};
    std::vector<Event> events;
    double scale=a[161]*.008;
    auto add=[&](double t,int action,int v,foundry::Contact point={}){
        int tick=std::max(0,int(t+.5)),note=noteForAction(a,action);
        // Leave channel 1 free for classic hits. Separate channels let
        // simultaneous gestures on different bells carry different XY values.
        int channel=point.face?1+action/5:0;
        if(point.face){
            events.push_back({tick,176+channel,104,point.face==foundry::Contact::side?127:0});
            events.push_back({tick,176+channel,102,point.x});
            events.push_back({tick,176+channel,103,point.y});
        }
        events.push_back({tick,144+channel,note,std::max(1,v)});
        events.push_back({tick+48,144+channel,note,0});
    };
    int length=0;
    if(live){
        for(auto h:take)add(h.ms*scale,h.action,h.velocity,h.point);
    }else{
        int steps=16*(a[sequenceMode]==2?int(a[chainLength]):1<<int(a[fillId]));
        length=steps*240;
        for(int i=0;i<steps;i++)for(int b=0;b<slots(a);b++){
            auto s=score(a,i,b,sectionFor(a,i));
            if(s.velocity)add(i*240+s.ms*scale,b*5+s.art,s.velocity);
        }
    }
    std::stable_sort(events.begin(),events.end(),[](auto x,auto y){return x.tick<y.tick;});
    using Byte=unsigned char;
    int tempo=int(60000000./a[161]);
    std::vector<Byte> track={0,255,81,3,Byte(tempo>>16),Byte(tempo>>8),Byte(tempo)};
    auto delta=[&](int n){
        for(int i=21;i>0;i-=7)if(n>>i)track.push_back(128|((n>>i)&127));
        track.push_back(n&127);
    };
    int prev=0;
    for(auto e:events){
        delta(e.tick-prev);prev=e.tick;track.push_back(e.status);track.push_back(e.note);track.push_back(e.vel);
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
    using namespace ui;
    if(!side.contains(x,y))return false;
    if(page==13){
        if(systemRow(0).contains(x,y)){
            learn=learn==-1?-2:-1;message=learn==-2?"Touch a control, then move a CC":"Learn cancelled";
        }else if(systemRow(1).contains(x,y)){
            for(int i=mapStart;i<cpuMeter;i++)write(i,0);
            learn=-1;message="Mappings cleared";
        }else if(systemRow(2).contains(x,y))exploded=!exploded;
        else if(systemRow(3).contains(x,y))keyHeight=keyHeight==keys.h?98:keyHeight==98?80:keys.h;
        else if(systemRow(4).contains(x,y)){
            recording=!recording;
            if(recording){take.clear();takeStart=Time::now();message="Recording strokes";}
            else saveMidi(true);
        }else if(systemRow(5).contains(x,y))saveMidi(false);
        else if(systemRow(6).contains(x,y))compact=true;
        return true;
    }
    if(page!=12)return false;
    for(int b=bank();b<std::min(bank()+4,slots(a));b++)for(int j=0;j<16;j++){
        if(!gridCell(j,b-bank()).contains(x,y))continue;
        int previousCell=cell;cell=b*16+j;
        int id=grid(cell);
        if(!a[id])write(id,Stroke{0,100,0}.pack());
        else if(previousCell==cell)write(id,0);
        return true;
    }
    if(stroke.contains(x,y)||velocity.contains(x,y)||timing.contains(x,y)){
        auto s=Stroke::decode(int(a[grid(cell)]));
        if(!s.velocity)s.velocity=100;
        if(stroke.contains(x,y))s.art=(s.art+1)%5;
        else if(velocity.contains(x,y))s.velocity=std::max(1,(x-velocity.x)*127/(velocity.w-1));
        else s.ms=(x-timing.x)*80/(timing.w-1)-40;
        write(grid(cell),s.pack());
    }
    for(int j=0;j<8;j++)if(chain(j).contains(x,y)){
        int i=chainStart+j,next=(int(a[i])+1)%17;
        if(next<4&&next>=slots(a))next=4;
        if(next>=8&&next-4>=slots(a))next=0;
        write(i,next);
    }
    if(copyPreset.contains(x,y)){
        for(int j=0;j<slots(a)*16;j++)write(grid(j),score(a,(j%16+(a[claveId]==2?8:0))%16,j/16,int(a[160])+(a[160]>4?3:0),false).pack());
        write(sequenceMode,1);message="Copied Groove into Edited";
    }else if(play.contains(x,y))write(162,a[162]?0:1);
    else if(exportMidi.contains(x,y))saveMidi(false);
    return true;
}
void studioDraw(ui::Painter& g)const{
    using namespace ui;
    char str[100];
    if(page==13){
        g.text(664,90,message,teal);
        snprintf(str,sizeof str,"DSP %.1f%%     Active modes %d / %d",a[cpuMeter],int(a[modeMeter]),slots(a)*16);
        g.text(672,137,str,paper,bold);
        g.fill({672,148,420,7},well,3);g.fill({672,148,int(420*std::min(1.f,a[peakMeter])),7},amber,3);
        for(int i=0;i<16;i++){
            int h=((unsigned(a[band(bell)+i/4])>>(6*(i%4)))&63)*42/63;
            g.fill({672+i*26,165,22,42},well,3);
            g.fill({672+i*26,207-h,22,h},teal,3);
        }
        g.button(systemRow(0),learn!=-1?"Cancel MIDI learn":"MIDI learn",learn!=-1);
        g.button(systemRow(1),"Clear controller assignments");
        g.button(systemRow(2),"Exploded view",exploded);
        snprintf(str,sizeof str,"Key height    %d px",keyHeight);
        g.button(systemRow(3),str);
        g.button(systemRow(4),recording?"Stop and save take":"Record MIDI take",recording);
        g.button(systemRow(5),"Export groove MIDI");
        g.button(systemRow(6),"Performance view");
        return;
    }
    g.text(664,90,"EDITED    /    2 bars",teal,bold);
    g.right(1100,90,a[sequenceMode]==1?"Edited selected":a[sequenceMode]==2?"Chain selected":"Preset selected",amber,regular);
    for(int i=bank()*16;i<std::min(bank()+4,slots(a))*16;i++){
        auto r=gridCell(i%16,i/16-bank());
        if(i%16==0)g.text(672,r.cy()+4,instruments[i/16]+5,teal,mono);
        auto s=Stroke::decode(int(a[grid(i)]));
        g.fill(r,s.velocity?(s.art%2?amber:teal):i%4==0?0x484847:raised,3);
        if(s.velocity){char c[]={"OtTmc"[s.art],0};g.center(r,c,ink,mono);}
        if(cell==i)g.fill({r.x,r.y+r.h-3,r.w,3},paper);
        if(a[stepMeter]&&(int(a[stepMeter])-1+(a[claveId]==2?8:0))%16==i%16)g.fill({r.x,r.y,r.w,3},paper);
    }
    auto s=Stroke::decode(int(a[grid(cell)]));
    g.button(stroke,strokes[s.art]);
    snprintf(str,sizeof str,"Vel %d",s.velocity);g.button(velocity,str);
    snprintf(str,sizeof str,"%+d ms",s.ms);g.button(timing,str);
    g.fill({velocity.x,velocity.y+velocity.h-3,s.velocity*velocity.w/127,3},teal,1);
    g.fill({timing.x,timing.y+timing.h-3,(s.ms+40)*timing.w/80,3},amber,1);
    g.text(672,348,"CHAIN    /    2 bars per section",sand);
    for(int i=0;i<8;i++)g.button(chain(i),sectionNames[int(a[chainStart+i])],i<a[chainLength]);
    g.button(copyPreset,"Copy preset");g.button(play,a[162]?"Stop":"Start",a[162]);
    g.button(exportMidi,"Export MIDI");g.text(672,536,message,teal);
}
