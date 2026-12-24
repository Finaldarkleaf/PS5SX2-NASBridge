// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <mutex>
#include <string>
#include <vector>
#include <cstdint>
#include <memory>
#include <algorithm>
namespace nb {
inline constexpr int width=1536,height=900;
struct Image { unsigned w=0,h=0; std::vector<uint32_t> pixels; };
inline std::atomic<int> corner{0},scale{1},shortcut{0},autosave{1};
inline std::atomic<unsigned> fps{0};
inline std::string gameTitle;
using Pixels=std::vector<uint32_t>;
inline std::shared_ptr<const Pixels> surface;
inline int scrollStart(int first,int row,int count) {
    if(count<=9 || row<0) return 0;
    if(first>count-9) first=count-9;
    if(row<first) return row;
    return row>=first+9 ? row-8 : first;
}
template<class Rows,class Enabled>
std::vector<int> cheatIndices(const Rows& rows,int filter,Enabled enabled) {
    std::vector<int> indices;
    for(int i=0;i<int(rows.size());++i)
        if(!filter || enabled(rows[i])==(filter==1)) indices.push_back(i);
    return indices;
}
inline bool restrictedOption(const std::string& key) {
    return key=="EmuCore/EnableCheats" || key=="PS5SX2/LoadButton1" ||
           key=="PS5SX2/LoadButton2" || key=="EmuCore/Speedhacks/EECycleRate" ||
           key=="EmuCore/Speedhacks/EECycleSkip";
}
inline constexpr int trackW=504, trackH=312;
inline std::atomic<int> pinCorner{3},pinScale{1};
struct Pins {
    std::vector<unsigned> ids;
    bool has(unsigned id) const {return std::find(ids.begin(),ids.end(),id)!=ids.end();}
    bool add(unsigned id) {
        if(!id || has(id) || ids.size()>=3) return false;
        ids.push_back(id);return true;
    }
    void drop(unsigned id) {ids.erase(std::remove(ids.begin(),ids.end(),id),ids.end());}
};
inline std::shared_ptr<const Pixels> trackSurface;
inline std::atomic<unsigned> trackRevision{0},flashRevision{0};
inline uint32_t grayscale(uint32_t c) {
    unsigned y=(77*(c&255)+150*((c>>8)&255)+29*((c>>16)&255))>>8;
    return (c&0xff000000u)|(y*0x10101u);
}
inline bool alphaBefore(const std::string& a,const std::string& b) {
    auto fold=[](unsigned char c){return c>='A' && c<='Z'?c+32:int(c);};
    return std::lexicographical_compare(a.begin(),a.end(),b.begin(),b.end(),
        [&](unsigned char x,unsigned char y){return fold(x)<fold(y);});
}
struct Progress {
    unsigned total=0,earned=0,points=0,score=0;
    bool warning=false;
    std::vector<int> visible;
    template<class List> void update(const List& list,int filter,int order=0) {
        *this=Progress{};
        for(int i=0;i<int(list.size());++i) {
            const auto& a=list[i];
            if(!a.points && a.title=="Warning: Unknown Emulator") {warning=true;continue;}
            ++total;points+=a.points;
            if(a.unlocked) {++earned;score+=a.points;}
            if(!filter || (filter==1 && !a.unlocked) || ((filter==2 || filter==3) && a.unlocked)) visible.push_back(i);
        }
        if(filter==3) std::stable_sort(visible.begin(),visible.end(),[&](int a,int b){
            return list[a].unlocked_at>list[b].unlocked_at;
        });
        else if(order) std::stable_sort(visible.begin(),visible.end(),[&](int a,int b){
            if(order==1 && list[a].points!=list[b].points) return list[a].points>list[b].points;
            return alphaBefore(list[a].title,list[b].title);
        });
    }
    unsigned basisPoints() const {return total?unsigned((10000ULL*earned+total/2)/total):0;}
    std::string percentage() const {
        unsigned n=basisPoints();
        return std::to_string(n/100)+"."+(n%100<10?"0":"")+std::to_string(n%100)+"%";
    }
    unsigned percent() const {return total?100*earned/total:0;}
};
struct Frame {
    int completion=-1;
    std::string unlockedAt;
    bool enabled[9]={},badge=false;
    std::string notice;
    int first=0,total=0;
    std::string title, scope, hint, status, label[9], value[9];
    std::string game,serial,time,performance,network,prev,next;
    bool states=false,confirm=false,restart[9]={};
    int selected=0;
};
inline Frame frame;
inline std::mutex lock;
inline std::atomic<bool> active{}, painted{};
inline std::atomic<unsigned> key{}, revision{};
inline int wrap(int i,int n) { return (i+n)%n; }
inline unsigned selectFallback(unsigned b) {
    return (b & 6u)==6u ? (b & ~6u) | 0x00100000u : b;
}
struct Pad {
    long long since=-1;
    unsigned last=0;
    bool block=false;
    bool poll(unsigned b,int trigger,long long now) {
        const int combo=shortcut.load();
        const bool held=combo==1?(b&16) && (trigger>128 || (b&256)):combo==2?(b&0x100000) && (b&1024):
            ((b & 0x0808u) == 0x0808u); // R1 + Options
        if(!held) since=-1;
        if(block) {
            if(!(b&0x10fffe) && trigger<64) block=false;
            last=b;
            return true;
        }
        if(active) {
            unsigned edge=b&~last&0xfcfe;
            last=b;
            if(edge && !(edge&(edge-1))) key.store(edge);
            return true;
        }
        if(!held) return false;
        if(since<0) since=now;
        if(now-since>=2000) {
            block=true;
            since=-1;
            key=0;
            active=true;
        }
        return true;
    }
};
}
