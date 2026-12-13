// SPDX-License-Identifier: GPL-3.0-or-later
#include "model.h"
#include <cassert>
int main() {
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
