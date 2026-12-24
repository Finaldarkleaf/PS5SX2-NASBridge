// SPDX-License-Identifier: GPL-3.0-or-later
#include "model.h"
#include "window.h"
#include "shelf.h"
#include <cassert>
int main() {
    nb::Pins pins;
    assert(!pins.add(0) && pins.add(1) && !pins.add(1));
    assert(pins.add(2) && pins.add(3) && !pins.add(4));
    pins.drop(2);assert(pins.add(4) && !pins.has(2));
    assert((pins.ids==std::vector<unsigned>{1,3,4}));
    assert(nb::restrictedOption("PS5SX2/LoadButton2"));
    assert(nb::restrictedOption("EmuCore/EnableCheats"));
    assert(!nb::restrictedOption("upscale_multiplier"));
    struct Entry {std::string title;unsigned points;bool unlocked;int64_t unlocked_at=0;};
    std::vector<Entry> sample={{"Warning: Unknown Emulator",0,true},{"Arcade - Talim",5,true},{"Other",0,false}};
    nb::Progress stats;
    stats.update(sample,0);
    assert(stats.warning && stats.total==2 && stats.earned==1 && stats.visible.size()==2 && stats.percent()==50);
    assert(stats.points==5 && stats.score==5);
    stats.update(sample,1);assert(stats.visible.size()==1 && stats.visible.front()==2);
    stats.update(sample,2);assert(stats.visible.size()==1 && stats.visible.front()==1);
    std::vector<Entry> recent={{"Warning: Unknown Emulator",0,true,999},{"Unknown date",5,true},
        {"Older",5,true,10},{"New",5,true,30},{"Locked",5,false,50},{"Same time",5,true,30}};
    stats.update(recent,3);
    assert((stats.visible==std::vector<int>{3,5,2,1}));
    assert(stats.total==5 && stats.earned==4 && stats.warning);
    std::vector<Entry> sorted={{"Beta",5,false},{"alpha",5,false},{"Zed",10,true}};
    stats.update(sorted,0,1);assert((stats.visible==std::vector<int>{2,1,0}));
    stats.update(sorted,1,2);assert((stats.visible==std::vector<int>{1,0}));
    stats.update(recent,3,1);assert(stats.visible[0]==3);
    assert(nb::grayscale(0x80ffffffu)==0x80ffffffu);
    assert(nb::grayscale(0xff0000ffu)==0xff4c4c4cu);
    sample.resize(116,Entry{"Locked",5,false});
    stats.update(sample,2);
    assert(stats.visible.size()==1 && stats.percentage()=="0.87%");
    stats.earned=115;assert(stats.percentage()=="100.00%");
    std::vector<int> flags={0,1,0,1};
    auto enabled=[](int v){return v!=0;};
    assert(nb::cheatIndices(flags,0,enabled).size()==4);
    auto filteredIds=nb::cheatIndices(flags,1,enabled);
    assert(filteredIds.size()==2 && filteredIds[0]==1 && filteredIds[1]==3);
    flags[filteredIds[0]]=0;
    assert(nb::cheatIndices(flags,1,enabled).front()==3);
    assert(nb::cheatIndices(flags,2,enabled).size()==3);
    flags[3]=0;assert(nb::cheatIndices(flags,1,enabled).empty());
    sample.clear();stats.update(sample,0);assert(!stats.warning && stats.visible.empty() && !stats.percent());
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
#ifdef _WIN32
    std::string file="shelf-test.ini";
#else
    std::string file="/tmp/shelf-test.ini";
#endif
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
    auto reverse=shelfcache::near(ids,100,100,-1);
    assert(reverse[1]==ids[99] && reverse.back()==ids[72]);
    shelfcache::request({1,2,3},6303,2);
    shelfcache::stages[1]=1;shelfcache::stages[2]=0;shelfcache::stages[3]=0;
    unsigned priority;
    assert(shelfcache::pick(priority)==2 && priority==0); // visible front before selected spine
    shelfcache::stages[1]=2;shelfcache::stages[2]=1;
    assert(shelfcache::pick(priority)==2 && priority==1);
    shelfcache::request({3},6303);
    assert(!shelfcache::stages[1] && !shelfcache::stages[2]);
    assert(nb::selectFallback(6)==0x100000 && nb::selectFallback(2)==2 && nb::selectFallback(4)==4);
    for(int k=0;k<3;k++) {
        shelfcache::stages[3]=3;
        shelfcache::retryUpload(3);
        assert(shelfcache::stages[3]==(k<2?0:3));
    }
    shelfcache::request({2},6303);
    assert(shelfcache::uploadRetries[3]==0);
    shelfcache::Downloads net(4);
    auto now=shelfcache::Clock::now();
    net.failed(2,false,now);
    assert(!net.available(2,now) && net.available(1,now));
    assert(net.available(2,now+std::chrono::seconds(3)));
    net.failed(2,true,now);
    assert(!net.available(1,now) && net.available(1,now+std::chrono::seconds(10)));
    assert(!net.available(2,now+std::chrono::seconds(30)));
    shelfcache::stages[2]=2;
    assert(shelfcache::pick(priority,&net)==-1);
    nb::Pad p;
    assert(!p.poll(0,0,0));
    assert(p.poll(0x808,0,1));
    assert(p.poll(0x808,0,2000) && !nb::active);
    assert(p.poll(0x808,0,2001) && nb::active);
    assert(p.poll(0x808,0,2010) && !nb::key);
    p.poll(0,0,2100);
    p.poll(0x800,0,2200);
    assert(nb::key.exchange(0)==0x800);
    p.poll(0x800,0,2300);
    assert(!nb::key);
    for(unsigned stick:{2u,4u}) {
        assert(p.poll(stick,0,2400) && nb::key.exchange(0)==stick);
        assert(p.poll(stick,0,2401) && !nb::key);
        p.poll(0,0,2402);
    }
    assert(nb::wrap(-1,10)==9 && nb::wrap(10,10)==0);
}
