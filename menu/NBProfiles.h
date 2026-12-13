// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdio>
#include <string>
namespace nbprofiles {
inline std::string path(const std::string& base,int id) {
    return id==1?base:base+"."+std::to_string(id);
}
inline int active(const std::string& base) {
    FILE* f=std::fopen((base+".active").c_str(),"rb");
    if(!f) return 1;
    int id=std::fgetc(f)-'0';
    std::fclose(f);
    return id>=1 && id<=4?id:1;
}
inline bool select(const std::string& base,int id) {
    if(id<1 || id>4) return false;
    auto name=base+".active",tmp=name+".tmp";
    FILE* f=std::fopen(tmp.c_str(),"wb");
    if(!f) return false;
    bool ok=std::fputc('0'+id,f)!=EOF;
    if(!std::fclose(f) && ok && !std::rename(tmp.c_str(),name.c_str())) return true;
    std::remove(tmp.c_str());return false;
}
}
