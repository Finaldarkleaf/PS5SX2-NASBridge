// SPDX-License-Identifier: GPL-3.0-or-later
#include "NBVuRestore.h"
#include <cassert>
#include <cstdio>
#include <vector>
struct Regs {unsigned char Micro[16384]{},Mem[16384]{};int VI[32]{},VF[32]{};};
struct Worker {
    Regs& r;
    std::vector<unsigned char> code,data;
    int calls=0;
    void WriteCol(int&){++calls;}
    void WriteRow(int&){++calls;}
    void WriteMicroMem(int,unsigned char* p,unsigned size){code.assign(p,p+size);++calls;}
    void WriteDataMem(int,unsigned char* p,unsigned size){data.assign(p,p+size);++calls;}
    void WriteVIRegs(int*){++calls;}
    void WriteVFRegs(int*){++calls;}
    void WaitVU(){
        assert(calls==6 && code.size()==16384 && data.size()==16384);
        for(int i=0;i<16384;i++){r.Micro[i]=code[i];r.Mem[i]=data[i];}
        calls=0;
    }
};
int main(){
    Regs r;Worker w{r};int vif=0;
    // Reproduce a delayed startup packet overwriting the just-loaded bytes.
    w.WriteMicroMem(0,r.Micro,16384);w.WriteDataMem(0,r.Mem,16384);w.calls+=4;
    r.Micro[0]=1;r.Mem[0]=2;w.WaitVU();assert(!r.Micro[0] && !r.Mem[0]);
    for(int pass=1;pass<=3;pass++) {
        for(int i=0;i<16384;i++){r.Micro[i]=(i+pass)%256;r.Mem[i]=(i*3+pass)%256;}
        nbvu::publish(w,r,vif,16384,16384);
        assert(w.calls==0);
        for(int i=0;i<16384;i++)assert(r.Micro[i]==(i+pass)%256 && r.Mem[i]==(i*3+pass)%256);
    }
    puts("VU restore verified: deferred stale write reproduced, three full buffer round trips");
}
