// SPDX-License-Identifier: GPL-3.0-or-later
#include "model.h"
#include "window.h"
#include "shelf.h"
#include <cassert>
int main() {
    for(int n=1;n<=100;n++) {
        int first=0;
        for(int i=0;i<2*n;i++) {
            int row=i<n?i:2*n-i-1;
            first=nb::scrollStart(first,row,n);
            assert(first>=0 && row>=first && row-first<9 && (n<=9?first==0:first+9<=n));
        }
        assert(nb::scrollStart(0,n-1,n)==(n>9?n-9:0));
    }
    struct Game {std::string title,file,serial;};
    Game g{"Harry Potter","Azkaban.chd","SLUS-20926"};
    for(auto q:{"Potter","AZKABAN","slus-20926"}) assert(bridge::matches(g,bridge::fold(q)));
    assert(!bridge::matches(g,"crash"));
    std::string file="/tmp/shelf-test.ini";
    std::remove(file.c_str());
    assert(nbprofiles::path(file,1)==file && nbprofiles::path(file,4)==file+".4");
    assert(!nbprofiles::select(file,5) && nbprofiles::select(file,3));
    assert(nbprofiles::active(file)==3);
    std::remove((file+".active").c_str());
    assert(nbprofiles::active(file)==1);
    auto c=bridge::Config::read(file);
    assert(!c.save(file,"smb://host"));
    assert(!c.save(file,"smb://host/share/../a"));
    assert(c.save(file,"smb://host/Games/PS 2"));
    assert(bridge::Config::read(file).address=="smb://host/Games/PS 2");
    auto f=std::fopen(file.c_str(),"ab");
    std::fputs("password=secret\\n",f);
    std::fclose(f);
    assert(!c.save(file,"smb://newhost/Games"));
    std::remove(file.c_str());
    std::vector<int> ids;
    for(int i=0;i<6303;i++) if(i%13) ids.push_back(i);
    for(int pos:{0,5000,123,5780,2135,0,5000}) {
        auto w=shelfcache::near(ids,pos,12);
        assert(w.size()<=58 && w.front()==ids[pos]);
        shelfcache::request(w,6303);
        unsigned stage;
        assert(shelfcache::pick(stage)==ids[pos] && stage==0);
        for(int i:w) shelfcache::stages[i]=3;
        assert(shelfcache::pick(stage)==-1);
    }
    nb::Pad p;
    assert(!p.poll(0,0,0));
    assert(p.poll(64,255,1));
    assert(p.poll(64,255,2000) && !nb::active);
    assert(p.poll(64,255,2001) && nb::active);
    assert(p.poll(64,255,2010) && !nb::key);
    p.poll(0,0,2100);
    p.poll(0x800,0,2200);
    assert(nb::key.exchange(0)==0x800);
    p.poll(0x800,0,2300);
    assert(!nb::key);
    assert(nb::wrap(-1,10)==9 && nb::wrap(10,10)==0);
}
