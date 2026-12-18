#include "Scene.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
int main(){
    foundry::Renderer r;
    using Image=std::array<uint32_t,foundry::W*foundry::H>;
    for(int n:{20,1}){
        std::vector<Image> editors(n);
        for(int i=0;i<n;i++)r.open();
        auto start=std::chrono::steady_clock::now();
        for(int i=0;i<n;i++){
            foundry::Pose p;p.yaw+=i*.1f;
            p.body=(i%2)!=0;
            p.micDistance=3+147*i/19.f;p.micAngle=90*i/19.f;
            foundry::swing(p,.075f+.008f*i,.92f,false,false);
            foundry::Mesh mesh;
            mesh.build(p);
            if(mesh.triangles.size()*sizeof(foundry::Vertex)>640*1024)return 4;
            if(mesh.markerEnd<=mesh.markerBegin||mesh.articulation(mesh.markerBegin)!=(p.body?2:0))return 5;
            if(mesh.micBegin>=mesh.triangles.size()||mesh.articulation(mesh.micBegin)!=100+p.selected)return 6;
            if(!r.draw(p,editors[i].data()))return 1;
            if(std::count_if(editors[i].begin(),editors[i].end(),[](unsigned c){return c!=0;})<10000)return 2;
            if(i && editors[i]==editors[i-1])return 3;
        }
        foundry::Pose kit,group[13];
        kit.group=group;kit.count=13;
        for(auto& bell:group)bell.flash=bell.wavePower=1;
        foundry::Mesh rack;rack.build(kit);
        auto bytes=rack.triangles.size()*sizeof(foundry::Vertex);
        printf("13 simultaneous impacts %zu bytes\n",bytes);
        if(bytes>4096*1024||!r.draw(kit,editors[0].data()))return 7;
        for(int b=0;b<13;b++){
            auto range=rack.ranges[b];
            if(rack.articulation(range.lip)!=5*b||rack.articulation(range.start)!=5*b+2||
               rack.articulation(range.mic)!=100+b)return 8;
        }
        foundry::Renderer::Surface viewport;
        for(int width:{410,768,1024,512}){
            int height=width*foundry::H/foundry::W;
            std::vector<uint32_t> frame(width*height+1);
            frame.back()=0x12345678;
            if(!r.draw(kit,frame.data(),width,height,&viewport))return 9;
            if(frame.back()!=0x12345678||std::count_if(frame.begin(),frame.end(),[](auto c){return c!=0;})<width*height/20)return 10;
        }
        auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        printf("%s, %d views rendered in %.2f ms\n",r.backend,n,ms);
        for(int i=0;i<n;i++)r.close(i==0?&viewport:nullptr);
    }
}
