// SPDX-License-Identifier: GPL-3.0-or-later
#include "grid.h"
#include "nb_library.h"
#include "window.h"
#include <cassert>
extern "C" unsigned long long nb_library_id(){return 77;}
int main(){
    std::vector<int> ids;
    for(int i=0;i<6303;++i) ids.push_back(6302-i);
    for(int d=0;d<3;++d){
        for(int pos=0;pos<6303;++pos){
            gridui::Page page(d,pos);
            auto v=page.visible(ids,pos);
            auto back=page.visible(ids,pos,-1);
            if(page.first) assert(back[std::min(page.count,6303-page.first)]==ids[page.first-1]);
            assert(v.front()==ids[pos] && v.size()<=56);
            assert(v.size()==std::min(page.count+8,6303-page.first));
            assert(page.move(pos,1,6303)==std::min(6302,pos+page.cols));
            assert(page.move(pos,-1,6303)==std::max(0,pos-page.cols));
        }
        for(bool grid:{true,false}){
            nblib::Library db,copy;
            db.file=copy.file="/tmp/grid-prefs.dat";
            db.grid=grid;db.density=d;
            assert(db.save());
            copy.load();
            assert(!copy.locked && copy.grid==grid && copy.density==d);
        }
    }
    shelfcache::queue(5);shelfcache::queue(7);
    assert(shelfcache::refresh==5 && !shelfcache::message(5).empty());
    puts("Grid verified: 6303 games, page boundaries, six layouts and refresh queue");
}
