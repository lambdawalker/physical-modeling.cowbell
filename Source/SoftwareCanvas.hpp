// SPDX-License-Identifier: MIT
#pragma once
// Per-window software renderer shared by SDL and the portable VST3 editor.
struct SoftwareCanvas {
    static constexpr unsigned accent=0xffac65,cream=0xf8eddf,gray=0xb8b4b0;
    double density=1;
    int pixel(double v){return int(std::lround(v*density));}
    template<class T>struct Buffer {
        std::vector<T> data;
        int w=0,h=0;
        void resize(int width,int height){
            w=width;h=height;data.resize(size_t(w)*h);
        }
        T* operator[](int y){return data.data()+size_t(y)*w;}
    };
    Buffer<uint32_t> screen,under;
    Buffer<float> depth;
    Buffer<int8_t> picks;

    struct Face {
        stbtt_fontinfo info{};
        struct Glyph{int x,y,w,h;double advance;std::vector<unsigned char> mask;};
        Glyph glyphs[95];
        int size;
        Face(const unsigned char* data,int points):size(points){stbtt_InitFont(&info,data,0);}
        void rebuild(double density){
            float scale=stbtt_ScaleForMappingEmToPixels(&info,float(size*density));
            for(int i=0;i<95;i++){
                Glyph& g=glyphs[i];int right,bottom,advance;
                stbtt_GetCodepointBitmapBox(&info,i+32,scale,scale,&g.x,&g.y,&right,&bottom);
                g.w=right-g.x;g.h=bottom-g.y;
                stbtt_GetCodepointHMetrics(&info,i+32,&advance,nullptr);
                g.advance=advance*scale;
                g.mask.resize(g.w*g.h);
                if(!g.mask.empty())stbtt_MakeCodepointBitmap(&info,g.mask.data(),g.w,g.h,g.w,scale,scale,i+32);
            }
        }
    };
    Face regular{regularFont,14},heavy{heavyFont,16};
    Mesh mesh;
    void rect(int x,int y,int w,int h,unsigned color){
        int x0=pixel(x),x1=pixel(x+w),y1=pixel(y+h);
        for(int j=pixel(y);j<y1;j++)std::fill(screen[j]+x0,screen[j]+x1,color);
    }
    void text(int x,int y,const char* s,unsigned color,bool strong=false){
        double cursor=x*density;
        int baseline=pixel(y);
        for(;*s;s++){
            if(*s<32||*s>126)continue;
            auto& g=(strong?heavy:regular).glyphs[*s-32];
            int start=int(std::lround(cursor))+g.x;
            for(int j=0;j<g.h;j++){
                int py=baseline+g.y+j;
                if(py<0||py>=screen.h)continue;
                for(int i=0;i<g.w;i++){
                    unsigned a=g.mask[j*g.w+i];
                    if(!a||start+i<0||start+i>=screen.w)continue;
                    auto& p=screen[py][start+i];unsigned v=0;
                    for(int b=0;b<24;b+=8)v|=((((p>>b)&255)*(255-a)+((color>>b)&255)*a)/255)<<b;
                    p=v;
                }
            }
            cursor+=g.advance;
        }
    }
    // Small depth-buffered viewport. The same projected mesh drives drawing and picking.
    void scene(const Pose& pose){
        mesh.build(pose);
        int width=pixel(W),height=pixel(H),ox=pixel(10),oy=pixel(54);
        depth.resize(width,height);picks.resize(width,height);
        for(auto& v:mesh.triangles){v.x*=float(density);v.y*=float(density);}
        for(int y=0;y<height;y++){std::fill_n(depth[y],width,1.f);std::fill_n(picks[y],width,-1);}
        for(unsigned i=0;i<mesh.triangles.size();i+=3){
            auto a=mesh.triangles[i],b=mesh.triangles[i+1],c=mesh.triangles[i+2];
            float det=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
            if(fabsf(det)<.001f)continue;
            int x0=std::max(0,int(width/2+std::min({a.x,b.x,c.x})));
            int x1=std::min(width-1,int(width/2+std::max({a.x,b.x,c.x})));
            int y0=std::max(0,int(height/2-std::max({a.y,b.y,c.y})));
            int y1=std::min(height-1,int(height/2-std::min({a.y,b.y,c.y})));
            for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
                float dx=x-width/2-a.x,dy=height/2-y-a.y;
                float u=(dx*(c.y-a.y)-dy*(c.x-a.x))/det;
                float v=((b.x-a.x)*dy-(b.y-a.y)*dx)/det;
                if(u<0||v<0||u+v>1)continue;
                float z=a.z+u*(b.z-a.z)+v*(c.z-a.z);
                if(z>=depth[y][x])continue;
                depth[y][x]=z;picks[y][x]=mesh.articulation(i);
                unsigned rgb=0;
                for(int k=0;k<24;k+=8)rgb=(rgb<<8)|unsigned(((a.color>>k)&255)*(1-u-v)+((b.color>>k)&255)*u+((c.color>>k)&255)*v);
                screen[y+oy][x+ox]=rgb;
            }
        }
    }
    void paint(Canvas canvas,Workshop& wk,Pose& pose,int active,bool threeD){
        if(screen.data.empty()||density!=canvas.scale()){
            density=canvas.scale();
            screen.resize(pixel(960),pixel(580));
            regular.rebuild(density);heavy.rebuild(density);
        }
        rect(0,0,960,580,0x161719);rect(0,54,530,354,0x242529);rect(530,54,430,354,0x1c1d20);
        if(threeD){
            wk.scene(pose);scene(pose);
        }
        else for(int i=0;i<2;i++){
            int x=22+i*250;
            bool lit=active==2*i||active==(i?1:3);
            rect(x,104,236,238,lit?accent:0x343639);
            rect(x,104,236,3,accent);
            text(x+22,213,i?"BODY":"MOUTH",lit?0x161719:cream,true);
            text(x+22,245,i?"High tap":"Low accent",lit?0x161719:gray);
        }
        text(22,33,"FOUNDRY",cream,true);
        int profile=int(wk.values()[6]);
        rect(153,10,243,34,0x303135);
        text(162,33,"<",accent,true);
        text(189,32,bells[profile].name,cream);
        text(373,33,">",accent,true);

        if(threeD)text(427,80,"Reset view",cream);
        text(20,397,threeD?"Drag to rotate    /    Scroll to zoom    /    Right-click to mute":"Click to play    /    Right-click to mute",gray);
        auto box=[&](int x,int y,int w,int h,unsigned c){rect(x,y,w,h,c);};
        auto label=[&](int x,int y,const char* s,unsigned c,bool bold){text(x,y,s,c,bold);};
        wk.draw(box,label,pose,active>=0&&active!=4,threeD);
        float alpha=wk.opacity();
        if(alpha>0){
            int x=pixel(145),y=pixel(Workshop::captionY);
            under.resize(pixel(385)-x,pixel(Workshop::captionY+32)-y);
            for(int i=0;i<under.h;i++)std::copy_n(screen[y+i]+x,under.w,under[i]);
            wk.caption(box,label);
            for(int i=0;i<under.h;i++)for(int j=0;j<under.w;j++){
                auto& px=screen[y+i][x+j];unsigned mixed=0;
                for(int shift=0;shift<24;shift+=8)
                    mixed|=unsigned(((px>>shift)&255)*alpha+((under[i][j]>>shift)&255)*(1-alpha)+.5f)<<shift;
                px=mixed;
            }
        }
    }
};
