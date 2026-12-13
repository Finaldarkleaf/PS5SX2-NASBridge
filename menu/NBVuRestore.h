// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace nbvu {
// Invoke only after the save entries have populated the shared VU1 buffers.
// The PS5 worker copies data into its ring at enqueue time and defers its wakeup.
template<class Worker,class Registers,class Vif>
void publish(Worker& worker,Registers& regs,Vif& vif,unsigned microSize,unsigned dataSize) {
    worker.WriteCol(vif);
    worker.WriteRow(vif);
    worker.WriteMicroMem(0,regs.Micro,microSize);
    worker.WriteDataMem(0,regs.Mem,dataSize);
    worker.WriteVIRegs(&regs.VI[0]);
    worker.WriteVFRegs(&regs.VF[0]);
    worker.WaitVU();
}
}
