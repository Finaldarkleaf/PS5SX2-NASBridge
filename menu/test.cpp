#include <atomic>
#include <algorithm>
#include <cassert>
std::atomic<int> g_orbis_state_request{0}, g_orbis_overlay_mode{-1}, g_orbis_fps_graph{0},
    g_orbis_rumble_on{1}, g_orbis_rumble_pct{100};
#include "input.inc"
int main() {
    long long t=0;
    auto press=[&](unsigned mask){ return NasBridgeInput(mask,0,t++); };
    auto tap=[&](unsigned mask){press(mask);press(0);};
    auto open=[&]{
        assert(!press(0x140));
        t+=2000;
        assert(press(0x140));
        assert(press(0x140));
        press(0);
        assert(nb_row==0);
    };
    open();
    tap(0x20); assert(nb_filter_delta==1);
    tap(0x40); tap(0x20); assert(g_orbis_overlay_mode==0);
    tap(0x40); tap(0x4000); assert(g_orbis_fps_graph==1);
    tap(0x40); tap(0x80); assert(!g_orbis_rumble_on);
    tap(0x40); tap(0x80); assert(g_orbis_rumble_pct==90);
    for (int i=0;i<15;i++) tap(0x20);
    assert(g_orbis_rumble_pct==200);
    for (int i=0;i<25;i++) tap(0x80);
    assert(g_orbis_rumble_pct==25);
    tap(0x2000); assert(nb_row==-1 && !g_orbis_state_request);
    open();
    assert(!press(0x100c00u) && nb_row==-1);
    press(0);
    open();
    tap(0x10); assert(nb_row==5);
    tap(0x4000); assert(nb_row==-1 && g_orbis_state_request==3);
}
