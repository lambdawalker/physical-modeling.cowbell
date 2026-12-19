#pragma once
#include "vendor/pulso/common/include/pm/dsp/studio.hpp"
#include "vendor/pulso/common/include/pm/dsp/radiation.hpp"
#include <cstdint>
#include <cmath>
#include <chrono>
#include <vector>
#include <algorithm>
constexpr double pi = 3.141592653589793;
#include "Controls.hpp"
#include "Surface.hpp"
#include "Barrio.hpp"
#include "Classic.hpp"
// Spatial order for grip and tangential force along each shell face.
constexpr int modeOrder[]={1,2,2,3,4,3,5,4,6,5,7,6,8,9,10,11};
#include "vendor/pulso/common/include/pm/dsp/resonators.hpp"
using pm::dsp::Resonator;
using pm::dsp::ContactBand;
#include "vendor/pulso/common/include/pm/dsp/rack_gestures.inc"
struct Voice {
    Opening opening;
    LipContact edge;
    float* gesture=nullptr;
    double sensitivity[16]{},muteLoss[16]{};
    void moveGrip(double value){
        opening.takeover(std::clamp(.01*value+gripOffset,0.,1.));
    }
    ContactBand contactBand;
    float *p,*g,*measurement;
    int rise=0,riseLength=0;
    int after=0,afterNote=0;double afterVelocity=0;
    int awake=0,bounce=0,wait=0,pending=0;
    unsigned repeat=0,runLength=0;
    double hand=0,energy=0,previousSample=0,lastVelocity=0,remembered[2]{},memory=0,queuedVelocity=0;
    uint64_t age=0;
    float *ext=nullptr,*all=nullptr;double rebound=0;
    void reset(float* values,int slot){
        gesture=values+gestureId(slot);all=values;ext=values+part(slot);p=values+baseFor(slot);g=values+global;measurement=values+cal;
    }
    double tuneScale=1,timeScale=1,gripOffset=0;
    unsigned response=0,ring=0;
    int profile=0,previous=-1;
    unsigned hitCode=0;
    foundry::Contact point;
    Resonator bank[16];
    double impacts[512][16]={};
    unsigned cursor=0;
    double coupling[16]={}, damping[16]={};
    double choke=1;
    // Each instance has a reproducible gesture sequence, independent of block size.
    uint32_t seed=0x7a5193du;
    double drift=0;
    int lastNote=56;
    double noise(){
        seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
        return double(seed)/2147483648.-1.;
    }
    const ShellBank* reference()const{
        if(p[36]&&measurement[1]>0)return nullptr;
        return profile<classicCount?&classicBanks[profile]:bells[profile].bank;
    }
    bool nativeBarrio()const{return bells[profile].barrio&&!(p[36]&&measurement[1]>0);}
    void damp(int note,double rate){
        lastNote=note;
        bool held=note==57 || note==59;
        double mountLoss=mountFor(profile,ext)==0?(ext[tensionId]-45)*.024+(ext[padId]-35)*.014:
            mountFor(profile,ext)==1?1.5+32*std::exp(-double(age)/(rate*.001*ext[releaseId])):-.65;
        // The fitted losses already include most of the player's hand damping.
        auto fit=reference();
        if((nativeBarrio()||(fit&&bells[profile].handheld))&&mountFor(profile,ext)==1)mountLoss*=.16;
        // Early contact losses relax as the stick and shell separate.
        // Average the exponential over one damping update, in seconds.
        const double tau=.024*timeScale*p[1]/.65;
        const double fast=fit&&age<rate*tau*7?
            std::exp(-double(age)/(rate*tau))*(-std::expm1(-128/(rate*tau)))*rate/128:0.;
        mountLoss+=ext[dentId]*.004*1;
        const double grip=std::clamp(p[8]*.01+gripOffset+hand,0.,1.);
        for(unsigned i=0;i<16;i++){
            // A wrapping hand absorbs more of the broad-face vibration.
            const double loss=(fit?38.:nativeBarrio()&&i<5?54.:i==0?46.:i<3?29.:15.)*grip*grip*(1+.85*std::sin((p[30]-50)*.03*modeOrder[i]));
            const double touch=held ? 6.907755/(bells[profile].mute*(i==0?.058:.14)) : 0.;
            if(opening.active){
                const double area=gesture[handArea]*.01;
                sensitivity[i]=(24.+28.*area)*(1.+.75*std::sin((p[30]-50)*.03*modeOrder[i]+.2*i));
                muteLoss[i]=(.22+.24*area)*6.907755/(bells[profile].mute*(i==0?.058:.14));
                damping[i]=std::exp(-std::max(0.,mountLoss+(fit?fast*fit->modes[i].early:0.))/rate);
                continue;
            }
            damping[i]=note==60?choke:std::exp(-std::max(0.,loss+touch+mountLoss+(fit?fast*fit->modes[i].early:0.))/rate);
        }
    }
    // Approximate signed bending shapes on a tapered wall. Existing profiles
    // supply the two measured/designed endpoints, not a sampled XY grid.
    // A narrower side drives the two polarizations differently. Evaluate only
    // at contact, leaving all previously deposited energy in the same bank.
    double bodyWeight() const {
        double y=std::min(1.,point.y/(127.*.72));
        return y*y*(3-2*y);
    }
    void exciteSurface(double angle){
        const double x=point.x/127.-.5,y=point.y/127.,blend=bodyWeight();
        const pm::engines::strike::Projection direction(angle);
        const double turn=(127-point.x)*(pi/2)/127.;
        const auto* fit=reference();
        for(int i=0;i<16;++i){
            double mouth=1.,body=i==0?.055:i<3?.25:.95*bells[profile].bodyGain;
            if(fit){
                mouth=fit->modes[i].mouth;body=fit->modes[i].body;
            }else if(nativeBarrio()){
                mouth=1.85*barrioModes[i].mouth;body=1.77*barrioModes[i].body;
            }
            double order=modeOrder[i];
            auto wall=[&](double offset,bool side){
                double across=pi*offset*(.64+.24*order)*(side?.72:1.);
                double along=pi*y*(.12+.13*(order-1));
                double phase=(i%2?1:-1)*(.14+.03*order)+(side?.53:0.);
                double normal=std::cos(across+phase)*std::cos(along);
                double tangent=std::sin(across+phase)*std::cos(along);
                double gain=side?(i%2?1.12:.64):1.;
                return gain*((1-blend)*mouth+blend*body)*direction(normal,.45*tangent);
            };
            // Rotate the contact normal between the two edge mode shapes.
            // Both seams share the exact flat-wall calculation, including sign.
            if(point.face==foundry::Areas::bend){
                if(!point.x)coupling[i]=wall(.5,true);
                else if(point.x==127)coupling[i]=wall(-.5,false);
                else coupling[i]=wall(-.5,false)*std::cos(turn)+wall(.5,true)*std::sin(turn);
            }else coupling[i]=wall(x,point.face==foundry::Areas::side);
        }
    }
    void excite(int note,double position,double angle){
        const bool body=note==57||note==58;
        for(unsigned i=0;i<16;i++){
            double phase=modeOrder[i]*(body?.62+.45*position:position);
            double normal=body?(i==0?.055:i<3?.25:.95*bells[profile].bodyGain)*std::cos(phase)
                              :.18+.82*std::cos(phase);
            if(auto fit=reference()){
                const auto& m=fit->modes[i];
                // Move across modal nodes faster for shorter wavelengths.
                double offset=position-.27*.4*pi;
                double phi=offset*(.9+std::sqrt(m.hz/700.));
                normal=(body?m.body:m.mouth)*(std::cos(phi)+(i%2?.35:-.35)*std::sin(phi));
            }else if(nativeBarrio()){
                auto& m=barrioModes[i];
                double offset=position-.27*.4*pi;
                double phi=offset*(1.+.26*modeOrder[i]);
                normal=(body?1.77*m.body:1.85*m.mouth)*(std::cos(phi)+.32*std::sin(phi*(i%2?1:-1)));
            }
            // An angled blow drives a smaller normal impulse and more lateral motion.
            coupling[i]=normal*std::cos(angle)+((reference()||nativeBarrio())?.45*normal:.30)*std::sin(angle)*std::sin(phase);
        }
    }
    bool spatialMic=false;
    double pickup(int order)const{
        if(spatialMic)return 1;
        return std::sqrt(45/(15+p[32]))/(1+order*(p[33]*.002+(p[32]-30)*.0002));
    }
    double prevGrip=-1;
    double prevHz=0,prevDecay=0,prevRate=0,gain=0;
    void configure(double rate) {
        if(prevGrip==p[8] && previous==profile && prevHz==p[0] && prevDecay==p[1] && prevRate==rate) return;
        previous=profile;prevGrip=p[8];
        const auto& shell=bells[profile];auto mat=materials[materialOf(p)];
        // Approximate sheet mass from the shell perimeter. Keep measured
        // amplitude ratios independent of the factory profile.
        const auto bankFit=reference();
        const bool measured=p[36]&&measurement[1]>0;
        const double stock=shell.bank?shell.size.stock():bells[0].size.stock();
        const double responseScale=measured?1.:
            std::sqrt(stock/(shellSize(p).stock()*mat.density));
        const double hz=displayed(0,p[0],profile)*tuneScale,seconds=displayed(1,p[1],profile)*timeScale;
        prevHz=p[0]; prevDecay=p[1]; prevRate=rate;
        choke=std::exp(-6.907755/(rate*.018));
        for(unsigned i=0;i<16;++i) {

            auto& r=bank[i];
            if(measured&&i>=8){r={};continue;}
            const float* fit=measurement+4*(i%8);
            double baseHz,t60,drive;
            if(measured){
                baseHz=fit[0]*p[0]/540*tuneScale;
                t60=fit[2]*p[1]/.65*timeScale;
                drive=fit[1];
            }else if(bankFit){
                const auto& mode=bankFit->modes[i];
                baseHz=mode.hz/shell.hz*hz;
                t60=seconds/shell.seconds*mat.life*6.907755/mode.loss*(mode.hz<1300?1.:mat.highLife);
                drive=mode.hz<1300?1.:mat.brightness;
            }else{
                baseHz=barrioModes[i].hz/shell.hz*hz;
                t60=seconds/shell.seconds*mat.life*6.907755/barrioModes[i].loss*(i<5?1.:mat.highLife);
                drive=i<5?1.:mat.brightness;
            }
            double shape=shellPitch(p,i)*(1-.00021*(all[tempId]-20)
                +.00017*(ext[asymId]-5)*(i%2?1:-1)-.00013*ext[dentId]*(1+i%4)
                +(mountFor(profile,ext)==0?.00008*(ext[tensionId]-45):-.003)+(nativeBarrio()||(bankFit&&shell.handheld)?.003:0.));
            const double f=baseHz*shape*(1-.00012*p[26]*(i%3))/rate;
            if(f>=.48) { r={}; continue; }
            // Exact damped rotation, with decay specified as time to -60 dB.
            const double loss=std::exp(-6.907755/(rate*t60/(1+p[26]*.012)));
            r.c=loss*std::cos(2*pi*f);
            r.s=loss*std::sin(2*pi*f);
            r.drive=responseScale*drive*pickup(i)*std::min(1.,(.48-f)/.08);
        }
        damp(lastNote,rate);
    }
    void prepareContact(double position,double angle,double velocity){
        if(!point.face){
            edge.prepare(gesture,ext,position,angle,velocity);
            return;
        }
        // CC26 and the stored kit still choose the classic stroke. For XY the
        // point and tip geometry determine whether the lip is within reach.
        // Work on a local copy so a hit never changes host automation.
        double overlap=foundry::lipOverlap(point,shellSize(p).length,p[20],gesture[lipRadius],angle);
        if(overlap<=0.)return; // strike() already cleared the previous contact
        float contact[gestureFields];
        std::copy_n(gesture,gestureFields,contact);
        contact[gestureMode]=AutomaticEdge;
        contact[edgeDepth]*=overlap;
        // Proximity already includes distance. Use the lip endpoint of the
        // shared contact model for slide, secondary contact and its delay.
        edge.prepare(contact,ext,0.,angle,velocity);
    }
    void strike(int note,double velocity,double rate,bool secondary=false) {
        awake=int(rate*8);
        double forceGain=1;
        if(!secondary){
            bounce=0;
            if(note!=60){
                // A rest lets the arm recover, but does not switch which
                // stroke comes next. Chokes and mallet bounces don't count.
                if(age>rate*.65)runLength=0;
                ++repeat;
                double speed=std::max(0.,1-age/(rate*.55));
                double fatigue=g[9]*.004*std::min(1.,runLength/31.);
                ++runLength;
                double alternating=g[4]*((repeat&1)?.001:-.0045);
                double momentum=g[7]*.0035*speed*lastVelocity;
                double accent=g[8]*.010*(velocity-.6);
                age=0;
                // Keep the velocity used for contact time and UI in range.
                // Preserve excess impulse even at maximum MIDI velocity.
                double impulse=velocity*(1+alternating)*(1+momentum)*(1+accent)*(1-fatigue);
                velocity=std::clamp(impulse,.001,1.);
                forceGain=impulse/velocity;
                lastVelocity=velocity;
                memory=.8*memory+.2*noise();
                rebound=p[21]*.003;
                if(ext[doubleId]&&noise()+1<ext[doubleId]*.02){
                    rebound=.38+.11*noise();bounce=int(rate*(.043+.012*noise()));
                }else if(p[21]>0)bounce=int(rate*(.018+.00032*p[19]+.00015*p[22]));
            }
        }
        energy=velocity*velocity*p[37]*.01;
        auto vary=[&](int field,int depth,double draw){
            const auto& k=controls[field];
            return pm::dsp::varied(p[field],k.low,k.high,note==60?0.:p[depth],draw);
        };
        // Preserve the correlation between adjacent placements.
        if(note!=60) drift=.68*drift+.32*noise();
        double position=std::clamp(.01*vary(3,7,.62*drift+.38*noise())+player.dy/127.,0.,1.);
        position+=memory*g[5]*.005+((repeat&1)?-1:1)*g[4]*.0012;
        // Blend each alternating stroke toward its preceding placement error.
        double& bias=remembered[repeat&1];
        if(repeat>2)position+=(p[3]*.01+bias-position)*g[6]*.009;
        position=std::clamp(position,0.,1.);
        if(!secondary&&note!=60)bias=position-p[3]*.01;

        // Aim is exact. Keep the legacy random draws so switching back does
        // not change the sequence of hardness, grip and pitch variations.
        bool spatial=point.face!=foundry::Areas::classic;
        if(spatial)position=point.y/127.;
        const double angle=vary(9,13,noise())*pi/180.+player.tilt;
        // Consume independent random draws even when a depth is zero.
        double hardness=std::clamp(.01*vary(2,12,noise())-responseModel.soft,0.,1.);
        constexpr double hardnessScale[]={1,.49,1.24,.19};
        hardness=std::min(1.,hardness*hardnessScale[int(p[18])]*(1-.004*p[22]));
        double hitDb=vary(4,15,noise())-p[4];
        if(note!=60){
            double pitch=vary(0,10,noise())/p[0];
            double duration=vary(1,11,noise())/p[1];
            gripOffset=(vary(8,14,noise())-p[8])*.01;
            if(tuneScale!=pitch||timeScale!=duration){
                tuneScale=pitch;timeScale=duration;
                prevRate=0;
                configure(rate);
            }
        }
        if(!secondary){
            opening.active=false;
            edge={};
            if(note!=60){
                if(hasBloom(int(gesture[gestureMode]))){
                    double draw=gesture[openingVar]?noise():0.;
                    opening.start(gesture,std::clamp(.01*p[8]+gripOffset,0.,1.),draw,note==57||note==59);
                }
                prepareContact(position,angle,velocity);
            }
        }
        double grip=std::clamp(p[8]*.01+gripOffset+hand,0.,1.);
        response=unsigned(hardness*255+.5)|(unsigned(grip*255+.5)<<8)|
            (unsigned(128+std::lround(hitDb*127/54))<<16);
        ring=unsigned(p[0]*tuneScale+.5)|(unsigned(p[1]*timeScale*1000+.5)<<10);
        damp(note,rate);
        // Pack the actual contact position and angle into the hidden UI meter.
        hitCode=((hitCode^1024u)&1024u) | ((note>=56 && note<=60 ? note-56 : 0)<<7)
                | unsigned(velocity*127+.5) | (unsigned(position*127+.5)<<11)
                | (unsigned((angle*180/pi+15)*.5+.5)<<18);
        contactBand.remaining=0;
        if(note==60){
            for(auto& frame:impacts)for(double& f:frame)f=0;
            return;
        }
        if(spatial)exciteSurface(angle);
        else excite(note,position*.4*pi,angle);
        bool measured=p[36]&&measurement[1]>0;
        for(int j=0;j<16;j++){
            coupling[j]*=1+energy*(nativeBarrio()&&j<5?0:j)*.065;
            if(measured&&j<8){
                // Normalize the reference open stroke at the default placement.
                double ref=.18+.82*std::cos(modeOrder[j]*.27*.4*pi);
                coupling[j]*=(velocity+(1-velocity)*measurement[j*4+3])/std::max(.34,std::abs(ref));
            }
        }
        double onset=.001;
        const bool body=note==57||note==58;
        if(measured)onset=.001*(measurement[32]*velocity+measurement[33]*(1-velocity));
        else if(nativeBarrio())onset=spatial?.020-.008*bodyWeight():(body?.012:.020);
        rise=riseLength=int(rate*onset);
        const double soft=1.-hardness;
        // Flexible sticks broaden the contact. A sliding tip excites
        // tangential modes, including a small slip on a straight strike.
        double glance=ext[glanceId]*.01,oblique=std::abs(std::sin(angle));
        double shear=ext[frictionId]*.01*(.16+.38*glance+.46*oblique);
        const double contact=(1+.006*ext[flexId]+.4*glance)*(1.+.32*oblique);
        // Shorter contact preserves upper modes in the original shell designs.
        const double tip=materials[materialOf(p)].contact*bells[profile].contact*(profile<classicCount?.75:1.);
        double duration=measured?.00005+.00075*soft*soft:tip*(.00007+.0011*soft*soft)*(1.2-.3*velocity);
        // Approximate the stiffer fold as a shorter contact, preserving
        // impulse and returning to the flat-wall duration at either seam.
        if(point.face==foundry::Areas::bend){
            double u=point.x/127.;
            duration/=std::sqrt(1.+.35*4.*u*(1.-u));
        }
        double samples=std::clamp(rate*std::sqrt(p[19]/60.)*std::sqrt(p[20]/20.)*duration*contact,2.,511.);
        const double scale=std::sqrt(p[19]/60.)*forceGain*velocity*std::pow(10.,hitDb/20.);
        auto noiseLevel=[&](double mouth,double tap){
            return spatial?mouth+(tap-mouth)*bodyWeight():(body?tap:mouth);
        };
        if(edge.depth>0){
            // The very short high band is the residual of unresolved lip
            // resonances and a longer friction sound on a sliding contact.
            double friction=ext[frictionId]*.01;
            double level=.14+.20*edge.sharp+.15*edge.wear+edge.slide*(.22+.52*friction);
            double core=0;
            if(auto fit=reference())core=noiseLevel(fit->mouthNoise,fit->bodyNoise);
            else if(nativeBarrio())core=noiseLevel(.22,.245);
            contactBand.start(rate,scale*pickup(12)*materials[materialOf(p)].brightness*
                (core+(level-core)*edge.depth),hardness,position);
            contactBand.decay=std::exp(-1/(rate*(.007+.007*edge.depth*edge.slide)));
            double gain=1.-edge.depth*edge.slide*.22;
            edge.add(impacts,cursor,coupling,samples,rate,scale*gain*edge.depth,position,friction);
            if(edge.depth>=1.)return;
        }else if(!measured){
            auto fit=reference();
            const double strength=fit?noiseLevel(fit->mouthNoise,fit->bodyNoise):noiseLevel(.22,.245);
            contactBand.start(rate,scale*strength*pickup(12)*materials[materialOf(p)].brightness,hardness,position);
        }
        for(int j=1;j<16;j++)
            coupling[j]*=1+shear*std::min(1.,j*.25)*(j%2?1:-1);
        pm::engines::strike::addPulse(impacts,cursor,coupling,samples,
            (1-edge.depth)*scale,shear,[](unsigned j){return j%2?1:-1;});
    }

    unsigned heat() const {
        unsigned code=0;
        for(int j=0;j<4;j++){
            double e=0;
            for(int i=j;i<16;i+=4)e+=bank[i].x*bank[i].x+bank[i].v*bank[i].v;
            code|=unsigned(std::min(63.,63*std::sqrt(std::sqrt(e))))<<(6*j);
        }
        return code;
    }
    pm::model::Emission radiation;
    pm::model::Response responseModel;
    pm::model::Gesture player;
    double tick(double rate,double target){
        radiation={};
        ++age;

        if(bounce&&!--bounce)strike(lastNote,lastVelocity*rebound,rate,true);
        if(!awake){gain=target;return 0;}
        --awake;
        if(age%128==0&&age<rate*3&&(mountFor(profile,ext)==1||
           (reference()&&age<rate*.024*8*timeScale*p[1]/.65)))damp(lastNote,rate);
        double sum=contactBand.tick();
        radiation={sum,0,0,0};
        double handWeight=0,closedWeight=0;
        if(opening.active){
            opening.advance(1./rate);
            double grip=std::clamp(opening.grip+hand,0.,1.);
            handWeight=grip*std::sqrt(grip)/rate;
            closedWeight=opening.closed*opening.closed/rate;
        }
        energy*=1-90/rate;
        for(int i=0;i<16;i++){
            auto& r=bank[i];
            if(i<3)r.v-=energy*.012*r.s*r.x*r.x*r.x/(1+r.x*r.x);
            double decay=damping[i];
            if(opening.active){
                // exp(-x) to third order for small per-sample losses.
                double x=handWeight*sensitivity[i]+closedWeight*muteLoss[i];
                decay*=x<.02?1-x*(1-x*(.5-x/6)):std::exp(-x);
            }
            responseModel.rotate(r.x,r.v,i,r.s);
            double part=r.step(impacts[cursor][i],decay);
            sum+=part;
            if(i<2)radiation.port+=part;
            else if(i<8)radiation.body+=part;
            else radiation.shell+=part;
            impacts[cursor][i]=0;
        }
        cursor=(cursor+1)&511;
        gain+=(target-gain)*200/rate;
        if(cursor==0&&!bounce){
            double remaining=0;
            for(auto& r:bank)remaining+=std::abs(r.x)+std::abs(r.v);
            if(remaining<1e-8&&age>512)awake=0;
        }
        if(!awake)for(auto& r:bank)r.x=r.v=0;
        double level=gain;
        if(rise>0){level*=1.-double(rise)/riseLength;sum*=1.-double(rise)/riseLength;--rise;}
        radiation=radiation.scaled(level);
        return sum*gain;
    }
};
struct Engine {
    pm::dsp::studio::Rack<maxSlots> studio{.87,.84,1.06};
    pm::play::Controls displacement;
    pm::play::Book book()const{return Executions::book(a,slots(a));}
    float a[parameterCount]{};
    pm::dsp::Performance randomizer[maxSlots];
    Voice voices[maxSlots];
    foundry::Contact aim[16]{};
    foundry::Auditions auditions;
    // Coalesce UI notifications only. Apply every event at its sample offset.
    unsigned gestureChanges[maxSlots]{};
    uint64_t changedCCs=0;
    void performanceCC(int channel,int cc,int value,double rate){
        // Position belongs to the incoming channel. The note still selects
        // the bell. This also works with channel 10 and a one-bell rack.
        foundry::aimControl(aim[channel],cc,value);
        if(channel>=slots(a))return;
        if(int field=gestureCCField(cc);field>=0&&a[gestureId(channel,gestureCCs)]){
            int id=gestureId(channel,field);
            for(int i=mapStart;i<cpuMeter;i++)if(learnTarget(int(a[i]))==id)return;
            a[id]=gestureCCValue(field,value);
            gestureChanges[channel]|=1u<<field;
            return;
        }
        for(int j=0;j<3;j++){
            auto mapping=performanceCCs[j];
            if(mapping.number!=cc)continue;
            int id=baseFor(channel)+mapping.field;
            for(int i=mapStart;i<cpuMeter;++i)if(learnTarget(int(a[i]))==id)return;
            auto c=controls[mapping.field];
            float next=c.low+(c.high-c.low)*value/127.f;
            if(mapping.field==8)voices[channel].moveGrip(next);
            if(next==a[id])return;
            a[id]=next;
            changedCCs|=uint64_t(1)<<(3*channel+j);
            // Position and angle are sampled at impact. Grip changes loss
            // immediately without resetting the ringing shell's state.
            auto& v=voices[channel];
            if(mapping.field==8){v.prevGrip=next;v.damp(v.lastNote,rate);}
            return;
        }
    }
    double phrasePhase=0,phraseVelocity=1;
    int phraseStep=-1;
    bool followHost=false;
    void stopPhrase(){
        a[phraseMeter]=0;phrasePhase=0;phraseStep=-1;followHost=false;
        for(auto& v:voices)v.wait=v.after=0;
    }
    // Eight subdivisions per bar. First half is the three side.
    void phraseStroke(int stepIndex,double rate){
        constexpr const char* lines[]={"O.ttO.ttO.t.O.tt",".tTOO.tTO.T.OttT"};
        int id=int(a[phraseMeter])-1;
        int n=(stepIndex+((id&1)?0:8))%16;
        for(int part=0;part<2;part++){
            if(id/2!=2&&id/2!=part)continue;
            char c=lines[part][n];if(c=='.')continue;
            if(part&&slots(a)==1&&id/2==2)continue;
            int b=part?std::min(3,slots(a)-1):0,art=c=='O'?0:c=='T'?2:1;
            double vel=phraseVelocity*((art==0?.92:art==2?.74:.56)+(n%4==0?.06:0));
            auto& v=voices[b];
            int delay=int(rate*.0005*a[170]*(1+v.noise()));
            if(delay){v.wait=delay;v.pending=56+art;v.queuedVelocity=vel;}
            else hit(b,art,vel,rate);
        }
    }
    double phase=0;
    int64_t step=-1;
    Engine(){for(int i=0;i<total;i++)a[i]=spec(i).start;activate();}
    void activate(){
        studio.clear();
        displacement.reset();
        stopPhrase();phase=0;step=-1;
        std::fill_n(aim,16,foundry::Contact{});
        auditions.drain([](auto){});
        meterFrames=0;peakHold=cpuAvg=0;
        std::fill(room.begin(),room.end(),0);pos=0;bridge=0;
        for(auto& d:delays)std::fill_n(d,2048,0);
        tail[0]=tail[1]=0;
        for(int b=0;b<maxSlots;b++){
            auto& v=voices[b];v=Voice{};v.reset(a,b);randomizer[b].seed(0x30c12,b);
            v.profile=int(v.p[6]);v.seed+=b*17239;
            v.gain=v.p[35]?0:std::pow(10.,(v.p[4]+v.p[38])/20.);
        }
    }
    float getParameterValue(int i)const{
        if(i>=total&&i<total+maxSlots)return voices[i-total].point.pack();
        if(slotOf(i)<0||!meter(i))return a[i];
        auto& v=voices[slotOf(i)];
        if(fieldOf(i)==16&&v.opening.active)
            return (v.response&~0xff00u)|(unsigned(255*std::clamp(v.opening.grip+v.hand,0.,1.)+.5)<<8);
        return fieldOf(i)==5?v.hitCode:fieldOf(i)==16?v.response:fieldOf(i)==17?v.ring:v.heat();
    }
    void setParameterValue(int i,float x){
        if(i>=Depths::end&&i<parameterCount){a[i]=std::isfinite(x)?clean(i,x):0;return;}
        if(i>=Depths::first&&i<parameterCount){a[i]=Depths::clean(i,x);return;}
        if(i<0||i>=total||meter(i)||!std::isfinite(x))return;
        if(i==slotsId&&clean(i,x)!=a[i]){
            for(int b=int(clean(i,x));b<slots(a);b++){
                auto& v=voices[b];v.wait=v.after=v.bounce=v.awake=0;v.contactBand.remaining=0;
                v.opening={};v.edge={};
                for(auto& m:v.bank)m.x=m.v=0;
                for(auto& pulse:v.impacts)std::fill_n(pulse,16,0.);
                std::fill_n(delays[b],2048,0.f);studio.reset(b);v.previousSample=0;
            }
        }
        if(slotOf(i)>=0&&fieldOf(i)==8&&a[i]!=clean(i,x))voices[slotOf(i)].moveGrip(clean(i,x));
        a[i]=clean(i,x);
        if(i>=gestureStart){
            if(gestureField(i)==handArea)voices[(i-gestureStart)/gestureFields].prevRate=0;
            return;
        }
        if(slotOf(i)>=0){
            auto& v=voices[slotOf(i)];
            v.profile=int(v.p[6]);v.prevRate=0;
        }else if(i>=cal)for(auto& v:voices)v.prevRate=0;
    }
    void radiation(int i){
        if(studio.physical(i)){
            auto& v=voices[i];auto size=shellSize(v.p);
            double position=((v.hitCode>>11)&127)/127.;
            auto q=v.point;
            studio.emit(i,pm::acoustic::bell({(size.width+2*size.wall)/20,size.length/20,
                (size.depth+2*size.wall)/20},q.face,q.face?q.x/127.:.5,
                q.face?q.y/127.:((v.lastNote==57||v.lastNote==58)?.40:.03)+.46*position));
        }
    }
    void hit(int b,int art,double vel,double rate,foundry::Contact point={},const pm::play::Profile* profile=nullptr){
        if(b>=slots(a))return;
        if(art!=4&&studio.options.kind!=pm::model::legacy){
            auto& v=voices[b];
            v.player=studio.perform(b);
            v.responseModel=studio.emitters[b].response;
            if(v.responseModel.restart){
                for(auto& m:v.bank)m.x=m.v=0;
                for(auto& pulse:v.impacts)std::fill_n(pulse,16,0.);
                v.bounce=0;
            }
            vel=std::clamp(vel*v.player.power*v.responseModel.drive,.001,1.);
        }
        varyContact(voices[b],a,b,art,point,vel,randomizer[b],[&]{
            auto& hand=voices[b].player;
            if(point.face){point.x=hand.shift(point.x,hand.dx);point.y=hand.shift(point.y,hand.dy);}
            voices[b].point=art==4?foundry::Contact{}:point;
            voices[b].strike(56+art,vel,rate);
        },profile);
        if(art!=4)radiation(b);
        if(art==4||!studio.options.linked()||!a[163])return;
        for(int j=0;j<slots(a);j++)if(j!=b){
            auto& v=voices[j];v.awake=int(rate*6);
            for(int i=0;i<3;i++){
                double delta=(voices[b].bank[0].s-v.bank[i].s)*rate/800;
                v.bank[i].v+=v.bank[i].drive*vel*a[163]*.0008/(1+delta*delta);
            }
        }
    }
    std::vector<float> room=std::vector<float>(262144);
    float delays[maxSlots][2048]{};
    unsigned pos=0;
    double cpuAvg=0,peakHold=0;
    int meterFrames=0;
    double bridge=0,tail[2]{};
    void groove(int n,double rate,double lead){
        for(int b=0;b<slots(a);b++){
            auto stroke=score(a,n,b,sectionFor(a,n));
            if(!stroke.velocity)continue;
            auto& v=voices[b];
            double jitter=a[styleId]==1?0:a[170]*.5*(1+v.noise());
            int delay=int(lead+rate*.001*(stroke.ms+jitter));
            if(v.wait&&delay>=v.wait){
                v.after=delay+1-v.wait;v.afterNote=56+stroke.art;v.afterVelocity=stroke.velocity/127.;
            }else if(delay>0){v.wait=delay+1;v.pending=56+stroke.art;v.queuedVelocity=stroke.velocity/127.;}
            else hit(b,stroke.art,stroke.velocity/127.,rate);
        }
    }
    template<class Event>
    void run(const float**,float** out,unsigned frames,const Event* events,unsigned count,
             double rate=48000,double bpm=0,double beat=0,bool playing=true,bool multi=false){
        changedCCs=0;std::fill_n(gestureChanges,maxSlots,0u);
        auto begin=std::chrono::steady_clock::now();
        double peak=0;
        constexpr double times[]={0,.017,.031,.063,.081},feedback[]={0,.38,.56,.72,.08};
        studio.bpm=bpm>0?bpm:a[161];studio.begin(rate);
        int environment;
        unsigned early,late,wide;
        double roomL,roomR,transfer,master,phraseIncrement,increment;
        double gain[maxSlots],left[maxSlots],right[maxSlots],width[maxSlots];
        bool running;
        // Learned CCs can precede a note in the same block. Refresh the
        // same cached controls as a host write without restarting the clock.
        auto refresh=[&](unsigned frame){
            environment=int(a[spaceId]);
            double distance=a[roomDistance]/343.,spread=a[roomWidth]/34300.;
            early=unsigned(rate*distance);late=unsigned(rate*(distance+times[environment]));wide=unsigned(rate*spread);
            double send=environment?a[roomId]*.017/std::sqrt(a[roomDistance]):0;
            roomL=send*std::sqrt(1-a[roomPan]*.01);roomR=send*std::sqrt(1+a[roomPan]*.01);
            transfer=double(studio.options.linked())*a[linkId]*.000006*(1-.32*a[standId])*(1-.12*a[layoutId]);
            bool sync=a[162]==2&&bpm>0;
            running=a[162]&&(a[162]!=2||playing);
            phraseIncrement=(bpm>0&&a[162]!=1?bpm:a[161])/(30*rate);
            increment=(sync?bpm:a[161])/(30*rate);
            if(sync){
                double hostPhase=beat*2+frame*increment;
                if(std::abs(phase-hostPhase)>.01&&!a[phraseMeter]){
                    step=-1;for(auto& v:voices)v.wait=v.after=0;
                }
                phase=hostPhase;
            }
            if(!running){phase=0;step=-1;if(!a[phraseMeter])for(auto& v:voices)v.wait=v.after=0;}
            for(int i=0;i<slots(a);i++){
                auto& v=voices[i];
                if(v.spatialMic!=studio.physical(i)){
                    v.spatialMic=studio.physical(i);v.prevRate=0;
                }
                v.configure(rate);
                v.responseModel.update(studio.options,i,rate);
                studio.prepare(i,int(v.ext[micId]),v.p[32],v.p[33],1,i,331.3+.606*a[tempId]);
                radiation(i);
                gain[i]=v.p[35]?0:std::pow(10.,(v.p[4]+v.p[38])/20.);
                if(!v.awake)v.gain=gain[i];
                left[i]=std::sqrt(1-v.p[31]*.01);right[i]=std::sqrt(1+v.p[31]*.01);
                width[i]=v.p[34]*.01;
            }
            master=.48*std::pow(10.,a[171]/20.);
        };
        if(followHost&&!playing)stopPhrase();
        refresh(0);
        if(frames)auditions.drain([&](foundry::SurfaceStrike event){
            int b=event.action/5;
            if(event.action<0||b>=slots(a)||!event.velocity)return;
            voices[b].wait=voices[b].after=0;
            hit(b,event.action%5,event.velocity/127.,rate,event.point);
        });
        if(multi)for(int b=slots(a);b<maxSlots;b++){
            int channel=2*(b+(b>=4));
            std::fill_n(out[channel],frames,0.f);std::fill_n(out[channel+1],frames,0.f);
        }
        unsigned e=0;
        for(unsigned t=0;t<frames;t++){
            while(e<count&&events[e].frame<=t){
                auto& ev=events[e++];auto d=ev.data;
                if(ev.size<2)continue;
                int s=d[0]&240,k=d[1],offset=midiAction(a,k);
                if(s==176&&ev.size>=3&&k==121)displacement.receive(book().mode(),d[0]&15,k,0);
                if(s==176&&ev.size>=3&&k==121)aim[d[0]&15]={};
                if(s==176&&ev.size>=3&&k<120){
                    a[ccMeter]=float(((int(a[ccMeter])/16384+1)%1024)*16384+k*128+d[2]);
                    if(int target=Depths::find(a,k);target>=0){
                        setParameterValue(target,(d[2]&127)*100.f/127.f);
                        continue;
                    }
                    bool mapped=false;
                    for(int j=mapStart;j<cpuMeter;j++){
                        int code=int(a[j]),target=learnTarget(code);
                        if(target>=0&&code%128==k){
                            auto c=spec(target);
                            if(target>=gestureStart){
                                int field=gestureField(target);
                                setParameterValue(target,gestureCCValue(field,d[2]&127));
                                gestureChanges[(target-gestureStart)/gestureFields]|=1u<<field;
                            }else setParameterValue(target,c.low+(c.high-c.low)*d[2]/127.f);
                            mapped=true;
                        }
                    }
                    if(mapped){refresh(t);continue;}
                    displacement.receive(book().mode(),d[0]&15,k,d[2]&127);
                    performanceCC(d[0]&15,k,d[2]&127,rate);
                }
                if(s==144&&ev.size>=3&&d[2]){
                    auto r=book().route(k);
                    if(r.silent())continue;
                    if(r.assigned()){
                        auto p=displacement.strike(book(),r,d[0]&15,randomizer[r.part]);
                        foundry::Areas::Face faces[]={foundry::Areas::front,foundry::Areas::bend,foundry::Areas::side};
                        foundry::Contact point{faces[p[pm::play::Face]],(unsigned char)p[pm::play::X],(unsigned char)p[pm::play::Y]};
                        voices[r.part].wait=voices[r.part].after=0;
                        hit(r.part,p[pm::play::Gesture],(d[2]&127)/127.,rate,point,&p);
                        continue;
                    }
                    if(offset>=phraseBase){
                        stopPhrase();a[phraseMeter]=offset-phraseBase+1;
                        phraseVelocity=d[2]/127.;followHost=playing&&bpm>0&&a[162]!=1;
                        continue;
                    }
                    if(offset<0){if(a[legacyMap]!=1)continue;offset=0;}
                    int b=offset/5;voices[b].wait=voices[b].after=0;
                    hit(b,offset%5,d[2]/127.,rate,aim[d[0]&15]);
                }else if(s==208||(ev.size>=3&&((s==176&&k==64)||s==160))){
                    for(int b=0;b<slots(a);b++)if(s!=160||(offset>=0&&offset<phraseBase&&offset/5==b)){
                        auto& v=voices[b];v.hand=(s==208?k:d[2])/127.;v.damp(v.lastNote,rate);
                    }
                }else if(s==176&&(k==123||k==120)){
                    if(k==120){studio.clear();studio.begin(rate);refresh(t);}
                    stopPhrase();for(int b=0;b<slots(a);b++)hit(b,4,0,rate);
                }
            }
            if(a[phraseMeter]){
                int index=int(phrasePhase+1e-8);
                if(index>=16)stopPhrase();
                else{
                    if(index!=phraseStep){phraseStep=index;phraseStroke(index,rate);}
                    phrasePhase+=phraseIncrement;
                    if(running){step=int64_t(std::floor(phase+1e-8));phase+=increment;}
                }
            }
            if(running&&!a[phraseMeter]){
                int64_t index=int64_t(std::floor(phase+.5));
                if(index!=step){
                    step=index;
                    if(index>=phase-increment*1.01)
                        groove(int((index%26880+26880)%26880),rate,std::max(0.,(index-phase)/increment));
                }
                phase+=increment;
            }
            double l=0,r=0,raw[maxSlots],sum=0,motion=0;
            for(int b=0;b<slots(a);b++){
                auto& v=voices[b];
                if(v.wait&&!--v.wait){
                    hit(b,v.pending-56,v.queuedVelocity,rate);
                    v.wait=v.after;v.after=0;v.pending=v.afterNote;v.queuedVelocity=v.afterVelocity;
                }
                if(transfer&&mountFor(v.profile,v.ext)!=1){
                    double f=transfer*(1-v.ext[padId]*.01);
                    if(std::abs(bridge*f)>1e-8)v.awake=std::max(v.awake,512);
                    v.bank[0].v+=f*(bridge-v.bank[0].v);
                    motion+=v.bank[0].v/std::max(4,slots(a));
                }
                raw[b]=v.tick(rate,gain[b]);sum+=raw[b];
            }
            bridge+=.21*(motion-bridge);if(std::abs(bridge)<1e-20)bridge=0;
            for(int b=0;b<slots(a);b++){
                auto& v=voices[b];auto m=v.ext;
                double x=raw[b]+(v.p[35]?0:(sum-raw[b])*m[bleedId]*.003);
                x=studio.process(b,x,v.radiation);
                delays[b][pos&2047]=float(x);
                x=delays[b][(pos-unsigned(rate*m[delayId]*.001))&2047]*(m[invertId]?-1:1);
                double side=(x-v.previousSample)*width[b];v.previousSample=x;
                double dl=(x+side)*left[b],dr=(x-side)*right[b];l+=dl;r+=dr;
                if(multi&&studio.options.split()){
                    const int ch=2*(b+(b>=4)),other=2*(maxSlots+1+b);
                    const double gain=master*(m[invertId]?-1.:1.);
                    auto send=[&](int first,double sample,unsigned lane){
                        double u=sample*gain*left[b],w=sample*gain*right[b];
                        studio.limit(u,w,lane);out[first][t]=float(std::tanh(u));out[first+1][t]=float(std::tanh(w));
                    };
                    send(ch,studio.capsuleA[b],b);send(other,studio.capsuleB[b],maxSlots+1+b);
                }else if(multi){int ch=2*(b+(b>=4));dl*=master;dr*=master;studio.limit(dl,dr,b);out[ch][t]=std::tanh(dl);out[ch+1][t]=std::tanh(dr);}
            }
            auto tap=[&](unsigned d){return room[(pos-d)&262143];};
            double reflection=tap(late),other=tap(late+wide*2);
            tail[0]+=.32*(reflection-tail[0]);tail[1]+=.28*(other-tail[1]);
            if(std::abs(tail[0])<1e-20)tail[0]=0;
            if(std::abs(tail[1])<1e-20)tail[1]=0;
            room[pos&262143]=float(environment?.5*sum+feedback[environment]*.5*(tail[0]+tail[1]):0);
            ++pos;
            double wetL=0,wetR=0;
            studio.returns(.5*(l+r),wetL,wetR);
            studio.monitor(.5*master*(l+r+wetL+wetR));
            l=(multi?0:l)+wetL+roomL*(.48*tap(early)+tail[0]);
            r=(multi?0:r)+wetR+roomR*(.48*tap(early+wide)+tail[1]);
            peak=std::max(peak,master*std::max({std::abs(sum),std::abs(l),std::abs(r)}));
            l*=master;r*=master;studio.limit(l,r);
            out[multi?8:0][t]=float(std::tanh(l));out[multi?9:1][t]=float(std::tanh(r));
        }
        a[stepMeter]=running?1+int(std::fmod(std::max(0.,phase),26880)):0;
        if(frames){
            double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
            cpuAvg+=.05*(100*elapsed*rate/frames-cpuAvg);
            peakHold=std::max(peak,peakHold*std::exp(-2.0*frames/rate));
            meterFrames-=int(frames);
            if(meterFrames<=0){
                meterFrames=int(rate/15);
                a[cpuMeter]=float(std::round(cpuAvg*10)*.1);a[peakMeter]=float(peakHold);
                a[modeMeter]=0;
                for(int b=0;b<slots(a);b++)for(int group=0;group<4;group++){
                    int code=0;
                    for(int j=0;j<4;j++){
                        auto& m=voices[b].bank[4*group+j];
                        double energy=m.v*m.v+m.x*m.x;
                        if(energy>1e-10)a[modeMeter]++;
                        code|=int(std::min(63.,63*std::sqrt(std::sqrt(energy))))<<(j*6);
                    }
                    a[band(b)+group]=float(code);
                }
            }
        }
    }
};
