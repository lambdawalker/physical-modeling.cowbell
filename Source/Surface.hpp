// SPDX-License-Identifier: MIT
#pragma once
#include <atomic>
#include <cstdint>

namespace foundry {
// Keep the contact independent of both the renderer and the MIDI note map.
// X crosses the wall. Y runs from the open lip to just below the clamp.
struct Contact {
    enum Face : unsigned char { classic, front, side };
    Face face=classic;
    unsigned char x=64,y=64;
    bool operator==(const Contact&) const =default;

    void control(int cc,unsigned char value){
        if(cc==20||cc==121){*this={};return;}
        if(cc==104)face=value<64?front:side;
        if(cc==102||cc==103){
            if(face==classic)face=front;
            (cc==102?x:y)=value;
        }
    }
    // Zero is the legacy stroke. Every other code fits exactly in a host float.
    unsigned pack() const {
        return face==classic?0:1u+x+128u*y+(face==side?16384u:0u);
    }
    static Contact unpack(unsigned code){
        if(!code||code>32768)return {};
        --code;
        return {code&16384?side:front, static_cast<unsigned char>(code&127),
                static_cast<unsigned char>((code>>7)&127)};
    }
};

// A click is a single event, never three controller writes racing a note.
// The editor sends the same action index used by the piano and the MIDI map.
struct SurfaceStrike {
    int action=0,velocity=0;
    Contact point;
    unsigned pack() const {return (point.pack()<<14)|(velocity<<7)|action;}
    static SurfaceStrike unpack(unsigned word){
        return {int(word&127),int((word>>7)&127),Contact::unpack(word>>14)};
    }
};

// One UI producer, one audio consumer. Drain at most one snapshot per block.
class Auditions {
    static constexpr unsigned capacity=32;
    static_assert(std::atomic<unsigned>::is_always_lock_free);
    unsigned queue[capacity]{};
    std::atomic<unsigned> head{0},tail{0};
public:
    bool push(SurfaceStrike event){
        unsigned end=tail.load(std::memory_order_relaxed);
        if(end-head.load(std::memory_order_acquire)>=capacity)return false;
        queue[end%capacity]=event.pack();
        tail.store(end+1,std::memory_order_release);
        return true;
    }
    template<class Play> void drain(Play play){
        unsigned begin=head.load(std::memory_order_relaxed);
        auto end=tail.load(std::memory_order_acquire);
        while(begin!=end)play(SurfaceStrike::unpack(queue[begin++%capacity]));
        head.store(end,std::memory_order_release);
    }
};
} // namespace foundry
