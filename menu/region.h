#pragma once
#include <string>
inline void nbRegion(std::string& region, const std::string& s) {
    if(!region.empty() || s.size()!=10 || s[4]!='-' || s.find_first_not_of("0123456789",5)!=std::string::npos) return;
    auto p=s.substr(0,4);
    if(p=="SLUS"||p=="SCUS")region="USA";
    else if(p=="SLES"||p=="SCES")region="Europe";
    else if(p=="SLPS"||p=="SLPM"||p=="SCPS")region="Japan";
    else if(p=="SLKA"||p=="SCKA")region="Korea";
    else if(p=="SLAJ"||p=="SCAJ")region="Asia";
}
