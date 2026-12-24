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
b = b[:start] + "      d.buttons = nb::selectFallback(d.buttons);\n" + b[end:]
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
(boot.parent/"include-orbis/NBMenu.h").write_text(Path("menu/model.h").read_text())
b='#include "NBMenu.h"\n'+b
assert b.count("int main()")==1
b=b.replace("int main()",Path("menu/runtime.inc").read_text()+"\nint main()")
marker="      if (st == VMState::Running)"
assert b.count(marker)==1
b=b.replace(marker,"      if (nb_paused && st==VMState::Paused) { NbLoop(); continue; }\n"+marker)
b=b.replace("  s32 overlay = -1;",'''  auto nbPref=[&](const char* key,int def,int max) {
    s32 value=def;
    return si.GetIntValue("PS5SX2",key,&value) && value>=0 && value<=max?int(value):def;
  };
  nb::corner=nbPref("NBCorner",0,3);
  nb::scale=nbPref("NBSize",1,3);
  nb::shortcut=nbPref("NBShortcut",0,2);
  nbstate::interval=nbPref("NBInterval",0,4);
  nb::autosave=nbPref("NBAuto",1,1);
  s32 overlay = -1;''')
boot.write_text(b)
stub=root/"tests/ctest/core/StubHost.cpp"
raw=stub.read_text()
marker="else if (req == 3)"
assert raw.count(marker)==1
poll='const int req = g_orbis_state_request.exchange(0, std::memory_order_acq_rel);'
assert raw.count(poll)==1
raw=raw.replace(poll,poll+'\n\t::NbResumeTick(req!=0);')
stub.write_text("void NbResumeTick(bool);\nvoid NbPauseCpu();\n"+raw.replace(marker,"else if (req == 7) { ::NbPauseCpu(); }\n\t"+marker))
g='#include "NBMenu.h"\n'+gs.read_text()
marker = "static void OrbisDrawPanels()"
assert g.count(marker)==1
g=g.replace(marker,Path("menu/panel.inc").read_text()+"\n"+marker)
start=g.index("const float x1 = ww - 20.0f, x0 = x1 - static_cast<float>(s_box_w);")
end=g.index("g_gs_device->PresentRect(s_tex",start)
g=g[:start]+'''const int corner=nb::corner.load();
    const float factor=0.75f+0.25f*nb::scale.load();
    const float bw=s_box_w*factor,bh=s_box_h*factor;
    const float x0=(corner&1)?20.0f:ww-20.0f-bw,x1=x0+bw;
#ifdef ORBIS_VULKAN
    const bool bottom=corner>=2;
#else
    const bool bottom=corner<2;
#endif
    const float y0=bottom?wh-40.0f-bh:40.0f,y1=y0+bh;
    '''+g[end:]
# Gameplay (including generated frames and FPS-off) uses OrbisGLOSD.
# PresentCurrentFrame below is the independent paused redraw path.
anchor="OrbisDrawQrPanel();"
assert g.count(anchor)==1 and g.count("OrbisDrawPanels();")==2
g=g.replace(anchor,anchor+"\n\tDrawNasBridgeTracker();")
assert "OrbisGLOSD();" in g and "OrbisGLOSD(true);" in g
at=g.index("EndPresentFrame();",g.index("void GSRenderer::PresentCurrentFrame()"))
gs.write_text(g[:at]+"DrawNasBridgeSettings();\n\t\t\t"+g[at:])

for header in ['NBPaint.h','NBPreview.h']:
    (boot.parent/"include-orbis"/header).write_bytes((Path('menu')/header).read_bytes())
frontend=root/'ps5/frontend/fe_ps5.cpp'
source=frontend.read_text()
marker='const GameInfo& g = games[static_cast<size_t>(chosen)];'
assert source.count(marker)==1
frontend.write_text('extern "C" void nb_selected_title(const char*);\n'+source.replace(marker,marker+'\n\tnb_selected_title(g.title.c_str());'))
marker='s_fps = static_cast<unsigned>(static_cast<double>(s_count) / dt + 0.5);'
source=gs.read_text()
assert source.count(marker)==1
gs.write_text(source.replace(marker,marker+'\n\t\tnb::fps.store(s_fps,std::memory_order_relaxed);'))

# Bounded checkpoints only during a shelf restore, no per-frame disk writes.
ss=root/"pcsx2/SaveState.cpp"
code='extern "C" void NbStateStep(const char*);\n'+ss.read_text()
def before(line,step):
    global code
    assert code.count(line)==1,line
    code=code.replace(line,'NbStateStep("'+step+'");\n\t'+line)
before("PreLoadPrep();","File validated, synchronizing")
before("const std::vector<u8> buffer(internal->data, internal->data + internal->size);","Loading internal state")
before("PostLoadPrep();","Restoring timers and mappings")
before("zip_file_t* zf = orbis_zip_mem_fopen(found[i]->data, found[i]->size);","Restoring component")
code=code.replace('NbStateStep("Restoring component");','NbStateStep(SavestateEntries[i]->GetFilename());')
for token in ["rcntFreeze","gsFreeze","vuMicroFreeze","vuJITFreeze","gifFreeze","mtvuFreeze","cdrFreeze","cdvdFreeze"]:
    line=("bool okay = " if token=="rcntFreeze" else "okay = okay && ")+token+"();"
    assert code.count(line)==1,line
    code=code.replace(line,'if (!IsSaving()) NbStateStep("'+token+'");\n\t'+line)
ss.write_text(code)

# One settings transaction for all enabled cheat groups on the current game.
frontend=root/"ps5/frontend"
header=frontend/"fe_options.h"
code=header.read_text()
anchor="bool Step(const Row& r, int dir);"
assert code.count(anchor)==1
header.write_text(code.replace(anchor,anchor+"""
    bool NbEnabled(const Row& r) const {return CheatOn(r.label);}
    unsigned NbCount() const {return unsigned(m_own.cheats.size());}
    bool NbDisableAll();
    bool NbDisplayReset(const std::vector<settings::Change>& changes) {return Save(changes);}"""))
source=frontend/"fe_options.cpp"
code=source.read_text()
anchor="bool OptionsSheet::SetCheat("
assert code.count(anchor)==1
source.write_text(code.replace(anchor,"""bool OptionsSheet::NbDisableAll()
{
    if(m_global || m_own.cheats.empty()) return false;
    std::vector<Change> changes;
    for(const auto& group:m_own.cheats)
        changes.push_back({Change::CheatOff,group,{}});
    changes.push_back({Change::Set,"EmuCore/EnableCheats","false"});
    return Save(changes);
}

"""+anchor).replace('c.description.empty() ? c.file : c.description + " (" + c.file + ")"','c.description'))

# Protect global and per-game INIs without scanning the library or touching saves.
(frontend/"NBProtect.h").write_bytes(Path("menu/protect.h").read_bytes())
def inject(path, edits):
    data='#include "NBProtect.h"\n'+path.read_text()
    for old,new in edits:
        assert data.count(old)==1,old
        data=data.replace(old,new)
    path.write_text(data)
inject(source, [
    ('ReadFile(m_path, text);','nbprotect::protect(m_path);\n\tReadFile(m_path, text);'),
    ('ReadFile(m_paths.gs_ini, g);','nbprotect::protect(m_paths.gs_ini);\n\t\tReadFile(m_paths.gs_ini, g);'),
    ('if (!EditSettingsFile(m_path,','if (!nbprotect::protect(m_path)) { m_status="Backup unavailable. Settings unchanged"; return false; }\n\tif (!EditSettingsFile(m_path,'),
    ('if (!ApplyRecommended(m_path,','if (!nbprotect::protect(m_path)) { m_status="Backup unavailable. Settings unchanged"; return false; }\n\t\t\t\tif (!ApplyRecommended(m_path,')
])
# An intentionally empty reset should never be confused with a truncated file.
inject(frontend/"fe_settings.cpp", [
    ('if (!WriteFileAtomic(path, out))','if (out.find_first_not_of(" \\t\\r\\n")==std::string::npos) out="# Defaults\\n";\n\tif (!WriteFileAtomic(path, out))')
])
b=boot.read_text()
for anchor,expr in [('orbis_boot_log_release("after the jailbreak");','"/data/PCSX2/gs.ini"'),
                    ('s_game_ini_path = "/data/PCSX2/settings/" + stem + ".ini";','s_game_ini_path')]:
    assert b.count(anchor)==1,anchor
    b=b.replace(anchor,anchor+'\n  nbprotect::protect('+expr+');')
boot.write_text(b)
