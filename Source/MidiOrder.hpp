// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>

// VST3 delivers notes and CC automation in separate queues. DPF combines
// at most 512 events per block, sometimes placing a CC after a later note.
// Resolve controllers before notes at a shared sample, preserving order
// within each group. The normal already-ordered path needs no copies.
template<class Event> struct MidiOrder {
    Event ordered[512];
    unsigned indices[512];
    const Event* prepare(const Event* events,unsigned count){
        if(count<2||count>512)return events;
        auto controller=[](const Event& e){
            return e.size>=3&&(e.data[0]&240)==176&&e.data[1]<120;
        };
        auto earlier=[&](unsigned i,unsigned j){
            const auto& a=events[i];const auto& b=events[j];
            if(a.frame!=b.frame)return a.frame<b.frame;
            if(controller(a)!=controller(b))return controller(a);
            return i<j;
        };
        unsigned k=1;
        while(k<count&&!earlier(k,k-1))++k;
        if(k==count)return events;
        for(unsigned i=0;i<count;i++)indices[i]=i;
        std::sort(indices,indices+count,earlier);
        for(unsigned i=0;i<count;i++)ordered[i]=events[indices[i]];
        return ordered;
    }
};
