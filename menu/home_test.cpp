// SPDX-License-Identifier: GPL-3.0-or-later
#include "hub.h"
#include "grid.h"
#include <cassert>
extern "C" unsigned long long nb_library_id(){return 42;}
struct GameInfo {std::string path,file,title;bool hidden=false;std::string region;uint64_t bytes=0;};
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
    h.file="/tmp/home18.dat";std::remove(h.file.c_str());
    auto id=db.id(a.m_games[16].path);
    a.m_games[16].bytes=999;
    a.m_games[16].region="Europe";
    assert(h.create("Racing",id));
    assert(h.preference(true,2));
    a.ApplyHidden(16);
    assert(a.m_index.front()==16 && a.m_games.size()==26 && h.count==6302 && h.bytes==999);
    a.ApplyHidden(8);
    assert(a.m_index[a.m_selected]==8 && h.versions["a"].size()==249);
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
    puts("Home verified: grouping, collections, slot lookup, preload, 6303 entries");
}
