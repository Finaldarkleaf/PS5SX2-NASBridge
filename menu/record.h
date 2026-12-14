// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <cstdio>
#include <map>
#include <mutex>
#include <string>
namespace nbra {
inline std::atomic<int> toast{0};
inline std::atomic<unsigned> changes{0};
struct Record {
    unsigned earned=0,total=0,score=0,points=0;
    std::string recent;
    std::string percent() const {
        if(!total) return {};
        unsigned n=unsigned((10000ULL*earned+total/2)/total);
        return std::to_string(n/100)+"."+(n%100<10?"0":"")+std::to_string(n%100)+"%";
    }
};
inline std::mutex guard;
inline std::map<std::string,Record> records;
inline std::string key(const std::string& user,const std::string& serial) {
    if(user.empty() || serial.empty()) return {};
    unsigned long long h=14695981039346656037ULL;
    for(unsigned char c:user+"|"+serial) {
        if(c>='A' && c<='Z') c+=32;
        h=(h^c)*1099511628211ULL;
    }
    return "/data/PCSX2/nb-ra-"+std::to_string(h)+".txt";
}
inline Record lookup(const std::string& user,const std::string& serial) {
    auto path=key(user,serial);
    if(path.empty()) return {};
    std::lock_guard lock(guard);
    auto [it,fresh]=records.try_emplace(path);
    if(fresh) if(auto file=std::fopen(path.c_str(),"r")) {
        Record r; char line[1024]={};
        if(std::fgets(line,sizeof(line),file) &&
            std::sscanf(line,"%u %u %u %u",&r.earned,&r.total,&r.score,&r.points)==4 &&
            r.total && r.earned<=r.total && r.score<=r.points) {
            if(std::fgets(line,sizeof(line),file)) r.recent=line;
            it->second=r;
        }
        std::fclose(file);
    }
    return it->second;
}
inline void save(const std::string& user,const std::string& serial,Record r) {
    auto path=key(user,serial);
    if(path.empty() || !r.total) return;
    for(char& c:r.recent) if((unsigned char)c<32) c=' ';
    if(r.recent.size()>1000) r.recent.clear();
    auto prev=lookup(user,serial);
    if(prev.earned==r.earned && prev.total==r.total && prev.score==r.score &&
       prev.points==r.points && prev.recent==r.recent) return;
    std::lock_guard lock(guard);
    records[path]=r;
    if(auto file=std::fopen(path.c_str(),"w")) {
        std::fprintf(file,"%u %u %u %u\n%s",r.earned,r.total,r.score,r.points,r.recent.c_str());
        std::fclose(file);
    }
}
}
