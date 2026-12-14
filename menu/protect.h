// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdio>
#include <cerrno>
#include <mutex>
#include <string>
#include <atomic>

namespace nbprotect {
inline std::mutex mutex;
inline std::atomic<bool> recovered{false}, warning{false};
inline constexpr size_t limit=1024*1024;
enum class Result { Missing, Loaded, Error };
inline Result read(const std::string& path,std::string& data) {
    data.clear();
    auto* fp=std::fopen(path.c_str(),"rb");
    if(!fp) return errno==ENOENT?Result::Missing:Result::Error;
    char buf[4096];
    while(data.size()<=limit+64) {
        auto n=std::fread(buf,1,sizeof buf,fp);
        data.append(buf,n);
        if(n<sizeof buf) break;
    }
    bool ok=std::feof(fp) && !std::ferror(fp) && data.size()<=limit+64;
    std::fclose(fp);
    return ok?Result::Loaded:Result::Error;
}
inline bool replace(const std::string& path,const std::string& bytes) {
    const auto tmp=path+".nb-stage";
    auto* fp=std::fopen(tmp.c_str(),"wb");
    if(!fp) return false;
    bool ok=std::fwrite(bytes.data(),1,bytes.size(),fp)==bytes.size();
    if(std::fclose(fp)!=0) ok=false;
    std::string check;
    if(ok && read(tmp,check)==Result::Loaded && check==bytes) {
        if(std::rename(tmp.c_str(),path.c_str())==0) return true;
        // Handle filesystems that reject replacing an existing regular file.
        auto swap=path+".nb-swap";
        if(read(path,check)==Result::Loaded && read(swap,check)==Result::Missing &&
           std::rename(path.c_str(),swap.c_str())==0) {
            if(std::rename(tmp.c_str(),path.c_str())==0) {
                std::remove(swap.c_str());
                return true;
            }
            std::rename(swap.c_str(),path.c_str());
        }
    }
    std::remove(tmp.c_str());
    return false;
}
inline bool valid(const std::string& data,bool tracker) {
    if(data.empty() || data.size()>limit || data.find('\0')!=std::string::npos) return false;
    if(tracker) {
        auto n=data.find_last_not_of(" \t\r\n");
        if(n!=6 && n!=12 && n!=16) return false;
        constexpr char maxval[]="323111132";
        for(size_t i=0;i<=n;i++)
            if(i%2 ? data[i]!=' ' : (data[i]<'0'||data[i]>maxval[i/2])) return false;
        return true;
    }
    for(unsigned char c:data) if(c<32 && c!='\t' && c!='\r' && c!='\n') return false;
    auto first=data.find_first_not_of(" \t\r\n");
    return first!=std::string::npos && (data.find('=')!=std::string::npos ||
        data[first]=='#' || data[first]==';' || data[first]=='[');
}
inline std::string pack(const std::string& bytes) {
    unsigned hash=2166136261u;
    for(unsigned char c:bytes) hash=(hash^c)*16777619u;
    return "# NASBridge v1 "+std::to_string(hash)+"\n"+bytes;
}
inline bool unpack(const std::string& blob,bool tracker,std::string& out) {
    auto split=blob.find('\n');
    if(split>63) return false;
    out=blob.substr(split+1);
    return valid(out,tracker) && pack(out)==blob;
}
// Called on startup, game selection and settings transactions only.
inline bool check(const std::string& path,bool tracker=false) {
    std::lock_guard lock(mutex);
    std::string live,blob,old;
    auto state=read(path,live);
    if(state==Result::Missing) {
        std::string staged;
        const auto swap=path+".nb-swap";
        if(read(swap,staged)==Result::Loaded) {
            if(std::rename(swap.c_str(),path.c_str())!=0) return false;
            live=staged;state=Result::Loaded;
        }
    }
    if(state==Result::Missing) return true; // Respect deliberately removed overrides.
    if(state!=Result::Loaded) return false;
    const auto backup=path+".nb-v1";
    auto b=read(backup,blob);
    if(b==Result::Error) return false;
    if(!tracker && live.empty() && b==Result::Missing) return true;
    bool good=b==Result::Loaded && unpack(blob,tracker,old);
    if(valid(live,tracker)) {
        if(good && old==live) return true;
        if(good && !replace(backup+".prev",blob)) return false;
        return replace(backup,pack(live));
    }
    if(!good && (read(backup+".prev",blob)!=Result::Loaded || !unpack(blob,tracker,old))) return false;
    if(!replace(path+".nb-damaged",live) || !replace(path,old)) return false;
    recovered=true;
    return true;
}
inline bool protect(const std::string& path,bool tracker=false) {
    bool ok=check(path,tracker);
    if(!ok) warning=true;
    return ok;
}
inline const char* status() {
    return warning?"Check backup":recovered?"Recovered":"Enabled";
}
}
