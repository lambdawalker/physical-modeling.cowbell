#include "voice.inc"
#include <array>
#include <cassert>
#include <cstring>
#include "Storage.hpp"
#include "mesh.inc"
// No native drag or display is needed to exercise the shared input mapping.
struct MidiDrag { void start(const char*){} };
#include "Panel.hpp"

int main(){
    Workshop w;
    w.a[slotsId]=maxSlots;
    auto endpoints=[&](int id,int left,int right,int y){
        assert(w.at(left,y)==id&&w.at(right,y)==id);
        auto c=spec(id);
        assert(std::abs(w.slider(id,left)-c.low)<.0001);
        assert(std::abs(w.slider(id,right)-c.high)<.0001);
    };
    for(w.bell=0;w.bell<maxSlots;w.bell++){
        for(w.page=0;w.page<12;w.page++){
            if(w.page==6)continue;
            for(int j=0;j<7;j++){
                int y=119+46*j;
                if(!w.page){
                    endpoints(w.base()+rows[j],555,777,y);
                    endpoints(w.base()+variations[j],819,936,y);
                    continue;
                }
                int i=w.id(j);
                assert(!meter(i));
                if(discrete(i))continue;
                for(int p=0;p<(w.page==1?bellCount:1);p++){
                    w.values()[6]=p;
                    endpoints(i,555,935,y);
                }
            }
        }
    }
}
