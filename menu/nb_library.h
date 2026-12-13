// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "nb_index.h"
#include <algorithm>
#include <chrono>
#include <ctime>
#include <mutex>
#include <cerrno>
#include <cstring>
extern "C" unsigned long long nb_library_id();
namespace nblib {
enum View { All, Favourites, Recent, Most, Unplayed, Iso, Chd, ContinuePlaying, Count };
inline constexpr const char* names[]={"All games","Favourites","Recently played","Most played","Unplayed","ISO","CHD","Continue Playing"};
struct Stat { unsigned long long seconds=0, order=0; bool favourite=false; long long played=0; unsigned long long launches=0,tracked=0; };
inline std::string duration(unsigned long long seconds) {
    if(seconds<60) return std::to_string(seconds)+"s";
    return (seconds>=3600?std::to_string(seconds/3600)+"h ":"")+std::to_string(seconds/60%60)+"m";
}
inline int letter(const std::string& title) {
    for(unsigned char c:title) {
        if(c>='A' && c<='Z') return c-'A'+1;
        if(c>='a' && c<='z') return c-'a'+1;
        if(c!=' ' && c!='\'' && c!='"') break;
    }
    return 0;
}
template<class Games> int jump(const Games& games,int pos,int direction) {
    int first[27];std::fill_n(first,27,-1);
    for(int i=0;i<int(games.size());i++) {
        int l=letter(games[i].title);
        if(first[l]<0) first[l]=i;
    }
    int current=letter(games[pos].title);
    for(int step=1;step<=27;step++) {
        int i=first[(current+direction*step+27)%27];
        if(i>=0) return i;
    }
    return pos;
}
struct Library {
    int view=All, density=1;
    bool grid=false;
    std::string file="/data/PCSX2/nasbridge-library.dat", source;
    std::unordered_map<std::string,Stat> records;
    bool loaded=false,locked=false;
    unsigned long long sequence=0;
    std::string id(const std::string& path) const {
        return path.compare(0,10,"/nfs/@smb/")==0?source+path:path;
    }
    Stat get(const std::string& path) const {
        auto it=records.find(id(path));
        return it==records.end()?Stat{}:it->second;
    }
    void load() {
        if(loaded) return;
        loaded=true;
        source=std::to_string(nb_library_id());
        nbindex::Map data;
        struct stat st{};
        if(stat(file.c_str(),&st)!=0) {locked=errno!=ENOENT;return;}
        if(!nbindex::load(file,data)) {locked=true;return;}
        for(const auto& [key,value]:data) {
            if(key=="layout") {
                if(value.size()==5 && value[0]>='0' && value[0]<='5') {
                    grid=value[0]>='3';
                    density=(value[0]-'0')%3;
                }
                continue;
            }
            if(key=="view") {
                if(value.size()==1 && value[0]>='0' && value[0]<'0'+Count) view=value[0]-'0';
                continue;
            }
            Stat s;int fav=0;
            if(std::sscanf(value.c_str(),"%llu %llu %d %lld %llu %llu",&s.seconds,&s.order,&fav,&s.played,&s.launches,&s.tracked)<3) {locked=true;return;}
            s.favourite=fav!=0;
            sequence=std::max(sequence,s.order);
            records[key]=s;
        }
    }
    bool save() const {
        if(locked) return false;
        nbindex::Map data;
        data["layout"]=std::to_string(density+(grid?3:0))+" 0 0";
        data["view"]=std::to_string(view);
        for(const auto& [key,s]:records)
            if(s.order || s.favourite)
                data[key]=std::to_string(s.seconds)+" "+std::to_string(s.order)+(s.favourite?" 1 ":" 0 ")+std::to_string(s.played)+" "+std::to_string(s.launches)+" "+std::to_string(s.tracked);
        return nbindex::save(file,data);
    }
    bool toggle(const std::string& path) {
        auto& s=records[id(path)];
        s.favourite=!s.favourite;
        if(save()) return true;
        s.favourite=!s.favourite;return false;
    }
    bool visible(const Stat& s,const std::string& name) const {
        switch(view) {
            case Favourites:return s.favourite;
            case Recent:return s.order!=0;
            case Most:return s.order!=0;
            case Unplayed:return !s.order;
            case Iso:case Chd:{
                if(name.size()<4) return false;
                auto ext=name.substr(name.size()-4);
                for(char& c:ext) if(c>='A' && c<='Z') c+=32;
                return ext==(view==Iso?".iso":".chd");
            }
            default:return true;
        }
    }
    unsigned long long rank(const Stat& s) const {
        return (view==Recent || view==ContinuePlaying)?s.order:view==Most?s.seconds:0;
    }
};
inline Library& library(){static Library store;store.load();return store;}
struct Session {
    std::mutex mutex;
    using Clock=std::chrono::steady_clock;
    Clock::time_point last;
    Clock::duration remainder{};
    Stat* game=nullptr;
    bool running=false;
    unsigned pending=0;
    void start(const std::string& path) {
        if(path.empty()) return;
        auto& db=library();
        game=&db.records[db.id(path)];
        game->order=++db.sequence;
        ++game->launches;
        game->played=std::time(nullptr);
        if(!db.save()) std::printf("[NASBridge] Cannot save play history\n");
        running=true;last=Clock::now();
    }
    void tick(bool active,bool flush=false) {
        std::lock_guard guard(mutex);
        if(!game) return;
        auto now=Clock::now();
        auto elapsed=now-last;
        if(running && elapsed<std::chrono::seconds(10)) remainder+=elapsed;
        last=now;
        running=active;
        auto seconds=std::chrono::duration_cast<std::chrono::seconds>(remainder);
        remainder-=seconds;
        pending+=seconds.count();
        game->seconds+=seconds.count();game->tracked+=seconds.count();
        if(pending>=30 || (flush && pending)) {
            if(!library().save()) std::printf("[NASBridge] Cannot save playtime\n");
            pending=0;
        }
    }
};
inline Session& session(){static Session s;return s;}
}
