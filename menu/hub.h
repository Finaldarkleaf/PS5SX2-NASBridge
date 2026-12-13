// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "nb_library.h"
namespace hub {
inline std::string resume;
inline const char* sorts[]={"Title A-Z","Region","Largest first","Most played"};
inline std::string fold(std::string s) {
    for(char& c:s) if(c>='A' && c<='Z') c+=32;
    return s;
}
struct Home {
    std::string file="/data/PCSX2/nasbridge-collections.dat";
    nbindex::Map data;
    std::vector<std::string> names;
    std::unordered_map<std::string,std::vector<int>> versions;
    std::string active,note;
    int sort=0,row=0,pick=0,count=0;
    unsigned long long bytes=0,seconds=0;
    bool grouped=false,open=false,locked=false;
    void load() {
        struct stat st{};
        if(stat(file.c_str(),&st)) {locked=errno!=ENOENT;return;}
        if(!nbindex::load(file,data)) {locked=true;return;}
        for(auto& [key,val]:data) {
            if(key=="sort" && val.size()==1 && val[0]>='0' && val[0]<='3') sort=val[0]-'0';
            if(key=="group") grouped=val=="1";
            if(key[0]=='@') names.push_back(key.substr(1));
        }
        std::sort(names.begin(),names.end());
    }
    std::string current()const {return names.empty()?"":names[pick];}
    std::string key(const std::string& name,const std::string& id)const {
        return std::to_string(name.size())+":"+name+id;
    }
    bool commit(nbindex::Map next) {
        if(locked || !nbindex::save(file,next)) {note="Could not save collections";return false;}
        data.swap(next);return true;
    }
    bool create(std::string name,const std::string& id) {
        name.erase(0,name.find_first_not_of(" \t"));
        name.erase(name.find_last_not_of(" \t")+1);
        if(name.empty() || name.size()>120 || data.count("@"+name)) {note="Choose a unique collection name";return false;}
        auto next=data;
        next["@"+name]="1";
        if(!id.empty()) next[key(name,id)]="1";
        if(!commit(std::move(next))) return false;
        names.push_back(name);pick=int(names.size())-1;note="Collection created";
        return true;
    }
    bool toggle(const std::string& id) {
        if(names.empty() || id.empty()) return false;
        auto next=data;
        auto k=key(current(),id);
        if(!next.erase(k)) next[k]="1";
        return commit(std::move(next));
    }
    bool preference(bool group,int order) {
        auto next=data;
        next["group"]=group?"1":"0";next["sort"]=std::to_string(order);
        if(!commit(std::move(next))) return false;
        grouped=group;sort=order;return true;
    }
    template<class Entries>
    std::vector<bool> prepare(Entries& all,nblib::Library& db,int keep,bool hidden) {
        versions.clear();count=0;bytes=seconds=0;
        std::vector<bool> show(all.size());
        std::vector<nblib::Stat> stats(all.size());
        std::vector<std::string> titles(all.size());
        for(auto& e:all) {
            auto& g=e.game;
            int i=e.index;
            auto st=stats[i]=db.get(g.path);
            titles[i]=fold(g.title);
            if(g.hidden && !hidden) continue;
            ++count;bytes+=g.bytes;seconds+=st.seconds;
            show[i]=db.visible(st,g.file) && (active.empty() || data.count(key(active,db.id(g.path))));
        }
        std::sort(all.begin(),all.end(),[&](const auto& a,const auto& b) {
            int i=a.index,j=b.index;
            auto x=db.rank(stats[i]),y=db.rank(stats[j]);
            if(x!=y) return x>y;
            if(sort==1 && a.game.region!=b.game.region) return a.game.region<b.game.region;
            if(sort==2 && a.game.bytes!=b.game.bytes) return a.game.bytes>b.game.bytes;
            if(sort==3 && stats[i].seconds!=stats[j].seconds) return stats[i].seconds>stats[j].seconds;
            return titles[i]!=titles[j]?titles[i]<titles[j]:i<j;
        });
        for(auto& e:all) if(show[e.index] && !titles[e.index].empty())
            versions[titles[e.index]].push_back(e.index);
        if(grouped) for(auto& [title,v]:versions) {
            int selected=std::find(v.begin(),v.end(),keep)!=v.end()?keep:v.front();
            for(int i:v) show[i]=i==selected;
        }
        return show;
    }
};
inline Home& home(){static Home h;static bool once=(h.load(),true);(void)once;return h;}
template<class Path> int latest(Path path) {
    int result=0;
    struct timespec best{};
    for(int i=1;i<=10;++i) {
        struct stat st{};
        if(stat(path(i).c_str(),&st) || !S_ISREG(st.st_mode) || st.st_size<=0) continue;
        if(!result || st.st_mtim.tv_sec>best.tv_sec ||
           (st.st_mtim.tv_sec==best.tv_sec && st.st_mtim.tv_nsec>best.tv_nsec)) {
            best=st.st_mtim;result=i;
        }
    }
    return result;
}
}
