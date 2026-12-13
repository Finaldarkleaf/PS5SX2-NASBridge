// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdio>
#include <string>
#include <sys/stat.h>
#include <dirent.h>
#include <cstring>
#include <cerrno>
#include <ctime>
#include <unordered_map>
namespace nbstate {
inline bool prompt=false,manual=false,hasAuto=false,hasManual=false;
inline bool choose(bool wantManual,bool automaticFound,bool manualFound) {
    return wantManual?manualFound:automaticFound;
}
// Only accessed by the main (EE) thread. Restore at the same point as the slot hotkey.
struct ResumeGate {
    enum Action { Wait,Restore,Cancel,Timeout };
    bool armed=false;
    unsigned ticks=0,ready=0;
    Action tick(bool userAction,bool booted) {
        if(!armed) return Wait;
        if(userAction) {armed=false;return Cancel;}
        if(++ticks>=1800) {armed=false;return Timeout;}
        ready=booted?ready+1:0;
        if(ready<90) return Wait;
        armed=false;return Restore;
    }
};
inline ResumeGate gate;
inline unsigned checkFrames=0;
inline bool tracing=false;
inline void trace(const char* step,bool start=false) {
    if(!tracing && !start) return;
    if(FILE* f=std::fopen("/data/PCSX2/nasbridge-resume.log",start?"wb":"ab")) {
        std::fprintf(f,"%s\n",step);
        std::fclose(f);
    }
}
inline bool protect=false;
inline std::string directory;
inline std::string launched;
inline std::string recordPath() {return directory+"/nasbridge-last-auto.txt";}
inline std::string automatic(const std::string& slotOne) {
    if(!slotOne.ends_with(".01.p2s")) return {};
    return slotOne.substr(0,slotOne.size()-7)+".nb-auto.p2s";
}
inline bool valid(const std::string& file,struct stat& st) {
    return !file.empty() && !stat(file.c_str(),&st) && S_ISREG(st.st_mode) && st.st_size>0;
}
inline std::string alternate() {
    if(directory=="/data/PCSX2") return directory+"/savestates";
    if(directory=="/data/PCSX2/savestates") return "/data/PCSX2";
    return {};
}
inline void report(const std::string& step,bool start=false) {
    if(FILE* fp=std::fopen("/data/PCSX2/nasbridge-autosave.log",start?"wb":"ab")) {
        std::fprintf(fp,"%s\n",step.c_str());std::fclose(fp);
    }
}
inline bool verify(const std::string& file) {
    struct stat st{};
    if(!valid(file,st) || st.st_size<=16) return false;
    FILE* fp=std::fopen(file.c_str(),"rb");
    if(!fp) return false;
    char header[8]={};
    bool ok=std::fread(header,1,8,fp)==8 && std::memcmp(header,"OPS2STAT",8)==0;
    std::fclose(fp);
    return ok;
}
inline std::string locate(std::string dest,const std::string& alt) {
    if(dest.empty() || alt.empty()) return dest;
    std::string candidate=alt+"/"+dest.substr(dest.find_last_of('/')+1);
    struct stat x{},y{};
    if(valid(candidate,x) && (!valid(dest,y) || x.st_mtim.tv_sec>y.st_mtim.tv_sec ||
        (x.st_mtim.tv_sec==y.st_mtim.tv_sec && x.st_mtim.tv_nsec>y.st_mtim.tv_nsec)))
        return candidate;
    return dest;
}
inline bool exists(const std::string& dir,const std::string& serial,int kind=0) {
    if(serial.empty() || serial.find('/')!=std::string::npos) return false;
    DIR* d=opendir(dir.c_str());
    if(!d) return false;
    const auto prefix=serial+" (";
    bool found=false;
    while(auto* e=readdir(d)) {
        std::string name=e->d_name;
        if(!name.starts_with(prefix) || name.size()<prefix.size()+15 ||
            name.find_first_not_of("0123456789ABCDEFabcdef",prefix.size())!=prefix.size()+8) continue;
        auto tail=name.substr(prefix.size()+8);
        if(kind==1 && tail!=").nb-auto.p2s") continue;
        if(kind==2 && tail==").nb-auto.p2s") continue;
        if(tail!=").nb-auto.p2s" && !(tail.size()==8 && tail.ends_with(".p2s") &&
            tail.substr(0,2)==")." && tail.substr(2,2)>="01" && tail.substr(2,2)<="10" &&
            tail[3]>='0' && tail[3]<='9')) continue;
        struct stat st{};
        if(valid(dir+"/"+name,st)) {found=true;break;}
    }
    closedir(d);
    return found;
}
// The record is only a shelf hint. Boot always resolves the current serial and CRC again.
inline void remember(const std::string& image,const std::string& dest) {
    if(directory.empty() || image.empty() || !dest.starts_with(directory+"/")) return;
    auto tmp=recordPath()+".tmp";
    FILE* f=std::fopen(tmp.c_str(),"wb");
    if(!f) return;
    auto content=image+"\n"+dest.substr(directory.size()+1)+"\n";
    bool ok=std::fwrite(content.data(),1,content.size(),f)==content.size();
    if(std::fclose(f)==0 && ok) std::rename(tmp.c_str(),recordPath().c_str());
}
inline bool available(const std::string& image,const std::string& serial,bool autoOnly=false) {
    if(directory.empty()) return false;
    if(FILE* f=std::fopen(recordPath().c_str(),"rb")) {
        char key[8192]={},file[256]={};
        bool ok=std::fgets(key,sizeof(key),f) && std::fgets(file,sizeof(file),f);
        std::fclose(f);
        std::string name=file;
        if(!name.empty() && name.back()=='\n') name.pop_back();
        struct stat st{};
        if(ok && image+"\n"==key && name.find('/')==std::string::npos &&
            name.ends_with(".nb-auto.p2s") && valid(directory+"/"+name,st)) return true;
    }
    return exists(directory,serial,autoOnly?1:0);
}
inline std::unordered_map<std::string,std::string> saves;
inline std::unordered_map<std::string,std::string> backups;
inline std::string selected,stamp,previous,previousStamp;
inline bool recovering=false,deleting=false,deleteError=false;
inline bool resumable(const std::string& id) {return saves.count(id)||backups.count(id);}
// Oslo changes offset at 01:00 UTC on the last Sunday in March and October.
inline std::string oslo(std::time_t t) {
    struct tm u{};
    if(!gmtime_r(&t,&u)) return {};
    int sunday=u.tm_mday-u.tm_wday;
    bool after=sunday>=25 && (u.tm_wday!=0 || u.tm_hour>=1);
    bool summer=(u.tm_mon>2 && u.tm_mon<9) || (u.tm_mon==2 && after) || (u.tm_mon==9 && !after);
    t+=summer?7200:3600;
    char buf[48]={};
    if(!gmtime_r(&t,&u) || !std::strftime(buf,sizeof(buf),"%Y-%m-%d   %H:%M",&u)) return {};
    return std::string(buf)+(summer?" CEST":" CET");
}
inline std::string recoveryPath(const std::string& primary,const std::string& alt) {
    if(primary.empty() || !verify(previous)) return {};
    auto name=primary.substr(primary.find_last_of('/')+1);
    return previous==primary+".bak" || (!alt.empty() && previous==alt+"/"+name+".bak") ? previous : std::string();
}
inline bool erasePrimary(const std::string& serial) {
    auto it=saves.find(serial);
    if(!deleting || it==saves.end() || it->second!=selected || !selected.ends_with(".nb-auto.p2s") ||
       !verify(selected) || std::remove(selected.c_str())) return false;
    std::remove((selected+".nbpreview").c_str());
    saves.erase(it);return true;
}
inline bool skip=false;
inline const char* flag="/data/PCSX2/nasbridge-auto-resume.flag";
inline bool toggle() {
    if(skip) {
        if(std::remove(flag) && errno!=ENOENT) return false;
    } else {
        FILE* f=std::fopen(flag,"wb");
        if(!f) return false;
        bool ok=std::fputc('1',f)!=EOF;
        if(std::fclose(f)||!ok) { std::remove(flag);return false; }
    }
    skip=!skip;return true;
}
inline void refresh() {
    saves.clear();backups.clear();
    struct stat st{};
    skip=valid(flag,st);
    for(auto dir:{directory,alternate()}) {
        if(dir.empty()) continue;
        DIR* d=opendir(dir.c_str());
        if(!d) continue;
        while(auto* e=readdir(d)) {
            std::string name=e->d_name;
            bool bak=name.ends_with(".nb-auto.p2s.bak");
            if(bak) name.resize(name.size()-4);
            auto i=name.rfind(" (");
            if(!i || i==std::string::npos || !name.ends_with(").nb-auto.p2s") ||
               name.size()!=i+23 || name.find_first_not_of("0123456789abcdefABCDEF",i+2)!=i+10) continue;
            auto file=dir+"/"+name+(bak?".bak":"");
            if(!verify(file)) continue;
            auto& old=(bak?backups:saves)[name.substr(0,i)];
            struct stat prev{};
            if(!valid(old,prev) || (valid(file,st) && st.st_mtime>prev.st_mtime)) old=file;
        }
        closedir(d);
    }
}
inline bool inspect(const std::string& image,const std::string& serial) {
    manual=recovering=deleting=deleteError=false;
    previous=backups.count(serial)?backups.at(serial):std::string();
    if(!verify(previous)) previous.clear();
    struct stat backupInfo{};
    previousStamp=valid(previous,backupInfo)?oslo(backupInfo.st_mtime):std::string();
    hasAuto=available(image,serial,true);
    selected=saves.count(serial)?saves.at(serial):std::string();
    stamp.clear();
    struct stat st{};
    if(valid(selected,st)) stamp=oslo(st.st_mtime);
    else selected.clear();
    auto alt=alternate();
    if(!hasAuto && !alt.empty()) hasAuto=exists(alt,serial,1);
    report("Shelf lookup "+serial+" in "+directory+(hasAuto?" found auto-save":" no auto-save"));
    hasManual=exists(directory,serial,2);
    return hasAuto || hasManual || !previous.empty();
}
// Keep the primary intact until both the backup and the new state are complete.
inline bool backup(const std::string& dest) {
    if(!verify(dest)) return true;
    const auto tmp=dest+".bak.tmp";
    FILE* src=std::fopen(dest.c_str(),"rb");
    if(!src) return false;
    FILE* dst=std::fopen(tmp.c_str(),"wb");
    if(!dst) {std::fclose(src);return false;}
    std::string buf(262144,0);
    bool ok=true;
    while(size_t n=std::fread(buf.data(),1,buf.size(),src))
        if(std::fwrite(buf.data(),1,n,dst)!=n) {ok=false;break;}
    if(std::ferror(src)) ok=false;
    std::fclose(src);
    if(std::fclose(dst)==0 && ok && verify(tmp) && !std::rename(tmp.c_str(),(dest+".bak").c_str())) return true;
    std::remove(tmp.c_str());return false;
}
template<class Write> bool replace(const std::string& dest,Write write) {
    if(!dest.ends_with(".nb-auto.p2s")) return false;
    const auto tmp=dest+".pending";
    std::remove(tmp.c_str());
    struct stat st{};
    if(write(tmp) && valid(tmp,st)) {
        if(!backup(dest)) {report("Backup failed, primary preserved");std::remove(tmp.c_str());return false;}
        if(!std::rename(tmp.c_str(),dest.c_str())) return true;
        report("Rename failed errno "+std::to_string(errno));
    }
    std::remove(tmp.c_str());
    return false;
}
inline bool newer(const std::string& a,const std::string& b) {
    struct stat x{},y{};
    return valid(a,x) && (!valid(b,y) || x.st_mtim.tv_sec>y.st_mtim.tv_sec ||
        (x.st_mtim.tv_sec==y.st_mtim.tv_sec && x.st_mtim.tv_nsec>=y.st_mtim.tv_nsec));
}
}
