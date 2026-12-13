// SPDX-License-Identifier: GPL-3.0-or-later
#include "nb_state.h"
#include "model.h"
#include "NBPreview.h"
#include <cassert>
#include <fstream>
#include <filesystem>
static unsigned generation;
static bool failWrite;
namespace VMManager {
template<class Error> void SaveState(const char* path,bool,bool,Error error) {
    std::ofstream f(path,std::ios::binary);
    f.write("OPS2STAT",8);
    if(failWrite){error("simulated partial write");return;}
    auto put=[&](auto x){f.write(reinterpret_cast<const char*>(&x),sizeof(x));};
    put(uint32_t(1));put(uint32_t(2));
    for(std::string name:{"PCSX2 Internal Structures.dat","eeMemory.bin"}) {
        put(uint32_t(name.size()));f<<name;
        uint64_t size=name=="eeMemory.bin"?47ULL<<20:1024;
        put(size);f.seekp(size-1,std::ios::cur);f.put(char(generation));
    }
    f.close();assert(f);
}
}
namespace MTGS {
bool SaveMemorySnapshot(unsigned w,unsigned h,bool,bool,unsigned* width,unsigned* height,std::vector<uint32_t>* pixels) {
    *width=w;*height=h;pixels->assign(w*h,generation);return true;
}
}
#include "write-auto.inc"
static unsigned check(const std::string& path) {
    assert(nbstate::verify(path));
    std::ifstream f(path,std::ios::binary);f.seekg(-1,std::ios::end);
    nb::Image pic;assert(nb::preview(path,pic,false));
    assert(unsigned(f.get())==pic.pixels.front());
    return pic.pixels.front();
}
int main() {
    const std::string dir="/tmp/nb-replace-33";
    std::filesystem::create_directory(dir);
    nbstate::directory=dir;nbstate::launched="test.iso";
    std::string path=dir+"/SLUS-21059 (001234AB).nb-auto.p2s",msg;
    for(generation=1;generation<=6;generation++) {
        assert(NbWriteAuto(path,msg));assert(check(path)==generation);
        nbstate::refresh();assert(nbstate::inspect("test.iso","SLUS-21059"));
        assert(nbstate::history.size()==std::min(3u,generation-1));
        unsigned last=generation;
        for(auto& b:nbstate::history) assert(check(b)==--last);
    }
    failWrite=true;assert(!NbWriteAuto(path,msg));assert(check(path)==6);
    failWrite=false;
    std::filesystem::create_directory(path+".bak.tmp");
    assert(!NbWriteAuto(path,msg));assert(check(path)==6);
    unsigned last=6;for(auto& b:nbstate::history) assert(check(b)==--last);
    std::filesystem::remove(path+".bak.tmp");
    std::ofstream(path,std::ios::trunc)<<"broken";
    assert(!NbWriteAuto(path,msg));assert(std::filesystem::file_size(path)==6);
    puts("Replacement verified: six 47 MiB states, matched previews, failed writes and unreadable primary");
}
