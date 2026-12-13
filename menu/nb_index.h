// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cstdio>
#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <sys/stat.h>
namespace nbindex {
using Map=std::unordered_map<std::string,std::string>;
inline std::string key(const std::string& path,const struct stat& st,const std::string& source) {
    return std::to_string(st.st_size)+":"+std::to_string(st.st_ino)+":"+
        std::to_string(st.st_mtim.tv_sec)+":"+std::to_string(st.st_mtim.tv_nsec)+":"+
        std::to_string(source.size())+":"+source+path;
}
inline uint32_t hash(const std::string& data) {
    uint32_t h=2166136261u;
    for(unsigned char c:data) h=(h^c)*16777619u;
    return h;
}
inline bool load(const std::string& file,Map& out) {
    FILE* f=std::fopen(file.c_str(),"rb");
    if(!f) return false;
    Map tmp;
    uint32_t head[2]={};
    bool ok=std::fread(head,sizeof(head),1,f)==1 && head[0]==0x4e420001 && head[1]<=100000;
    size_t total=0;
    for(unsigned i=0;ok && i<head[1];++i) {
        uint32_t n[3]={};
        if(std::fread(n,sizeof(n),1,f)!=1 || !n[0] || n[0]>8192 || !n[1] || n[1]>128 ||
           (total+=n[0]+n[1])>32*1024*1024) {ok=false;break;}
        std::string k(n[0],0),v(n[1],0);
        ok=std::fread(k.data(),1,k.size(),f)==k.size() &&
           std::fread(v.data(),1,v.size(),f)==v.size() && hash(k+v)==n[2] &&
           tmp.emplace(k,v).second;
    }
    ok=ok && std::fgetc(f)==EOF && !std::ferror(f);
    std::fclose(f);
    if(ok) out.swap(tmp);
    return ok;
}
inline bool save(const std::string& file,const Map& rows) {
    if(rows.size()>100000) return false;
    const auto tmp=file+".tmp";
    FILE* f=std::fopen(tmp.c_str(),"wb");
    if(!f) return false;
    uint32_t head[]={0x4e420001,uint32_t(rows.size())};
    bool ok=std::fwrite(head,sizeof(head),1,f)==1;
    size_t total=0;
    for(const auto& [k,v]:rows) {
        if(!ok || k.empty() || k.size()>8192 || v.empty() || v.size()>128 ||
           (total+=k.size()+v.size())>32*1024*1024) {ok=false;break;}
        uint32_t n[]={uint32_t(k.size()),uint32_t(v.size()),hash(k+v)};
        ok=std::fwrite(n,sizeof(n),1,f)==1 && std::fwrite(k.data(),1,k.size(),f)==k.size() &&
           std::fwrite(v.data(),1,v.size(),f)==v.size();
    }
    if(std::fclose(f) || !ok || std::rename(tmp.c_str(),file.c_str())) {
        std::remove(tmp.c_str());return false;
    }
    return true;
}
struct Scan {
    std::unordered_set<std::string> seen;
    Map previous,current;
    std::vector<struct stat> metadata;
    std::string source;
    bool indexed=false, migrate=false;
    unsigned hits=0, misses=0;
    template<class Reader>
    std::string identify(const std::string& path,const struct stat& st,Reader read) {
        auto k=key(path,st,path.compare(0,10,"/nfs/@smb/")==0?source:"");
        auto it=previous.find(k);
        std::string value;
        if(it!=previous.end()) {++hits;value=it->second;}
        else {++misses;value=read();}
        if(!value.empty()) current.emplace(std::move(k),value);
        return value;
    }
};
}
