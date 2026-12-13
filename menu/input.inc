// SPDX-License-Identifier: GPL-3.0-or-later
static bool NasBridgeInput(unsigned buttons,int trigger,long long now)
{
    static nb::Pad pad;
    static bool seen=false;
    if(seen && !nb::active) { pad.block=true; seen=false; }
    bool consume=pad.poll(buttons,trigger,now);
    if(!seen && nb::active) {
        seen=true;
        g_orbis_state_request.store(7);
    }
    return consume;
}
