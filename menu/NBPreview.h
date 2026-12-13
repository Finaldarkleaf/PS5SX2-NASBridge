// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdio>
#include <sys/stat.h>
namespace nb {
inline bool preview(const std::string& path,Image& image,bool write) {
    struct stat st{};
    if(path.empty() || stat(path.c_str(),&st)!=0) return false;
    uint64_t meta[]={0x4e425031u,uint64_t(st.st_size),uint64_t(st.st_ino),uint64_t(st.st_mtim.tv_sec),uint64_t(st.st_mtim.tv_nsec)};
    const std::string name=path+".nbpreview",tmp=name+".tmp";
    auto valid=[](unsigned w,unsigned h){return w && h && w<=640 && h<=480;};
    if(write) {
        if(!valid(image.w,image.h) || image.pixels.size()!=image.w*image.h) return false;
        FILE* f=std::fopen(tmp.c_str(),"wb");
        if(!f) return false;
        unsigned dims[]={image.w,image.h};
        bool ok=std::fwrite(meta,sizeof(meta),1,f)==1 && std::fwrite(dims,sizeof(dims),1,f)==1 &&
            std::fwrite(image.pixels.data(),4,image.pixels.size(),f)==image.pixels.size();
        if(std::fclose(f)||!ok||std::rename(tmp.c_str(),name.c_str())) { std::remove(tmp.c_str());return false; }
        return true;
    }
    FILE* f=std::fopen(name.c_str(),"rb");
    if(!f) return false;
    uint64_t saved[5]={};
    unsigned dims[2]={};
    bool ok=std::fread(saved,sizeof(saved),1,f)==1 && std::equal(saved,saved+5,meta) &&
        std::fread(dims,sizeof(dims),1,f)==1 && valid(dims[0],dims[1]);
    if(ok) {
        Image result;
        result.w=dims[0];result.h=dims[1];
        result.pixels.resize(result.w*result.h);
        ok=std::fread(result.pixels.data(),4,result.pixels.size(),f)==result.pixels.size();
        if(ok) image=std::move(result);
    }
    std::fclose(f);
    return ok;
}
}
