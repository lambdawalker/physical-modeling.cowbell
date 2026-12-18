#pragma once
#include <string>
#include <cstring>
#ifdef __linux__
#define Window X11Window
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#undef None
#endif
#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#include <ole2.h>
#elif defined(__APPLE__)
#include <dlfcn.h>
#endif
struct MidiDrag {
#ifdef __linux__
    Display* display=nullptr;
    Window source=0,target=0;
    std::string uri;
    bool accepted=false;
    int timeout=0;
    Atom atom(const char* name){return XInternAtom(display,name,False);}
    void close(){
        if(display)XCloseDisplay(display);
        display=nullptr;target=0;accepted=false;timeout=0;
    }
    ~MidiDrag(){close();}
    void start(const char* path){
        close();display=XOpenDisplay(nullptr);if(!display)return;
        source=XCreateSimpleWindow(display,DefaultRootWindow(display),0,0,1,1,0,0,0);
        uri="file://";
        for(auto p=(const unsigned char*)path;*p;p++){
            if(std::isalnum(*p)||std::strchr("/._-~",*p))uri+=char(*p);
            else{char hex[4];snprintf(hex,4,"%%%02X",*p);uri+=hex;}
        }
        uri+="\r\n";
        XSetSelectionOwner(display,atom("XdndSelection"),source,CurrentTime);
    }
    void send(const char* type,long flags=0,long xy=0,long time=0,long action=0){
        XEvent e{};auto& c=e.xclient;c.type=ClientMessage;c.window=target;c.format=32;c.message_type=atom(type);
        c.data.l[0]=source;c.data.l[1]=flags;c.data.l[2]=xy;c.data.l[3]=time;c.data.l[4]=action;
        XSendEvent(display,target,False,0,&e);XFlush(display);
    }
    void poll(){
        if(!display)return;
        while(XPending(display)){
            XEvent e{};XNextEvent(display,&e);
            if(e.type==ClientMessage){
                if(e.xclient.message_type==atom("XdndFinished")){close();return;}
                if(e.xclient.message_type==atom("XdndStatus"))accepted=e.xclient.data.l[1]&1;
            }
            if(e.type==SelectionRequest){
                auto& r=e.xselectionrequest;XEvent reply{};auto& s=reply.xselection;
                s.type=SelectionNotify;s.requestor=r.requestor;s.selection=r.selection;s.target=r.target;s.time=r.time;
                if(r.target==atom("text/uri-list")){
                    s.property=r.property?r.property:r.target;
                    XChangeProperty(display,r.requestor,s.property,r.target,8,PropModeReplace,(unsigned char*)uri.data(),uri.size());
                }
                XSendEvent(display,r.requestor,False,0,&reply);XFlush(display);
            }
        }
        if(timeout){if(!--timeout)close();return;}
        Window root,child,w=DefaultRootWindow(display),next=0;int x=0,y=0,u,v;unsigned state=0;
        while(XQueryPointer(display,w,&root,&child,&x,&y,&u,&v,&state)&&child){
            w=child;Atom type;int format;unsigned long n,rest;unsigned char* data=nullptr;
            XGetWindowProperty(display,w,atom("XdndAware"),0,1,False,AnyPropertyType,&type,&format,&n,&rest,&data);
            if(data)XFree(data);
            if(n){next=w;break;}
        }
        if(next!=target){
            if(target)send("XdndLeave");
            accepted=false;target=next;
            if(target)send("XdndEnter",5L<<24,atom("text/uri-list"));
        }
        if(state&Button1Mask){
            if(target)send("XdndPosition",0,(long(x)<<16)|(y&65535),CurrentTime,atom("XdndActionCopy"));
        }else if(target&&accepted){send("XdndDrop");timeout=300;}
        else{if(target)send("XdndLeave");close();}
    }
#else
#ifdef _WIN32
    struct Source : IDropSource {
        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** result) override{
            *result=nullptr;
            if(id!=IID_IUnknown&&id!=IID_IDropSource)return E_NOINTERFACE;
            *result=this;return S_OK;
        }
        ULONG STDMETHODCALLTYPE AddRef() override{return 2;}
        ULONG STDMETHODCALLTYPE Release() override{return 1;}
        HRESULT STDMETHODCALLTYPE QueryContinueDrag(BOOL cancel,DWORD keys) override{
            return cancel?DRAGDROP_S_CANCEL:keys&MK_LBUTTON?S_OK:DRAGDROP_S_DROP;
        }
        HRESULT STDMETHODCALLTYPE GiveFeedback(DWORD) override{return DRAGDROP_S_USEDEFAULTCURSORS;}
    };
    void start(const char* path){
        if(FAILED(OleInitialize(nullptr)))return;
        wchar_t file[2200]{};
        MultiByteToWideChar(CP_ACP,0,path,-1,file,2200);
        for(auto& c:file)if(c==47)c=92;
        PIDLIST_ABSOLUTE item=nullptr;
        if(SUCCEEDED(SHParseDisplayName(file,nullptr,&item,0,nullptr))){
            IShellFolder* parent=nullptr;PCUITEMID_CHILD child=nullptr;
            if(SUCCEEDED(SHBindToParent(item,IID_IShellFolder,(void**)&parent,&child))){
                IDataObject* data=nullptr;
                if(SUCCEEDED(parent->GetUIObjectOf(nullptr,1,&child,IID_IDataObject,nullptr,(void**)&data))){
                    Source source;DWORD result=0;DoDragDrop(data,&source,DROPEFFECT_COPY,&result);data->Release();
                }
                parent->Release();
            }
            CoTaskMemFree(item);
        }
        OleUninitialize();
    }
#elif defined(__APPLE__)
    void start(const char* path){
        using Id=void*;
        auto cls=(Id(*)(const char*))dlsym(RTLD_DEFAULT,"objc_getClass");
        auto sel=(Id(*)(const char*))dlsym(RTLD_DEFAULT,"sel_registerName");
        auto msg=dlsym(RTLD_DEFAULT,"objc_msgSend");
        if(!cls||!sel||!msg)return;
        auto get=(Id(*)(Id,Id))msg;
        auto app=get(cls("NSApplication"),sel("sharedApplication"));
        auto view=get(get(app,sel("keyWindow")),sel("contentView"));
        auto event=get(app,sel("currentEvent"));
        auto file=((Id(*)(Id,Id,const char*))msg)(cls("NSString"),sel("stringWithUTF8String:"),path);
        struct Rect {double x,y,w,h;};
        if(event&&view&&file)((signed char(*)(Id,Id,Id,Rect,signed char,Id))msg)(
            view,sel("dragFile:fromRect:slideBack:event:"),file,{0,0,16,16},1,event);
    }
#endif
    void poll(){}
#endif
};
#ifdef __linux__
#undef Window
#endif
