# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
root=Path("upstream/ps5")
fe=root/"frontend"
(fe/"nb_library.h").write_bytes(Path("menu/nb_library.h").read_bytes())
def edit(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new)
app=fe/"fe_app.cpp"
s='#include "nb_library.h"\n'+app.read_text()
edit('const auto it = std::lower_bound(m_index.begin(), m_index.end(), index); // m_index keeps Init\'s order',
     'const auto it = std::find(m_index.begin(), m_index.end(), index);')
edit('std::sort(all.begin(), all.end(), [](const Entry& a, const Entry& b) { return a.index < b.index; });','''auto& library=nblib::library();
    std::vector<nblib::Stat> stats(all.size());
    for(const auto& e:all) stats[e.index]=library.get(e.game.path);
    std::sort(all.begin(),all.end(),[&](const Entry& a,const Entry& b) {
        auto x=library.rank(stats[a.index]),y=library.rank(stats[b.index]);
        return x==y?a.index<b.index:x>y;
    });''')
edit('if (e.game.hidden && !m_show_hidden)','if ((e.game.hidden && !m_show_hidden) || !library.visible(stats[e.index],e.game.file))')
edit('m_selected = at >= 0 ? at : after >= 0 ? after : before >= 0 ? before : 0;', '''m_selected = at >= 0 ? at : (library.view==nblib::Most || library.view==nblib::Recent) ? 0 :
        after >= 0 ? after : before >= 0 ? before : 0;''')
edit('m_shelved.size() + static_cast<size_t>(std::count_if(m_games.begin()', 'std::count_if(m_shelved.begin(),m_shelved.end(),[](const Shelved& h){return h.game.hidden;}) + static_cast<size_t>(std::count_if(m_games.begin()')
edit('if (!m_released)\n\t\t\tm_released = !any;', '''if (!m_released)
            m_released = !any && !in.l2 && !in.r2;
        else if(m_sheet_anim<0.05f && ((in.l2 && !m_prev.l2) || (in.r2 && !m_prev.r2) ||
                (in.circle && !m_prev.circle && query.empty() && nblib::library().view!=nblib::All))) {
            auto& db=nblib::library();
            int keep=m_index.empty()?-1:Chosen();
            db.view=in.circle?nblib::All:(db.view+nblib::Count+(in.r2?1:-1))%nblib::Count;
            query.clear();m_held=0;
            ApplyHidden(keep);
            if(!db.save()) {m_note_text="Collection preference could not be saved";m_note_time=m_time;}
            Sound(Sfx::Move,0);
        }
        else if(!m_games.empty() && in.options && !m_prev.options) {
            auto& db=nblib::library();
            int keep=Chosen();
            const auto path=m_games[m_selected].path;
            m_held=0;
            if(!query.empty() && !hits) Sound(Sfx::Edge,0);
            else if(db.toggle(path)) {
                if(db.view==nblib::Favourites) {query.clear();ApplyHidden(keep);}
                Sound(Sfx::Move,0);
            } else {m_note_text="Favourite could not be saved";m_note_time=m_time;}
        }
        else if(!m_games.empty() && !in.left && !in.right && ((in.up && !m_prev.up) || (in.down && !m_prev.down))) {
            query.clear();m_held=0;
            int target=nblib::jump(m_games,m_selected,in.down?1:-1);
            Step(target-m_selected);
            m_scroll=float(m_selected);m_scroll_vel=0;
            Sound(Sfx::Move,0);
        }''')
edit('((in.cross && !m_prev.cross) || (in.options && !m_prev.options))','(in.cross && !m_prev.cross)')
edit('Tr(Str::NoGames), W * 0.5f','(nblib::library().view==nblib::All?Tr(Str::NoGames):"Empty collection  -  Circle for all games"), W * 0.5f')
edit('if (!clock.empty())\n\t\tm_fonts->AddText', '''if (!m_sheet_open && !m_account.open && entry==Entry::None) {
        auto& db=nblib::library();
        const auto stat=n?db.get(m_games[m_selected].path):nblib::Stat{};
        std::string heading=std::string("L2    ")+nblib::names[db.view]+"    R2";
        m_fonts->AddText(ui,heading.c_str(),W*0.5f,143*k,46*k,white,0.4f,Fonts::Center);
        if(n) {
            const int initial=nblib::letter(m_games[m_selected].title);
            std::string nav=std::string("Up / Down    A-Z    /    ")+(initial?char('A'+initial-1):'#');
            m_fonts->AddText(ui,nav.c_str(),W*0.5f,206*k,32*k,dim,0.3f,Fonts::Center);
            std::string info=stat.order?"Played "+nblib::duration(stat.seconds):"Unplayed";
            info+=stat.favourite?"     Options: Remove favourite":"     Options: Add favourite";
            m_fonts->AddText(ui,info.c_str(),W-margin,219*k,32*k,stat.favourite?accent:dim,0.2f,Fonts::Right);
        }
    }
    if (!clock.empty())
        m_fonts->AddText''')
edit('if(!query.empty()) hint(icon::Circle,nullptr,"Clear");','''if(!query.empty()) hint(icon::Circle,nullptr,"Clear");
        else if(nblib::library().view!=nblib::All) hint(icon::Circle,nullptr,"All games");''')
Path("/tmp/filter.inc").write_text(s[s.index("int App::PositionOf("):s.index("void App::Sound(")])
app.write_text(s)
boot=root/"coreorbis/main-boot.cpp"
s='#include "../frontend/nb_library.h"\n'+boot.read_text()
edit('  VMManager::Execute();\n  printf("[boot] Execute returned','  nblib::session().start(s_game_path);\n  VMManager::Execute();\n  printf("[boot] Execute returned')
edit('const int cpu_start = sceKernelGetCurrentCpu();','nblib::session().tick(VMManager::GetState()==VMState::Running);\n      const int cpu_start = sceKernelGetCurrentCpu();')
edit('nb_paused=true;','nb_paused=true;\n        nblib::session().tick(false,true);')
edit('if(VMManager::GetState()==VMState::Paused) VMManager::SetPaused(false);','if(VMManager::GetState()==VMState::Paused) VMManager::SetPaused(false);\n    nblib::session().tick(VMManager::GetState()==VMState::Running);')
edit('        orbis_back_to_menu(); // returns','        nblib::session().tick(false,true);\n        orbis_back_to_menu(); // returns')
edit('    printf("[boot] execute loop done','    nblib::session().tick(false,true);\n    printf("[boot] execute loop done')
boot.write_text(s)
