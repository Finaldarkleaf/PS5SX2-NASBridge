# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
fe=Path("upstream/ps5/frontend")
(fe/"hub.h").write_bytes(Path("menu/hub.h").read_bytes())
def edit(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new)
app=fe/"fe_app.cpp"
s='#include "hub.h"\n'+app.read_text()
a=s.index("std::vector<nblib::Stat> stats(all.size());")
b=s.index("const std::vector<int> was",a)
s=s[:a]+'''auto show=hub::home().prepare(all,library,keep,m_show_hidden);
    '''+s[b:]
edit('if ((e.game.hidden && !m_show_hidden) || !library.visible(stats[e.index],e.game.file))','if (!show[e.index])')
edit("None, Search, Smb","None, Search, Smb, Collection")
edit('entry==Entry::Search?"Search games":','entry==Entry::Collection?"Collection name":entry==Entry::Search?"Search games":')
edit('if(mode==Entry::Smb)', '''if(mode==Entry::Collection) {
            auto& h=hub::home();
            h.open=true;
            if(h.create(text,m_games.empty()?std::string():nblib::library().id(m_games[m_selected].path))) h.row=7;
            return;
        }
        if(mode==Entry::Smb)''')
edit('else if(gridui::info)',Path("menu/home_input.inc").read_text().strip())
edit('else if(in.cross && !m_prev.cross) shelfcache::queue', '''else if(in.square && !m_prev.square) {
            gridui::info=false;hub::home().open=true;hub::home().row=0;hub::home().note.clear();
        }
        else if(in.cross && !m_prev.cross) shelfcache::queue''')
edit('if(in.details) gridui::info=true;', '''if(in.details) {
                if(m_games.empty()) hub::home().open=true;
                else gridui::info=true;
            }''')
edit('!m_games.empty() &&\n            ((in.layout','(!m_games.empty() || in.details) &&\n            ((in.layout')
edit('query.empty() && nblib::library().view!=nblib::All','query.empty() && (nblib::library().view!=nblib::All || !hub::home().active.empty())')
edit('db.view=in.circle?', 'hub::home().active.clear();db.view=in.circle?')
edit('nblib::names[db.view]', '(hub::home().active.empty()?std::string(nblib::names[db.view]):Fit(*m_fonts,hub::home().active,46*k,950*k))')
edit('nblib::library().view==nblib::All?Tr(Str::NoGames)', 'nblib::library().view==nblib::All && hub::home().active.empty()?Tr(Str::NoGames)')
edit('else if(nblib::library().view!=nblib::All) hint','else if(nblib::library().view!=nblib::All || !hub::home().active.empty()) hint')
edit('Cross   Refresh cover        Circle   Close','Cross   Refresh     Square   Library     Circle   Close')
edit('if(gridui::info && n)',Path("menu/home_draw.inc").read_text().strip())
edit('int target=prefs.grid?', 'int target=(hub::home().sort!=0 || prefs.view==nblib::Recent || prefs.view==nblib::Most) && !prefs.grid ? std::clamp(m_selected+(in.down?10:-10),0,int(m_games.size())-1):prefs.grid?')
edit('"Touchpad  Grid      Up / Down  A-Z      R3  Info"', '"Touchpad  Grid      R3  Info / Library"')
edit('m_games = std::move(games);','hub::resume.clear();\n\tm_games = std::move(games);')
Path("/tmp/home_filter.inc").write_text(s[s.index("int App::PositionOf("):s.index("void App::Sound(")])
app.write_text(s)
boot=fe.parent/"coreorbis/main-boot.cpp"
s='#include "../frontend/hub.h"\n'+boot.read_text()
edit('nblib::session().start(s_game_path);','''if(!hub::resume.empty() && hub::resume==s_game_path) {
    hub::resume.clear();
    const auto serial=VMManager::GetDiscSerial();
    const auto crc=VMManager::GetDiscCRC();
    int slot=serial.empty() || !crc?0:hub::latest([&](int i){
        return VMManager::GetSaveStateFileName(serial.c_str(),crc,i);
    });
    if(!slot) sys_notify("No matching save state. Starting normally.");
    else {
        Error load_error;
        if(!VMManager::LoadStateFromSlot(slot,false,&load_error))
            sys_notify("Could not load save state. Check Quick Settings.");
        else sys_notify(("Continuing from slot "+std::to_string(slot)).c_str());
    }
  }
  nblib::session().start(s_game_path);''')
boot.write_text(s)
