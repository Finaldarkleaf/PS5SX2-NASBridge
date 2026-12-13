// SPDX-License-Identifier: GPL-3.0-or-later
#include "nb_index.h"
#include <cassert>
int main() {
    const std::string file="/tmp/nb-test.idx";
    nbindex::Scan first, next, moved;
    first.source=next.source="A";
    struct stat st{};
    st.st_size=0x100000025LL;
    auto path=[](int i){return "/nfs/@smb/"+std::to_string(i)+(i%2?".iso":".chd");};
    int reads=0;
    auto read=[&]{ ++reads;return std::string("SLUS-20926"); };
    for(int i=0;i<6303;i++) first.identify(path(i),st,read);
    assert(reads==6303 && nbindex::save(file,first.current));
    assert(nbindex::load(file,next.previous));
    for(int i=0;i<6303;i++) assert(next.identify(path(i),st,read)=="SLUS-20926");
    assert(next.hits==6303 && reads==6303);
    moved.previous=next.current;
    moved.source="A";
    for(int i=1;i<=6303;i++) {
        auto info=st;
        if(i==1) ++info.st_mtim.tv_nsec;
        if(i==2) ++info.st_size;
        if(i==3) ++info.st_ino;
        moved.identify(path(i),info,read);
    }
    assert(moved.misses==4 && moved.hits==6299 && moved.current.size()==6303);
    moved.source="B";
    assert(moved.identify(path(20),st,[]{return std::string();}).empty());
    assert(moved.identify(path(20),st,read)=="SLUS-20926");
    FILE* f=std::fopen(file.c_str(),"r+b");
    assert(f && std::fseek(f,-1,SEEK_END)==0);
    std::fputc(0,f);std::fclose(f);
    nbindex::Map bad;
    assert(!nbindex::load(file,bad) && bad.empty());
    std::remove(file.c_str());
    std::puts("Index verified: 6303 warm hits, 4 changed/new probes, share change and corruption checks passed");
}
