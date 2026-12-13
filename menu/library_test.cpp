// SPDX-License-Identifier: GPL-3.0-or-later
#include "nb_library.h"
#include <cassert>
extern "C" unsigned long long nb_library_id(){return 42;}
struct GameInfo {std::string path,file,title;bool hidden=false;};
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
#include "filter.inc"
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
    auto first=a.m_games[0].path,second=a.m_games[6001].path;
    assert(db.toggle(first) && db.toggle(second) && db.toggle(a.m_games[5].path));
    db.view=Favourites;
    a.ApplyHidden(6001);
    assert(a.m_games.size()==2 && a.m_selected==1 && a.m_index[1]==6001);
    assert(db.toggle(first));a.ApplyHidden(0);
    assert(a.m_games.size()==1 && a.m_index[0]==6001);
    assert(db.toggle(second));a.ApplyHidden(6001);assert(a.m_games.empty());
    db.view=All;a.ApplyHidden(-1);
    assert(a.m_games.size()==6302 && jump(a.m_games,0,1)==249 && jump(a.m_games,249,-1)==0);
    Session timer;timer.start(first);
    timer.last-=std::chrono::seconds(7);
    timer.tick(false,true);
    timer.last-=std::chrono::seconds(6);
    timer.tick(true);
    assert(db.get(first).seconds==7);
    Session later;later.start(second);
    db.view=Recent;a.ApplyHidden(-1);
    assert(a.m_index.size()==2 && a.m_index.front()==6001 && a.PositionOf(0)==1);
    db.view=Most;a.ApplyHidden(-1);assert(a.m_index.front()==0);
    db.view=Unplayed;a.ApplyHidden(-1);assert(a.m_games.size()==6300);
    db.view=Chd;a.ApplyHidden(-1);assert(a.m_games.size()==3152);
    db.view=Iso;a.ApplyHidden(-1);assert(a.m_games.size()==3150);
    for(int i=0;i<int(a.m_slots.size());i++) assert(a.m_slots[i].original==a.m_index[i]);
    assert(db.toggle(second));
    Library other;other.file=db.file;other.load();
    assert(other.view==Iso && other.get(second).favourite && other.get(first).seconds==7);
    assert(other.get(first).played>0 && other.get(first).played==db.get(first).played);
    nbindex::Map legacy;
    legacy[db.id(first)]="77 4 1";
    assert(nbindex::save(db.file,legacy));
    Library old;old.file=db.file;old.load();
    assert(old.get(first).played==0 && old.get(first).seconds==77 && old.get(first).favourite);
    assert(other.get(first).launches==1 && other.get(first).tracked==7);
    assert(old.get(first).launches==0 && old.get(first).tracked==0);
    Session again;again.start(first);
    assert(db.get(first).launches==2 && db.get(first).tracked==7);
    other.source="other";assert(!other.get(second).favourite);
    std::remove(db.file.c_str());
    std::puts("Library verified: 6303 games, 7 filters, original IDs, hidden games, A-Z, playtime and persistence");
}
