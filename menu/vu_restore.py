# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
root=Path("upstream/pcsx2")
mt=root/"MTVU.cpp"
s=mt.read_text()
a=s.index("\t\tvu1Thread.WriteCol(vif1);",s.index("bool SaveStateBase::mtvuFreeze()"))
b=s.index("\n\t}",a)
assert s[a:b].count("vu1Thread.Write")==6
s=s[:a]+"\t\t// Publish after SaveState.cpp restores VU1 memory and microcode."+s[b:]
assert s.count("Freeze(v);")==1
s=s.replace("Freeze(v);","Freeze(v);\n\t\tif (!IsSaving()) vu1Thread.vuCycles[i].store(v);")
mt.write_text('#include "NBVuRestore.h"\n'+s+'''
void NbPublishRestoredVU() {
    if (THREAD_VU1)
        nbvu::publish(vu1Thread,VU1,vif1,VU1_PROGSIZE,VU1_MEMSIZE);
}
''')
(root/"NBVuRestore.h").write_bytes(Path("menu/NBVuRestore.h").read_bytes())
ss=root/"SaveState.cpp"
s=ss.read_text()
marker='NbStateStep("Restoring timers and mappings");'
assert s.count(marker)==1
s=s.replace(marker,'''NbStateStep(THREAD_VU1 ? "Synchronizing restored VU1" : "VU1 single threaded");
    NbPublishRestoredVU();
    for (u32 i=0;i<std::size(SavestateEntries);++i) {
        const auto* entry=found[i];
        if(!entry || (entry->name!="vu1Memory.bin" && entry->name!="vu1MicroMem.bin")) continue;
        const bool micro=entry->name=="vu1MicroMem.bin";
        const auto length=micro?VU1_PROGSIZE:VU1_MEMSIZE;
        if(entry->size!=length || std::memcmp(entry->data,micro?vuRegs[1].Micro:vuRegs[1].Mem,length)!=0) {
            NbStateStep("VU1 verification failed");
            Error::SetString(error,"Restored VU1 memory mismatch");
            VMManager::Reset();
            return false;
        }
    }
    NbStateStep("VU1 state verified");
    '''+marker)
assert s.index('SavestateEntries[i]->FreezeIn(zf)') < s.index('NbPublishRestoredVU();') < s.index(marker)
ss.write_text('void NbPublishRestoredVU();\n'+s)
