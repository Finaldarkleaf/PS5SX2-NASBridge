# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
path=Path('upstream/ps5/coreorbis/orbis-shims/OrbisNfs.cpp')
src=path.read_text()
def insert(marker,code):
    global src
    assert src.count(marker)==1,marker
    src=src.replace(marker,code+'\n'+marker)

insert('struct SmbClient {','''static std::atomic<uint64_t> smbDataHits{},smbDataReads{};
extern "C" uint64_t nb_smb_data_count(int hits) {
    return hits?smbDataHits.load():smbDataReads.load();
}''')
insert('    bool abandoned = false;', '    std::atomic<bool> retired{false};')
insert('        s.smb=next;', '        s.smb->retired=true;')
insert('    bool changed=false;', '''    // Extra buffers are allocated only on seeks. Up to 384 KiB per SMB handle.
    struct Recent {
        std::vector<uint8_t> data;
        uint64_t start=0;
    } recent[3];
    unsigned replace=0;
    void invalidate() {
        window_len=0;
        for(auto& r:recent) r.data.clear();
    }
    void remember() {
        if(!window_len) return;
        auto& slot=recent[replace++%3];
        slot.start=window_at;
        const size_t len=std::min<size_t>(window_len,128*1024);
        slot.data.assign(window.begin(),window.begin()+len);
    }
    size_t cached(uint8_t* dst,size_t remaining,uint64_t at) const {
        for(const auto& r:recent) {
            if(at<r.start || at-r.start>=r.data.size()) continue;
            const size_t offset=static_cast<size_t>(at-r.start);
            const size_t k=std::min(remaining,r.data.size()-offset);
            std::memcpy(dst,r.data.data()+offset,k);
            return k;
        }
        return 0;
    }''')
insert('    auto* handle=smb2_open(next->ctx,f.inner.c_str(),O_RDONLY);','    f.invalidate();')
insert('        ++smbAttempts;', '        f.invalidate();')
insert(''+chr(9)+'f.ahead = off == f.last_end ?', '''    const bool smb=bool(f.owner);
    if(smb) {
        ++smbDataReads;
        if(f.changed) { errno=EIO; f.error=true; return -1; }
        if(f.owner->retired.load()) f.invalidate();
    }
    const auto before=f.fetches;
    bool seek=smb && off!=f.last_end;''')
insert(chr(9)*2+'const size_t left = n - done;', '''        if(smb) {
            const size_t k=f.cached(dst+done,n-done,at);
            if(k) { done+=k; continue; }
        }''')
insert(chr(9)*2+'if (f.window.size() < kMaxAhead)', '''        if(seek) { f.remember(); seek=false; }''')
insert(chr(9)+'f.last_end = off + done;', '''    if(smb && done==n && before==f.fetches) ++smbDataHits;''')
src='#include <chrono>\n'+src
insert('struct SmbClient {','''static std::atomic<uint64_t> nbWireBytes{},nbWireUs{},nbWireCalls{};
extern "C" uint64_t nb_wire(int field) {
    return field==0?nbWireBytes.load():field==1?nbWireUs.load():nbWireCalls.load();
}''')
line='int rc=smb2_pread(f.owner->ctx,f.remote,dst,std::min<size_t>(count,limit),off);'
assert src.count(line)==1
src=src.replace(line,'''auto started=std::chrono::steady_clock::now();
        '''+line+'''
        if(rc>0) {
            nbWireUs+=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-started).count();
            nbWireBytes+=rc;++nbWireCalls;
        }''')
path.write_text(src)
