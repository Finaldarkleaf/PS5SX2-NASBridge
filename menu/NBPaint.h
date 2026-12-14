// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
namespace nb {
inline std::shared_ptr<Pixels> compose(const Frame& f,const Image& art,const fe::Fonts& font) {
    auto result=std::make_shared<Pixels>(width*height,0);
    auto& px=*result;
    using Color=uint32_t;
    constexpr Color white=0xfffffaf9, muted=0xffd9cdc6, lavender=0xffffc8bc,
        ink=0xff281928, gold=0xff8fd5ff;
    auto box=[&](int x,int y,int w,int h,int r,Color c) {
        for(int j=0;j<h;j++) {
            int dy=std::max(0,r-1-std::min(j,h-1-j));
            int inset=r-int(std::sqrt(float(r*r-dy*dy)));
            std::fill_n(px.data()+(y+j)*width+x+inset,w-2*inset,c);
        }
    };
    auto text=[&](int x,int y,int limit,int size,std::string s,Color c,bool right=false) {
        if(s.empty()) return;
        if(font.Measure(s.c_str(),size)>limit-4) {
            while(!s.empty() && font.Measure((s+"...").c_str(),size)>limit-4) {
                size_t at=s.size()-1;
                while(at && (s[at]&0xc0)==0x80) --at;
                s.resize(at);
            }
            s+="...";
        }
        std::vector<uint8_t> mask;
        int w,h,base;
        font.Raster(s.c_str(),size,mask,w,h,base);
        if(right) x+=limit-w;
        y-=h/2;
        for(int j=0;j<h;j++) for(int i=0;i<w;i++) {
            unsigned a=mask[j*w+i];
            if(!a || unsigned(x+i)>=width || unsigned(y+j)>=height) continue;
            auto& pixel=px[(y+j)*width+x+i];
            Color out=pixel&0xff000000u;
            for(int shift:{0,8,16})
                out|=((((c>>shift)&255)*a+((pixel>>shift)&255)*(255-a)+127)/255)<<shift;
            pixel=out;
        }
    };
    box(0,0,width,height,46,0xb8bca999);
    box(2,2,width-4,height-4,44,0xee211410);
    box(18,18,418,864,32,0xe53a271e);
    box(48,52,10,29,5,lavender);
    text(72,66,325,26,"PS5SX2-NASBridge",white);
    int aw=f.badge?192:f.states?360:252,ah=f.badge?192:f.states?270:354;
    if(!f.notice.empty()) text(820,56,300,17,f.notice,gold);
    int ax=(454-aw)/2,ay=128+(354-ah)/2;
    box(ax-3,ay-3,aw+6,ah+6,12,0xff60453e);
    box(ax,ay,aw,ah,8,0xff1f1412);
    if(art.w && art.h && art.pixels.size()==size_t(art.w)*art.h) {
        float scale=std::min(float(aw)/art.w,float(ah)/art.h);
        int w=int(art.w*scale),h=int(art.h*scale);
        for(int j=0;j<h;j++) for(int i=0;i<w;i++)
            px[(ay+(ah-h)/2+j)*width+ax+(aw-w)/2+i]=0xff000000|art.pixels[(j*art.h/h)*art.w+i*art.w/w];
    } else text(ax+12,305,aw-20,25,f.states?"No preview available":"No cover",muted);
    if(!f.unlockedAt.empty()) text(48,492,360,20,f.unlockedAt,lavender);
    if(f.states) text(48,120,360,24,"Save preview   /   "+f.label[f.selected],lavender);
    std::string title=f.game;
    size_t split=title.size();
    while(split>0 && font.Measure(title.substr(0,split).c_str(),31)>352) {
        auto space=title.rfind(' ',split-1);
        if(space==std::string::npos || space==0) break;
        split=space;
    }
    text(48,539,360,31,title.substr(0,split),white);
    if(split<title.size()) text(48,578,360,31,title.substr(split+1),white);
    text(48,629,355,24,f.serial,lavender);
    box(48,667,354,1,0,0xff65504a);
    text(48,714,354,25,f.time,white);
    text(48,772,354,25,f.performance,white);
    text(48,829,354,24,f.network,lavender);
    text(482,56,330,24,"L1   "+f.prev,muted);
    text(1120,56,366,24,f.next+"   R1",muted,true);
    text(477,123,545,46,f.title,white);
    text(1024,126,462,23,f.scope,lavender,true);
    if(f.completion>=0) {
        box(482,166,1004,6,3,0xff4e3833);
        int fill=(1004*f.completion+5000)/10000;
        if(fill) box(482,166,fill,6,std::min(3,fill/2),lavender);
    } else box(482,169,1004,2,0,0xff4e3833);
    for(int i=0;i<9;++i) {
        if(f.label[i].empty()) continue;
        int y=188+58*i;
        bool sel=f.selected==i;
        if(sel) {
            box(468,y,1030,55,17,f.confirm?gold:0xffffe9e4);
            box(477,y+12,5,31,2,0xffb44867);
        }
        if(f.enabled[i]) box(1404,y+19,16,16,8,sel?0xff367232:0xff81e66c);
        text(500,y+27,f.restart[i]?505:f.enabled[i]?580:610,29,f.label[i],sel?ink:white);
        if(f.restart[i]) text(1010,y+27,104,20,"Restart",sel?ink:gold);
        text(1124,y+27,346,26,f.value[i],sel?ink:lavender,true);
    }
    if(f.total>9) {
        int h=std::max(20,519*9/f.total);
        box(1505,188,5,519,2,0xff4e3833);
        box(1505,188+(519-h)*f.first/(f.total-9),5,h,2,lavender);
    }
    box(482,726,1004,2,0,0xff4e3833);
    std::string detail=f.status.empty()?"Game paused":f.status;
    auto tone=f.confirm||f.restart[f.selected]?gold:lavender;
    for(int line=0;line<3 && !detail.empty();++line) {
        size_t cut=detail.size();
        if(line<2) while(font.Measure(detail.substr(0,cut).c_str(),22)>990) {
            auto prev=detail.rfind(' ',cut-1);
            if(prev==std::string::npos || !prev) break;
            cut=prev;
        }
        text(482,747+line*25,1000,22,detail.substr(0,cut),tone);
        detail.erase(0,cut+1);
    }
    text(482,836,760,23,f.hint,white);
    text(1236,836,250,25,"Circle   Resume",muted,true);
    return result;
}
}
