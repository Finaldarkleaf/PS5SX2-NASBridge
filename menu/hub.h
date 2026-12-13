// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "nb_library.h"
#include "nb_state.h"
namespace hub {
inline std::string resume;
inline const char* sorts[]={"Title A-Z","Region","Largest first","Most played"};
inline std::string fold(std::string s) {
    for(char& c:s) if(c>='A' && c<='Z') c+=32;
    return s;
}
struct Details {
    std::string developer,publisher,genre,year,languages;
};
inline std::string trim(std::string s) {
    s.erase(0,s.find_first_not_of(" \r\n\t"));
    s.erase(s.find_last_not_of(" \r\n\t")+1);
    return s;
}
inline std::vector<std::string> split(const std::string& s,char sep) {
    std::vector<std::string> out;
    size_t pos=0;
    for(;;) {
        auto end=s.find(sep,pos);
        out.push_back(trim(s.substr(pos,end-pos)));
        if(end==std::string::npos) return out;
        pos=end+1;
    }
}
inline std::vector<std::string> languages(const std::string& raw) {
    static const std::unordered_map<std::string,std::string> names={
        {"en","English"},{"ja","Japanese"},{"fr","French"},{"de","German"},{"es","Spanish"},
        {"it","Italian"},{"pt","Portuguese"},{"nl","Dutch"},{"ko","Korean"},{"zh","Chinese"},
        {"ru","Russian"},{"sv","Swedish"},{"no","Norwegian"},{"da","Danish"},{"fi","Finnish"},
        {"pl","Polish"},{"cs","Czech"},{"hu","Hungarian"},{"ar","Arabic"},{"tr","Turkish"},
        {"el","Greek"},{"he","Hebrew"},{"th","Thai"},{"ca","Catalan"},{"hr","Croatian"}};
    std::vector<std::string> out;
    for(auto& tag:split(raw,',')) {
        auto it=names.find(fold(tag));
        if(it!=names.end() && std::find(out.begin(),out.end(),it->second)==out.end()) out.push_back(it->second);
    }
    if(out.empty()) out.push_back("Unknown");
    return out;
}
inline void cycle(std::string& value,const std::vector<std::string>& options,int dir) {
    auto at=std::find(options.begin(),options.end(),value);
    int pos=at==options.end()?0:int(at-options.begin())+1;
    int n=int(options.size())+1;
    pos=(pos+dir+n)%n;
    value=pos?options[pos-1]:"";
}
struct Discovery {
    std::string region,language,preferred;
    bool added=false,manual=false,scanned=false;
    int page=0;
    std::string history="/data/PCSX2/nasbridge-seen.dat";
    std::vector<std::string> regions,langs;
    std::unordered_map<std::string,Details> metadata;
    std::vector<std::vector<std::string>> areas,speech;
    std::vector<unsigned long long> batch;
    void read(const char* path) {
        FILE* f=std::fopen(path,"rb");
        if(!f) return;
        char line[2048];
        while(std::fgets(line,sizeof(line),f)) {
            auto v=split(line,'\t');
            if(v.size()>=5 && !v[0].empty() && v[0][0]!='#')
                metadata[fold(v[0])]={v[1],v[2],v[3],v[4],v.size()>5?v[5]:""};
        }
        std::fclose(f);
    }
    const Details& details(const std::string& serial)const {
        static const Details empty{};
        auto it=metadata.find(fold(serial));
        return it==metadata.end()?empty:it->second;
    }
    template<class Game> bool search(const Game& g,const std::string& q)const {
        const auto& meta=details(g.serial);
        auto contains=[](const std::string& s,const std::string& term){return fold(s).find(term)!=std::string::npos;};
        auto colon=q.find(':');
        if(colon!=std::string::npos) {
            auto key=q.substr(0,colon),term=trim(q.substr(colon+1));
            if(term.empty()) return false;
            if(key=="dev" || key=="developer") return contains(meta.developer,term);
            if(key=="pub" || key=="publisher") return contains(meta.publisher,term);
            if(key=="title") return contains(g.title,term);
            if(key=="serial") return contains(g.serial,term);
        }
        return contains(g.title,q)||contains(g.file,q)||contains(g.serial,q)||
               contains(meta.developer,q)||contains(meta.publisher,q);
    }
    bool filtered()const{return added || !region.empty() || !language.empty();}
    void clear(){added=false;region.clear();language.clear();}
    std::string caption(std::string name)const {
        if(added) name="Recently added";
        if(!region.empty()) name+=" / "+region;
        if(!language.empty()) name+=" / "+language;
        return name;
    }
    bool has(int i,const std::string& r)const {
        return std::find(areas[i].begin(),areas[i].end(),r)!=areas[i].end();
    }
    bool matches(int i)const {
        return (!added || batch[i]>1) && (region.empty() || has(i,region)) &&
            (language.empty() || std::find(speech[i].begin(),speech[i].end(),language)!=speech[i].end());
    }
    template<class Entries> bool scan(const Entries& all,nblib::Library& db) {
        if(scanned && batch.size()==all.size()) return true;
        scanned=true;
        nbindex::Map seen;
        struct stat st{};
        bool ok=stat(history.c_str(),&st)==0?nbindex::load(history,seen):errno==ENOENT;
        unsigned long long generation=1;
        for(auto& [id,value]:seen) {
            unsigned long long v=0;
            if(std::sscanf(value.c_str(),"%llu",&v)!=1 || v>1000000000) ok=false;
            generation=std::max(generation,v+1);
        }
        batch.resize(all.size());areas.resize(all.size());speech.resize(all.size());
        std::unordered_set<std::string> rs,ls;
        bool changed=false;
        for(auto& e:all) {
            auto& g=e.game;int i=e.index;
            auto [it,fresh]=seen.emplace(db.id(g.path),std::to_string(generation));
            changed|=fresh;
            batch[i]=1;
            if(ok) std::sscanf(it->second.c_str(),"%llu",&batch[i]);
            areas[i]=split(g.region.empty()?"Unknown":g.region,',');
            speech[i]=languages(g.extra+","+details(g.serial).languages);
            for(auto& r:areas[i]) if(!r.empty()) rs.insert(r);
            for(auto& l:speech[i]) ls.insert(l);
        }
        regions.assign(rs.begin(),rs.end());langs.assign(ls.begin(),ls.end());
        std::sort(regions.begin(),regions.end());std::sort(langs.begin(),langs.end());
        return ok && (!changed || nbindex::save(history,seen));
    }
};
struct Home : Discovery {
    std::string file="/data/PCSX2/nasbridge-collections.dat";
    nbindex::Map data;
    std::vector<std::string> names;
    std::unordered_map<std::string,std::vector<int>> versions;
    std::string active,note;
    int sort=0,row=0,pick=0,count=0;
    unsigned long long bytes=0,seconds=0;
    int favourites=0,playedCount=0;
    std::vector<std::pair<unsigned long long,std::string>> leaders;
    std::string overrideFor(const std::string& title)const {
        auto it=data.find("region/"+fold(title));
        return it==data.end()?std::string():it->second;
    }
    bool setRegion(const std::string& title,const std::string& value) {
        if(title.empty()) return false;
        auto next=data;auto key="region/"+fold(title);
        if(value.empty()) next.erase(key);
        else {next[key]=value;next["group"]="1";}
        if(!commit(std::move(next))) return false;
        if(!value.empty()) grouped=true;
        return true;
    }
    bool grouped=false,open=false,locked=false;
    void load() {
        read("/data/PCSX2/nasbridge-metadata.tsv");
        struct stat st{};
        if(stat(file.c_str(),&st)) {locked=errno!=ENOENT;return;}
        if(!nbindex::load(file,data)) {locked=true;return;}
        for(auto& [key,val]:data) {
            if(key=="sort" && val.size()==1 && val[0]>='0' && val[0]<='3') sort=val[0]-'0';
            if(key=="preferred") preferred=val;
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
        if(!scan(all,db)) note="Could not update first-seen history";
        versions.clear();leaders.clear();favourites=playedCount=count=0;bytes=seconds=0;
        std::vector<bool> show(all.size());
        std::vector<nblib::Stat> stats(all.size());
        std::vector<std::string> titles(all.size());
        for(auto& e:all) {
            auto& g=e.game;
            int i=e.index;
            auto st=stats[i]=db.get(g.path);
            titles[i]=fold(g.title);
            if(g.hidden && !hidden) continue;
            favourites+=st.favourite;playedCount+=st.order!=0;
            if(st.seconds && (leaders.size()<5 || st.seconds>=leaders.back().first)) {
                leaders.emplace_back(st.seconds,g.title);
                std::sort(leaders.begin(),leaders.end(),[](const auto& a,const auto& b){
                    return a.first!=b.first?a.first>b.first:a.second<b.second;
                });
                if(leaders.size()>5) leaders.pop_back();
            }
            ++count;bytes+=g.bytes;seconds+=st.seconds;
            show[i]=(db.view!=nblib::ContinuePlaying || nbstate::resumable(g.serial)) && matches(i) && db.visible(st,g.file) && (active.empty() || data.count(key(active,db.id(g.path))));
        }
        std::sort(all.begin(),all.end(),[&](const auto& a,const auto& b) {
            int i=a.index,j=b.index;
            if(added && batch[i]!=batch[j]) return batch[i]>batch[j];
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
            if(!preferred.empty() && !manual) for(int i:v) if(has(i,preferred)) {selected=i;break;}
            auto specific=overrideFor(title);
            if(!specific.empty() && !manual) for(int i:v) if(has(i,specific)) {selected=i;break;}
            for(int i:v) show[i]=i==selected;
        }
        manual=false;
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
