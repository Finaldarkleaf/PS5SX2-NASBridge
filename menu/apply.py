# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
root = Path("upstream")
boot = root / "ps5/coreorbis/main-boot.cpp"
gs = root / "pcsx2/GS/Renderers/Common/GSRenderer.cpp"
b = boot.read_text()
# Self-exec is resolved by the shell in the new app sandbox. Adapted from
# Swordpdf/PS5SX2 commit 105db9ff. Keep the watcher stat path unchanged.
old = '''  const char* path = "/data/homebrew/PPSA99203/eboot.bin";
  struct stat st{};
  if (stat(path, &st) != 0)
    path = "/app0/eboot.bin";'''
assert b.count(old) == 2
b = b.replace(old, '  const char* path = "/app0/eboot.bin";')
b = b.replace("static std::atomic<int> g_orbis_rumble_pct{100};",
              "static std::atomic<int> g_orbis_rumble_pct{100};\n" + Path("menu/input.inc").read_text())
start = b.index("      // vk-285-113: L2 + D-pad down held")
end = b.index("      orbis_pad_apply(port1, d);",start)
b = b[:start] + b[end:]
first = b.index("      // vk-285-117 (AI-assisted): save and load the state")
b = b[:first] + """      const long long menu_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
          std::chrono::steady_clock::now().time_since_epoch()).count();
      if (NasBridgeInput(d.buttons,d.l2,menu_ms))
      {
        d.buttons = 0;
        d.l2 = d.r2 = 0;
        d.lx = d.ly = d.rx = d.ry = 128;
        d.rest[40] = 0;
      }
""" + b[first:]
assert 'orbis_open_settings_browser();' not in b
assert 'FileMcd_EmuClose();' in b and 'cdvdSaveNVRAM();' in b
boot.write_text(b)
g = gs.read_text()
marker = 'extern std::atomic<int> g_orbis_filter_cycle;'
assert marker in g
g = g.replace(marker,marker+'\nextern std::atomic<int> nb_filter_delta;')
marker = 'const int cyc = g_orbis_filter_cycle.load(std::memory_order_relaxed);'
assert g.count(marker)==1
g = g.replace(marker,'if (const int delta=nb_filter_delta.exchange(0)) OrbisApplyMode(s_orbis_mode + delta, false);\n\t'+marker)
marker = "static void OrbisDrawPanels()"
assert g.count(marker) == 1 and g.count('OrbisDrawQrPanel();')==1
g = g.replace(marker, Path("menu/panel.inc").read_text()+'\n'+marker)
g = g.replace('OrbisDrawQrPanel();','OrbisDrawQrPanel();\n\tDrawNasBridgeSettings();')
gs.write_text(g)
