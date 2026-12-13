// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NBProfiles.h"
#include <string>
#include <cstdio>
#include <cerrno>
namespace bridge {
inline std::string fold(std::string s) {
    for(char& c:s) if(c>='A' && c<='Z') c+='a'-'A';
    return s;
}
template<class Game> bool matches(const Game& game,const std::string& lower) {
    return fold(game.title).find(lower)!=std::string::npos ||
           fold(game.file).find(lower)!=std::string::npos ||
           fold(game.serial).find(lower)!=std::string::npos;
}
struct Config {
    std::string address, version="auto";
    bool editable=false;
    bool parse(std::string url) {
        if(url.size()>255 || url.compare(0,6,"smb://") || url.find_first_of("\\?#@\r\n\t")!=std::string::npos) return false;
        while(url.size()>6 && url.back()=='/') url.pop_back();
        auto end=url.find('/',6);
        if(end==std::string::npos || end==6 || url.substr(6,end-6).find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ.-:")!=std::string::npos) return false;
        auto path=url.substr(end)+"/";
        if(path.find("//")!=std::string::npos || path.find("/../")!=std::string::npos || path.find("/./")!=std::string::npos) return false;
        address=url;
        return true;
    }
    static Config read(const std::string& file) {
        Config c;
        FILE* f=std::fopen(file.c_str(),"rb");
        if(!f) { c.editable=errno==ENOENT; return c; }
        std::string server,share,folder;
        bool guest=false,locked=false;
        char line[1024];
        while(std::fgets(line,sizeof line,f)) {
            std::string s(line);
            if(s.size()>=sizeof(line)-1) locked=true;
            s.erase(s.find_last_not_of("\r\n")+1);
            if(s.empty() || s[0]=='#') continue;
            auto i=s.find('=');
            if(i==std::string::npos) {locked=true;continue;}
            auto k=s.substr(0,i),v=s.substr(i+1);
            if(k=="server") server=v;
            else if(k=="share") share=v;
            else if(k=="folder") folder=v;
            else if(k=="version") c.version=v;
            else if(k=="guest") guest=v=="true";
            else if(!v.empty() || (k!="username" && k!="password" && k!="domain")) locked=true;
        }
        locked|=std::ferror(f)!=0;
        std::fclose(f);
        folder.erase(0,folder.find_first_not_of('/'));
        c.editable=guest && !locked && (c.version=="auto" || c.version=="2" || c.version=="3") &&
            c.parse("smb://"+server+"/"+share+(folder.empty()?"":"/"+folder));
        return c;
    }
    bool save(const std::string& file,std::string url) {
        auto next=read(file);
        if(!editable || !next.editable || address!=next.address || !next.parse(url)) return false;
        if(address==next.address) return true;
        auto serverEnd=next.address.find('/',6);
        auto path=next.address.substr(serverEnd+1);
        auto i=path.find('/');
        auto body="server="+next.address.substr(6,serverEnd-6)+"\nshare="+path.substr(0,i)+"\nfolder="+
            (i==std::string::npos?"":path.substr(i+1))+"\nguest=true\nversion="+next.version+"\n";
        auto tmp=file+".tmp";
        FILE* f=std::fopen(tmp.c_str(),"wb");
        if(!f) return false;
        bool ok=std::fwrite(body.data(),1,body.size(),f)==body.size();
        if(std::fclose(f) || !ok || std::rename(tmp.c_str(),file.c_str())) {std::remove(tmp.c_str());return false;}
        *this=next;
        return true;
    }
};
inline const std::string ini="/data/ps5sx2-smb.ini";
inline int active=nbprofiles::active(ini),slot=active;
inline std::string target(){return nbprofiles::path(ini,slot);}
inline Config& config() {static Config c=Config::read(target());return c;}
inline void cycle(int step) { slot=(slot+step+3)%4+1;config()=Config::read(target()); }
inline std::string profile() {
    auto& c=config();
    return std::to_string(slot)+"/4"+(slot==active?"  Selected  ":"  ")+
        (!c.editable?"Managed by INI":c.address.empty()?"Add guest share":c.address);
}
}
