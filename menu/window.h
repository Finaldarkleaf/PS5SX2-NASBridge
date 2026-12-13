// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <vector>
#include <string>
#include <mutex>
#include <algorithm>
namespace shelfcache {
inline constexpr int radius=20;
inline std::mutex guard;
inline int refresh=-1, report=-1;
inline std::string status;
inline void queue(int i) {
    std::lock_guard lock(guard);
    if(refresh<0) {refresh=report=i;status="Refreshing cover...";}
}
inline std::string message(int i) {
    std::lock_guard lock(guard);
    return report==i?status:refresh>=0?"Another refresh is running":"";
}
inline std::vector<int> order;
inline std::vector<unsigned> stages;
inline std::vector<int> near(const std::vector<int>& ids,int selected,int scroll) {
    std::vector<int> out;
    out.reserve(2*radius+20);
    auto add=[&](int pos){
        if(pos>=0 && pos<int(ids.size()) && std::find(out.begin(),out.end(),ids[pos])==out.end())
            out.push_back(ids[pos]);
    };
    for(int d=0;d<=radius;d++) {
        add(selected+d);add(selected-d);
        if(d<=8) {add(scroll+d);add(scroll-d);}
    }
    return out;
}
inline void request(std::vector<int> next,int count) {
    std::lock_guard lock(guard);
    stages.resize(count);
    for(int i:order)
        if(i<count && std::find(next.begin(),next.end(),i)==next.end()) stages[i]=0;
    order=std::move(next);
}
inline int pick(unsigned& stage) {
    for(stage=0;stage<3;stage++)
        for(int i:order)
            if(stages[i]==stage) return i;
    return -1;
}
}
