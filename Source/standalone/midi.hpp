// SPDX-License-Identifier: MIT
// Native callbacks only queue short MIDI events for the UI thread.
void postNote(int note,int velocity,int channel=0){
    if(!velocity)return;
    SDL_Event ev{};
    ev.type=SDL_USEREVENT;
    ev.user.code=((channel&15)<<14)|(note<<7)|velocity;
    SDL_PushEvent(&ev);
}
void postControl(int s,int k,int v){
    SDL_Event ev{};ev.type=SDL_USEREVENT+1;ev.user.code=(s&255)|((k&127)<<8)|((v&127)<<16);SDL_PushEvent(&ev);
}
#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
static std::vector<HMIDIIN> inputs;
void CALLBACK incoming(HMIDIIN,UINT msg,DWORD_PTR,DWORD_PTR data,DWORD_PTR){
    if(msg==MIM_DATA&&((data&240)==176||(data&240)==208||(data&240)==160))postControl(data,data>>8,data>>16);
    if(msg==MIM_DATA && (data&240)==144)postNote((data>>8)&127,(data>>16)&127,data&15);
}
void openMidi(){
    for(UINT i=0;i<midiInGetNumDevs();i++){
        HMIDIIN d{};
        if(!midiInOpen(&d,i,(DWORD_PTR)incoming,0,CALLBACK_FUNCTION)){
            inputs.push_back(d);midiInStart(d);
        }
    }
}
void closeMidi(){for(auto d:inputs){midiInStop(d);midiInClose(d);}}
void pollMidi(){}
#elif defined(__APPLE__)
#include <dlfcn.h>
static unsigned client,port;
static void* midiLib;
static int (*disposeClient)(unsigned);
void incoming(const void* list,void*,void*){
    const auto* data=(const unsigned char*)list;
    unsigned count;memcpy(&count,data,4);data+=4;
    for(unsigned k=0;k<count;k++){
        unsigned short n;memcpy(&n,data+8,2);data+=10;
        for(unsigned i=0;i<n;){
            auto status=data[i++];
            if(status<128 || status>=240)continue;
            unsigned len=(status&224)==192?1:2;
            if((status&240)==144 && i+1<n)postNote(data[i],data[i+1],status&15);
            if(i+len<=n&&((status&240)==176||(status&240)==208||(status&240)==160))
                postControl(status,data[i],len==2?data[i+1]:0);
            i+=len;
        }
        data+=n;
#if defined(__arm64__) || defined(__aarch64__)
        data=(const unsigned char*)((uintptr_t(data)+3)&~uintptr_t(3));
#endif
    }
}
void openMidi(){
    midiLib=dlopen("/System/Library/Frameworks/CoreMIDI.framework/CoreMIDI",RTLD_NOW);
    if(!midiLib)return;
    auto create=(int(*)(const void*,void*,void*,unsigned*))dlsym(midiLib,"MIDIClientCreate");
    auto input=(int(*)(unsigned,const void*,decltype(&incoming),void*,unsigned*))dlsym(midiLib,"MIDIInputPortCreate");
    auto count=(size_t(*)())dlsym(midiLib,"MIDIGetNumberOfSources");
    auto get=(unsigned(*)(size_t))dlsym(midiLib,"MIDIGetSource");
    auto connect=(int(*)(unsigned,unsigned,void*))dlsym(midiLib,"MIDIPortConnectSource");
    disposeClient=(int(*)(unsigned))dlsym(midiLib,"MIDIClientDispose");
    auto string=(void*(*)(void*,const char*,unsigned))dlsym(midiLib,"CFStringCreateWithCString");
    auto release=(void(*)(void*))dlsym(midiLib,"CFRelease");
    if(!(create&&input&&count&&get&&connect&&disposeClient&&string&&release))return;
    auto name=string(nullptr,"Foundry",0x08000100);
    if(!create(name,nullptr,nullptr,&client)&&!input(client,name,incoming,nullptr,&port))
        for(size_t i=0;i<count();i++)connect(port,get(i),nullptr);
    release(name);
}
void closeMidi(){if(client)disposeClient(client);}
void pollMidi(){}
#else
#include <alsa/asoundlib.h>
static snd_seq_t* seq;
void openMidi(){
    if(snd_seq_open(&seq,"default",SND_SEQ_OPEN_INPUT,SND_SEQ_NONBLOCK)<0){seq=nullptr;return;}
    snd_seq_set_client_name(seq,"Foundry");
    int port=snd_seq_create_simple_port(seq,"Campana",SND_SEQ_PORT_CAP_WRITE|SND_SEQ_PORT_CAP_SUBS_WRITE,SND_SEQ_PORT_TYPE_APPLICATION);
    snd_seq_client_info_t* c;snd_seq_client_info_alloca(&c);
    snd_seq_port_info_t* p;snd_seq_port_info_alloca(&p);
    snd_seq_client_info_set_client(c,-1);
    while(snd_seq_query_next_client(seq,c)>=0){
        int id=snd_seq_client_info_get_client(c);
        if(id<=0||id==snd_seq_client_id(seq))continue;
        snd_seq_port_info_set_client(p,id);snd_seq_port_info_set_port(p,-1);
        while(snd_seq_query_next_port(seq,p)>=0)
            if((snd_seq_port_info_get_type(p)&SND_SEQ_PORT_TYPE_HARDWARE) &&
               (snd_seq_port_info_get_capability(p)&SND_SEQ_PORT_CAP_SUBS_READ))
                snd_seq_connect_from(seq,port,id,snd_seq_port_info_get_port(p));
    }
}
void pollMidi(){
    snd_seq_event_t* e;
    if(seq)for(int i=0;i<128&&snd_seq_event_input(seq,&e)>=0;i++){
        if(e->type==SND_SEQ_EVENT_NOTEON)postNote(e->data.note.note,e->data.note.velocity,e->data.note.channel);
        if(e->type==SND_SEQ_EVENT_CONTROLLER)postControl(176|(e->data.control.channel&15),e->data.control.param,e->data.control.value);
        if(e->type==SND_SEQ_EVENT_CHANPRESS)postControl(208,e->data.control.value,0);
        if(e->type==SND_SEQ_EVENT_KEYPRESS)postControl(160,e->data.note.note,e->data.note.velocity);
        snd_seq_free_event(e);
    }
}
void closeMidi(){if(seq)snd_seq_close(seq);}
#endif
