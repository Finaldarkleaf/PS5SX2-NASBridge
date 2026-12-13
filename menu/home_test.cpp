// SPDX-License-Identifier: GPL-3.0-or-later
#include "hub.h"
#include "grid.h"
#include <cassert>
extern "C" unsigned long long nb_library_id(){return 42;}
struct GameInfo {std::string path,file,title;bool hidden=false;std::string region;uint64_t bytes=0;std::string extra,serial;};
struct Slot {int original;};
struct Shelved {GameInfo game;Slot slot;int index;};
struct Covers {void SetSelected(int){}};
struct App {
    std::vector<GameInfo> m_games;
    std::vector<Shelved> m_shelved;
    std::vector<int> m_index;
    std::vector<Slot> m_slots;
    int m_selected=0;
    float m_scroll=0,m_scroll_vel=0,m_select_time=0,m_time=0;
    bool m_show_hidden=false;
    Covers* m_covers=nullptr;
    bool ApplyHidden(int);
    int PositionOf(int)const;
};
#include "home_filter.inc"
int main(){
    using namespace nblib;
    auto& db=library();
    db.file="/tmp/nb-library-test.dat";
    db.locked=false;
    std::remove(db.file.c_str());
    App a;
    for(int i=0;i<6303;i++){
        std::string f=std::to_string(i)+(i%2?".iso":".CHD");
        a.m_games.push_back({"/nfs/@smb/"+f,f,std::string(1,'A'+i/250),i==5});
        a.m_slots.push_back({i});a.m_index.push_back(i);
    }
    auto& h=hub::home();
    h.history="/tmp/seen19.dat";std::remove(h.history.c_str());
    h.file="/tmp/home18.dat";std::remove(h.file.c_str());
    auto id=db.id(a.m_games[16].path);
    a.m_games[16].bytes=999;
    a.m_games[16].region="Europe";
    a.m_games[16].extra="En,Fr, Rev 1";
    a.m_games[16].serial="SLUS-TEST";
    auto meta=std::fopen("/tmp/meta19.tsv","wb");
    std::fputs("SLUS-TEST\tStudio\tPublisher\tGenre\t2005\tJa\n",meta);std::fclose(meta);
    h.read("/tmp/meta19.tsv");
    assert(h.details("slus-test").year=="2005");
    assert(h.search(a.m_games[16],"dev:studio") && h.search(a.m_games[16],"pub:publisher"));
    assert(!h.search(a.m_games[16],"pub:studio") && h.search(a.m_games[16],"studio"));
    assert(h.search(a.m_games[16],"serial:slus-test") && h.search(a.m_games[16],"16.chd"));
    db.records[id].seconds=180;db.records[id].favourite=true;db.records[id].order=1;
    db.view=ContinuePlaying;
    nbstate::backups["SLUS-TEST"]="older";
    a.ApplyHidden(-1);assert(a.m_games.size()==1 && a.m_index.front()==16);
    nbstate::backups.clear();a.ApplyHidden(-1);assert(a.m_games.empty());
    db.view=All;a.ApplyHidden(-1);
    assert(h.create("Racing",id));
    assert(h.preference(true,2));
    a.ApplyHidden(16);
    assert(a.m_index.front()==16 && a.m_games.size()==26 && h.count==6302 && h.bytes==999);
    assert(h.favourites==1 && h.playedCount==1 && h.leaders.size()==1 && h.leaders.front().first==180);
    assert(h.setRegion("A","Europe"));a.ApplyHidden(8);assert(a.m_index[a.m_selected]==16);
    hub::Home prefs;prefs.file=h.file;prefs.load();assert(prefs.overrideFor("a")=="Europe");
    assert(h.setRegion("A",""));
    a.ApplyHidden(8);
    assert(a.m_index[a.m_selected]==8 && h.versions["a"].size()==249);
    h.preferred="Europe";a.ApplyHidden(8);
    assert(a.m_index[a.m_selected]==16);
    h.manual=true;a.ApplyHidden(8);assert(a.m_index[a.m_selected]==8);
    h.region="Europe";h.language="Japanese";a.ApplyHidden(-1);
    assert(a.m_games.size()==1 && a.m_index[0]==16);
    h.language="English";a.ApplyHidden(-1);assert(a.m_games.size()==1);
    h.language="German";a.ApplyHidden(-1);assert(a.m_games.empty());
    h.clear();h.preferred.clear();h.added=true;a.ApplyHidden(-1);
    assert(a.m_games.empty());
    a.m_games.push_back({"/new.iso","new.iso","New"});
    a.m_slots.push_back({6303});a.m_index.push_back(6303);
    a.ApplyHidden(-1);assert(a.m_games.size()==1 && a.m_index[0]==6303);
    h.scanned=false;a.ApplyHidden(-1);assert(a.m_games.size()==1);
    h.clear();
    h.active=h.current();a.ApplyHidden(-1);
    assert(a.m_games.size()==1 && a.m_index[0]==16);
    hub::Home other;other.file=h.file;other.load();
    assert(other.current()=="Racing" && other.grouped && other.sort==2);
    assert(h.toggle(id));a.ApplyHidden(-1);assert(a.m_games.empty());
    h.active.clear();h.preference(false,1);a.ApplyHidden(-1);
    assert(a.m_index.back()==16);
    for(int i=0;i<int(a.m_slots.size());i++) assert(a.m_slots[i].original==a.m_index[i]);
    auto path=[](int i){return "/tmp/slot-test18-"+std::to_string(i);};
    assert(!hub::latest(path));
    auto f=std::fopen(path(10).c_str(),"wb");std::fputs("sample",f);std::fclose(f);
    assert(hub::latest(path)==10);
    std::remove(path(10).c_str());
    auto v=gridui::Page(2,0).visible(a.m_index,0);
    assert(v.size()==56 && v.back()==a.m_index[55]);
    puts("Discovery verified: tags, metadata, preferences, new arrivals, grouping, collections, slot lookup, preload, 6303 entries");
}
