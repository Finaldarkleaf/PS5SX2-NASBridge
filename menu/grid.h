// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <vector>
#include <algorithm>
namespace gridui {
inline bool info=false;
struct Page {
    int rows,cols,count,first;
    Page(int density,int pos): rows(2+density),cols(rows*3),count(rows*cols),first(pos/count*count) {}
    int move(int pos,int dir,int n) const {
        return std::clamp(pos+dir*cols,0,n-1);
    }
    std::vector<int> visible(const std::vector<int>& ids,int pos,int dir=1) const {
        std::vector<int> out;
        if(ids.empty()) return out;
        out.push_back(ids[pos]);
        for(int j=first;j<std::min(int(ids.size()),first+count);++j)
            if(j!=pos) out.push_back(ids[j]);
        for(int d=0;d<8;d++) {
            int j=dir>0?first+count+d:first-1-d;
            if(j>=0 && j<int(ids.size())) out.push_back(ids[j]);
        }
        return out;
    }
};
}
