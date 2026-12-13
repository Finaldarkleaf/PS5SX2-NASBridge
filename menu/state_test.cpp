// SPDX-License-Identifier: GPL-3.0-or-later
#include "nb_state.h"
#include "model.h"
#include <cassert>
#include <fstream>
int main() {
    std::string root="/tmp/nb20";
    mkdir(root.c_str(),0700);
    auto base=root+"/SLUS-21059 (001234AB)";
    auto manual=base+".01.p2s";
    auto automatic=nbstate::automatic(manual);
    assert(automatic==base+".nb-auto.p2s");
    auto write=[](std::string path){std::ofstream f(path);f<<"good";f.close();return bool(f);};
    assert(write(manual));
    assert(nbstate::exists(root,"SLUS-21059"));
    assert(!nbstate::exists(root,"SLUS-2105"));
    assert(!nbstate::replace(manual,write));
    assert(nbstate::replace(automatic,write));
    assert(nbstate::newer(automatic,manual));
    assert(!nbstate::replace(automatic,[](auto p){std::ofstream(p)<<"bad";return false;}));
    assert(!nbstate::replace(automatic,[](auto p){std::ofstream f(p);return true;}));
    for(auto file:{manual,automatic}){
        std::string s;std::ifstream(file)>>s;assert(s=="good");
    }
    std::remove(manual.c_str());assert(nbstate::exists(root,"SLUS-21059"));
    std::remove(automatic.c_str());assert(!nbstate::exists(root,"SLUS-21059"));
    for(int i=0;i<3;i++){
        nb::Pad pad;nb::shortcut=i;nb::active=false;
        unsigned b=i==0?64:i==1?16:0x100400;
        assert(pad.poll(b,255,10) && !nb::active);
        assert(pad.poll(b,255,2010) && nb::active);
    }
    puts("Autosave verified: separate files, failed writes, timestamps, serial lookup, shortcuts");
}
