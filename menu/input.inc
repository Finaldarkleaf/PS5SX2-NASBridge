// SPDX-License-Identifier: GPL-3.0-or-later
// Called on the pad thread before remapping. Values apply to this session.
extern std::atomic<int> g_orbis_overlay_mode, g_orbis_fps_graph;
std::atomic<int> nb_row{-1}, nb_vibration{1}, nb_strength{100}, nb_filter_delta{0};

static bool NasBridgeInput(unsigned buttons, unsigned l2, long long now)
{
    static long long start=-1;
    static unsigned prev=0;
    static bool releasing=false;
    const bool chord=(buttons & 0x40u) && ((buttons & 0x100u) || l2>=200);
    const unsigned edge=buttons & ~prev;
    prev=buttons;
    if (!chord) start=-1;
    if (releasing) {
        releasing=(buttons & 0x61f0u) || l2>=200;
        return true;
    }
    int row=nb_row.load();
    // Pass the return chord through to the existing touchpad edge handler.
    if (row>=0 && (buttons & 0x100c00u)==0x100c00u) {
        nb_row.store(-1);
        return false;
    }
    if (row<0) {
        if (!chord) return false;
        if (start<0) start=now;
        if (now-start<2000) return false;
        nb_vibration.store(g_orbis_rumble_on.load());
        nb_strength.store(g_orbis_rumble_pct.load());
        nb_row.store(0);
        releasing=true;
        return true;
    }
    if ((edge&0x2000u) || (row==5 && (edge&0x4000u))) {
        nb_row.store(-1);
        releasing=true;
        if (!(edge&0x2000u)) g_orbis_state_request.store(3);
        return true;
    }
    if (edge&0x50u) nb_row.store((row+((edge&0x10u)?5:1))%6);
    else if (edge&0x40a0u) {
        int delta=(edge&0x80u)?-1:1;
        switch(row) {
        case 0: nb_filter_delta.fetch_add(delta); break;
        case 1: g_orbis_overlay_mode.store((std::clamp(g_orbis_overlay_mode.load(),-1,2)+5+delta)%4-1); break;
        case 2: g_orbis_fps_graph.store(!g_orbis_fps_graph.load()); break;
        case 3: nb_vibration.store(!g_orbis_rumble_on.load()); g_orbis_rumble_on.store(nb_vibration.load()); break;
        case 4: nb_strength.store(std::clamp(nb_strength.load()+10*delta,25,200)); g_orbis_rumble_pct.store(nb_strength.load()); break;
        }
    }
    return true;
}
