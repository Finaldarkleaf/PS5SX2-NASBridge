// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <vector>
#include <chrono>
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
inline std::vector<unsigned char> uploadRetries;
inline void retryUpload(int i) {
    std::lock_guard lock(guard);
    if(i<0 || size_t(i)>=stages.size() || uploadRetries[i]>=2 ||
       std::find(order.begin(),order.end(),i)==order.end()) return;
    ++uploadRetries[i];
    stages[i]=0;
}
inline int direction(int selected) {
    static int previous=-1, dir=1;
    if(previous>=0 && previous!=selected) dir=selected>previous?1:-1;
    previous=selected;
    return dir;
}
inline std::vector<int> near(const std::vector<int>& ids,int selected,int scroll,int dir=1) {
    std::vector<int> out;
    out.reserve(2*radius+20);
    auto add=[&](int pos){
        if(pos>=0 && pos<int(ids.size()) && std::find(out.begin(),out.end(),ids[pos])==out.end())
            out.push_back(ids[pos]);
    };
    for(int d=0;d<=radius;d++) {
        add(selected+dir*d);add(selected-dir*d);
        if(d<=4) {add(scroll+dir*d);add(scroll-dir*d);}
    }
    for(int d=radius+1;d<=radius+8;d++) add(selected+dir*d);
    return out;
}
inline size_t visibleCount=0;
inline void request(std::vector<int> next,int count,size_t visible=17) {
    std::lock_guard lock(guard);
    stages.resize(count);
    uploadRetries.resize(count);
    for(int i:order)
        if(i<count && std::find(next.begin(),next.end(),i)==next.end()) {stages[i]=0;uploadRetries[i]=0;}
    visibleCount=std::min(visible,next.size());
    order=std::move(next);
}
using Clock=std::chrono::steady_clock;
struct Downloads {
    std::vector<Clock::time_point> after;
    std::vector<unsigned char> failures;
    Clock::time_point offlineUntil{};
    explicit Downloads(int n):after(n),failures(n) {}
    bool available(int i,Clock::time_point now) const {
        return now>=offlineUntil && now>=after[i] && failures[i]<2;
    }
    void failed(int i,bool offline,Clock::time_point now) {
        ++failures[i];
        after[i]=now+std::chrono::seconds(3);
        if(offline) offlineUntil=now+std::chrono::seconds(10);
    }
};
inline int pick(unsigned& stage,const Downloads* downloads=nullptr) {
    // Complete local work in priority order. Defer network requests until last.
    size_t start=0;
    for(size_t end:{std::min(size_t(1),visibleCount),visibleCount,order.size()}) {
        for(stage=0;stage<2;stage++)
            for(size_t k=start;k<end;k++)
                if(stages[order[k]]==stage) return order[k];
        start=end;
    }
    stage=2;
    const auto now=Clock::now();
    for(int i:order)
        if(stages[i]==stage && (!downloads || downloads->available(i,now))) return i;
    return -1;
}
}
