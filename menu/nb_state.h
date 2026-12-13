// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdio>
#include <string>
#include <sys/stat.h>
#include <dirent.h>
#include <cstring>
#include <cerrno>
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
inline bool inspect(const std::string& image,const std::string& serial) {
    manual=false;
    hasAuto=available(image,serial,true);
    auto alt=alternate();
    if(!hasAuto && !alt.empty()) hasAuto=exists(alt,serial,1);
    report("Shelf lookup "+serial+" in "+directory+(hasAuto?" found auto-save":" no auto-save"));
    hasManual=exists(directory,serial,2);
    return hasAuto || hasManual;
}
template<class Write> bool replace(const std::string& dest,Write write) {
    if(!dest.ends_with(".nb-auto.p2s")) return false;
    const auto tmp=dest+".pending";
    std::remove(tmp.c_str());
    struct stat st{};
    if(write(tmp) && valid(tmp,st)) {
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
