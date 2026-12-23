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
    auto state=[](const std::string& p) {
        std::ofstream f(p,std::ios::binary);f.write("OPS2STAT",8);
        auto put=[&](auto x){f.write(reinterpret_cast<const char*>(&x),sizeof(x));};
        put(uint32_t(1));put(uint32_t(2));
        for(std::string name:{"PCSX2 Internal Structures.dat","eeMemory.bin"}) {
            put(uint32_t(name.size()));f<<name;put(uint64_t(4));f<<"data";
        }
        f.close();return bool(f);
    };
    assert(write(manual));
    assert(nbstate::exists(root,"SLUS-21059"));
    assert(!nbstate::exists(root,"SLUS-2105"));
    assert(!nbstate::replace(manual,write));
    nbstate::directory=root;
    assert(nbstate::replace(automatic,state));nbstate::refresh();
    assert(nbstate::available("game","SLUS-21059"));
    nbstate::directory=root+"/savestates";
    mkdir(nbstate::directory.c_str(),0700);
    assert(!nbstate::available("game","SLUS-21059"));
    nbstate::directory=root;
    nbstate::remember("game",automatic);
    assert(nbstate::available("game",""));
    assert(!nbstate::available("other",""));
    assert(nbstate::inspect("game","SLUS-21059") && nbstate::hasAuto && nbstate::hasManual);
    for(bool a:{false,true}) for(bool m:{false,true}) {
        assert(nbstate::choose(false,a,m)==a);
        assert(nbstate::choose(true,a,m)==m);
    }
    assert(nbstate::newer(automatic,manual));
    assert(!nbstate::replace(automatic,[](auto p){std::ofstream(p)<<"bad";return false;}));
    assert(!nbstate::replace(automatic,[](auto p){std::ofstream f(p);return true;}));
    for(auto file:{manual,automatic}){
        if(file==automatic) assert(nbstate::verify(file)); else {std::string s;std::ifstream(file)>>s;assert(s=="good");}
    }
    nbstate::directory=root;
    assert(!nbstate::replace(automatic,write));
    assert(nbstate::verify(automatic));
    assert(nbstate::replace(automatic,state));
    nbstate::refresh();
    assert(nbstate::saves.at("SLUS-21059")==automatic);
    assert(nbstate::inspect("game","SLUS-21059") && !nbstate::stamp.empty());
    assert(nbstate::replace(automatic,state));
    assert(nbstate::verify(automatic+".bak"));
    nbstate::refresh();
    assert(nbstate::inspect("game","SLUS-21059"));
    assert(nbstate::history.size()==2);
    assert(nbstate::recoveryPath(automatic,"")==nbstate::previous);
    auto initial=nbstate::previous;
    nbstate::focus(1);
    assert(initial!=nbstate::previous && nbstate::recoveryPath(automatic,"")==nbstate::previous);
    assert((initial==automatic+".bak" && nbstate::previous==automatic+".bak2") ||
           (initial==automatic+".bak2" && nbstate::previous==automatic+".bak"));
    assert(nbstate::recoveryPath(base+"other.nb-auto.p2s","").empty());
    assert(!nbstate::erasePrimary("SLUS-21059"));
    nbstate::deleting=true;
    assert(nbstate::erasePrimary("SLUS-21059"));
    nbstate::refresh();
    assert(nbstate::inspect("game","SLUS-21059") && !nbstate::hasAuto && !nbstate::previous.empty());
    assert(nbstate::resumable("SLUS-21059") && nbstate::hasManual);
    assert(nbstate::formatTime(0,true).ends_with("12:00 AM"));
    assert(nbstate::formatTime(43200,true).ends_with("12:00 PM"));
    assert(nbstate::formatTime(46800,false).ends_with("13:00"));
    assert(nbstate::localStamp(0).ends_with(" UTC"));
    assert(nbstate::chosenSlot(manual)==1 && !nbstate::chosenSlot(base+".02.p2s"));
    assert(write(base+".10.p2s") && write(base+".11.p2s"));
    nbstate::listSlots("SLUS-21059");
    assert(nbstate::choices.size()==2);
    std::remove((base+".10.p2s").c_str());std::remove((base+".11.p2s").c_str());
    puts("Backup, manual matching, slot boundaries and clock formats verified");
    for(int j=0;j<5;j++) assert(nbstate::replace(automatic,state));
    nbstate::refresh();assert(nbstate::inspect("game","SLUS-21059"));
    assert(nbstate::history.size()==3);
    nbstate::panel=nbstate::Panel::Backup;
    for(int j=0;j<3;j++) {
        assert(!nbstate::eraseBackup());
        nbstate::deleting=true;assert(nbstate::eraseBackup());nbstate::deleting=false;
        nbstate::focus(1);
    }
    nbstate::Timer timer;
    assert(!timer.tick(1000,0,true));
    for(int j=0;j<300;j++) assert(!timer.tick(2000+j*1000,1,true));
    assert(timer.tick(302000,1,true));
    assert(!timer.tick(900000,1,true));
    puts("Three backup rotation, guarded deletion and timer verified");
    std::remove(automatic.c_str());
    assert(nbstate::inspect("game","SLUS-21059") && !nbstate::hasAuto && nbstate::hasManual);
    assert(nbstate::replace(automatic,state));nbstate::refresh();
    std::remove(manual.c_str());
    assert(nbstate::inspect("game","SLUS-21059") && nbstate::hasAuto && !nbstate::hasManual);
    puts("Selection verified: auto-only, manual-only, both, neither, no implicit slot fallback");assert(nbstate::exists(root,"SLUS-21059"));
    std::remove(automatic.c_str());assert(!nbstate::exists(root,"SLUS-21059"));
    assert(!nbstate::available("game",""));
    assert(!nbstate::available("game","SLUS-21059"));
    auto sub=root+"/savestates/SLUS-21059 (001234ab).nb-auto.p2s";
    assert(write(sub));nbstate::directory=root+"/savestates";
    assert(nbstate::available("game","SLUS-21059"));
    std::remove(sub.c_str());
    assert(nbstate::automatic(manual)==automatic);
    sub=root+"/savestates/SLUS-21059 (001234AB).nb-auto.p2s";
    assert(write(sub) && !nbstate::verify(sub));
    {std::ofstream file(sub);file<<"OPS2STATabcdefgh1234567890";}
    assert(!nbstate::verify(sub));assert(state(sub));
    assert(nbstate::verify(sub));
    assert(nbstate::locate(automatic,root+"/savestates")==sub);
    assert(nbstate::locate(root+"/other.nb-auto.p2s",root+"/savestates")==root+"/other.nb-auto.p2s");
    std::remove(sub.c_str());
    assert(nbstate::locate(automatic,root+"/savestates")==automatic);
    puts("Auto-save verified: header rejection, alternate directory, exact file match");
    for(int i=0;i<3;i++){
        nb::Pad pad;nb::shortcut=i;nb::active=false;
        unsigned b=i==0?0x808:i==1?16:0x100400;
        int trigger=i==1?255:0;
        assert(!pad.poll(0x140,255,0)); // L2 + Down
        assert(!pad.poll(64,255,1));
        assert(!pad.poll(0x800,0,2));
        assert(!pad.poll(8,0,3));
        assert(pad.poll(b,trigger,10) && !nb::active);
        assert(pad.poll(b,trigger,2009) && !nb::active);
        assert(pad.poll(b,trigger,2010) && nb::active);
        assert(pad.poll(b,trigger,2011) && pad.block);
        assert(pad.poll(0,0,2012) && !pad.block);
        nb::active=false;
    }
    nbstate::ResumeGate gate;
    using G=nbstate::ResumeGate;
    assert(gate.tick(false,true)==G::Wait);
    gate.armed=true;
    for(int i=0;i<89;i++) assert(gate.tick(false,true)==G::Wait);
    assert(gate.tick(false,false)==G::Wait);
    for(int i=0;i<89;i++) assert(gate.tick(false,true)==G::Wait);
    assert(gate.tick(false,true)==G::Restore);
    assert(gate.tick(false,true)==G::Wait && !gate.armed);
    gate={true};assert(gate.tick(true,true)==G::Cancel && !gate.armed);
    gate={true};for(int i=0;i<1799;i++) assert(gate.tick(false,false)==G::Wait);
    assert(gate.tick(false,false)==G::Timeout && !gate.armed);
    puts("Resume verified: startup delay, interrupted boot, single restore, user cancellation, timeout");
    puts("Autosave verified: separate files, failed writes, timestamps, both folder layouts, direct lookup, stale hint, shortcuts");
}
