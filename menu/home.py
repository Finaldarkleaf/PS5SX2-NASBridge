# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
fe=Path("upstream/ps5/frontend")
(fe/"hub.h").write_bytes(Path("menu/hub.h").read_bytes())
def edit(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new)
(fe/"nb_state.h").write_bytes(b"#define NB_CONSOLE 1\n"+Path("menu/nb_state.h").read_bytes())
platform=fe/"fe_ps5.cpp"
s=platform.read_text()
edit('static long long SettingsLogLocalTime(long long utc)', '''extern "C" bool nb_console_time(long long utc,long long* result,bool* twelve) {
    KernelTimesec sec[2]={};
    uint64_t dst[2]={};
    time_t local=0;
    if(sceKernelConvertUtcToLocaltime(static_cast<time_t>(utc),&local,sec,dst)!=0) return false;
    static const bool use12=[](){int v=1;return sceSystemServiceParamGetInt(3,&v)==0 && v==0;}();
    *twelve=use12;*result=local;return true;
}
static long long SettingsLogLocalTime(long long utc)''')
platform.write_text(s)
app=fe/"fe_app.cpp"
s='#include "../coreorbis/include-orbis/NBRecord.h"\n#include <algorithm>\n#include "../coreorbis/include-orbis/NBMenu.h"\n#include "../coreorbis/include-orbis/NBPreview.h"\n#include "nb_state.h"\n#include "hub.h"\n'+app.read_text()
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
edit('else if(in.cross && !m_prev.cross) shelfcache::queue', '''else if(in.triangle && !m_prev.triangle) {
            const auto& game=m_games[m_selected];
            if(game.damaged.empty() && BiosReady() && nbstate::inspect(game.path,game.serial)) {
                gridui::info=false;nbstate::prompt=true;resumeDirty=true;
            } else Sound(Sfx::Edge,0);
        }
        else if(in.square && !m_prev.square) {
            gridui::info=false;hub::home().open=true;hub::home().page=0;hub::home().row=0;hub::home().note.clear();
        }
        else if(in.cross && !m_prev.cross) shelfcache::queue''')
edit('if(in.details) gridui::info=true;', '''if(in.details) {
                if(m_games.empty()) hub::home().open=true;
                else gridui::info=true;
            }''')
edit('!m_games.empty() &&\n            ((in.layout','(!m_games.empty() || in.details) &&\n            ((in.layout')
edit('query.empty() && nblib::library().view!=nblib::All','query.empty() && (nblib::library().view!=nblib::All || hub::home().filtered() || !hub::home().active.empty())')
edit('db.view=in.circle?', 'hub::home().active.clear();hub::home().added=false;if(in.circle) hub::home().clear();db.view=in.circle?')
edit('nblib::names[db.view]', 'Fit(*m_fonts,hub::home().caption(hub::home().active.empty()?std::string(nblib::names[db.view]):hub::home().active),46*k,1100*k)')
edit('nblib::library().view==nblib::All?Tr(Str::NoGames)', 'nblib::library().view==nblib::All && !hub::home().filtered() && hub::home().active.empty()?Tr(Str::NoGames)')
edit('else if(nblib::library().view!=nblib::All) hint','else if(nblib::library().view!=nblib::All || hub::home().filtered() || !hub::home().active.empty()) hint')
edit('Cross   Refresh cover        Circle   Close','L3 View   Cross Refresh   Square Library   Triangle Resume   Circle Close')
edit('if(gridui::info && n)',Path("menu/home_draw.inc").read_text().strip())
edit('int target=prefs.grid?', 'int target=(hub::home().sort!=0 || prefs.view==nblib::Recent || prefs.view==nblib::Most) && !prefs.grid ? std::clamp(m_selected+(in.down?10:-10),0,int(m_games.size())-1):prefs.grid?')
edit('"Touchpad  Grid      Up / Down  A-Z      R3  Info"', '"Touchpad  Grid      R3  Info / Library"')
edit('m_games = std::move(games);','hub::resume.clear();nbstate::manual=nbstate::recovering=false;nbstate::refresh();\n\tm_games = std::move(games);')
edit('line(1030,42,stat.order?"Playtime    "+nblib::duration(stat.seconds):"Unplayed"', 'line(1030,42,stat.order?"Playtime    "+nblib::duration(stat.seconds)+(stat.played>0?"     Last played   "+nbstate::localStamp(stat.played):std::string()):"Unplayed"')
edit('line(1180,34,"CUSTOM ARTWORK",accent);','''auto& browser=hub::home();
        auto& meta=browser.details(item.serial);
        std::string spoken;
        for(auto& lang:browser.speech[Chosen()]) spoken+=(spoken.empty()?"":", ")+lang;
        line(1110,34,"Languages   "+spoken,dim);
        std::string credits;
        if(!meta.developer.empty()) credits+="Dev   "+meta.developer+"    ";
        if(!meta.publisher.empty()) credits+="Pub   "+meta.publisher;
        line(1170,34,credits,dim);
        line(1230,34,meta.genre+"    "+meta.year,dim);
        auto rec=m_account.account.saved?nbra::lookup(m_account.account.username,item.serial):nbra::Record{};
        if(rec.total) {
            line(1295,34,"RA Casual    "+std::to_string(rec.earned)+" / "+std::to_string(rec.total)+"    "+rec.percent()+"    "+std::to_string(rec.score)+" / "+std::to_string(rec.points)+" pts",accent);
            if(!rec.recent.empty()) line(1350,32,"Latest    "+rec.recent,white);
        } else line(1310,32,"CUSTOM ARTWORK",accent);''')
edit('line(1260,36,','line(1410,32,')
edit('line(1390,38,','line(1470,32,')
edit('if (e.index == keep)','if (e.index == keep || e.index==libraryPreferred)')
edit('auto show=hub::home().prepare(all,library,keep,m_show_hidden);','''auto& browser=hub::home();
    auto show=browser.prepare(all,library,keep,m_show_hidden);
    int libraryPreferred=-1;
    if(browser.grouped && keep>=0 && keep<int(show.size()) && !show[keep]) {
        for(const auto& e:all) if(e.index==keep) {
            auto it=browser.versions.find(hub::fold(e.game.title));
            if(it!=browser.versions.end()) for(int id:it->second) if(show[id]) libraryPreferred=id;
        }
    }''')
edit('static Texture* waitingFront=nullptr;', '''static Texture* resumeTex=nullptr;
static VkDescriptorSet resumeSet=VK_NULL_HANDLE;
static bool resumeDirty=false;
static Texture* waitingFront=nullptr;''')
edit('m_renderer->FreeTextureSet(waitingSet);','''m_renderer->FreeTextureSet(resumeSet);
    m_renderer->DestroyTexture(resumeTex);
    resumeTex=nullptr;resumeSet=VK_NULL_HANDLE;resumeDirty=false;
    m_renderer->FreeTextureSet(waitingSet);''')
edit('if(!waitingSet && !m_slots.empty())','''if(resumeDirty) {
        resumeDirty=false;
        m_renderer->FreeTextureSet(resumeSet);
        m_renderer->DestroyTexture(resumeTex);
        resumeTex=nullptr;resumeSet=VK_NULL_HANDLE;
        nb::Image shot;
        if(nb::preview(nbstate::previewPath(),shot,false)) {
            resumeTex=m_renderer->CreateTexture(shot.w,shot.h,VK_FORMAT_R8G8B8A8_UNORM,shot.pixels.data());
            if(resumeTex) resumeSet=m_renderer->AllocTextureSet(resumeTex,resumeTex,resumeTex);
        }
    }
    if(!waitingSet && !m_slots.empty())''')
edit('auto set=m_slots[index].set?', 'auto set=index<0?resumeSet:m_slots[index].set?')
edit('auto sprite=[&](int index,','''auto badge=[&](int id,float x,float y,float size) {
        if(m_account.account.saved) {
            auto rec=nbra::lookup(m_account.account.username,m_games[id].serial);
            if(rec.total) {
                float ty=nblib::library().grid?y-size*9.f:y-size*2.1f;
                Fonts::AddRoundedRect(ui,x-size*2.35f,ty-size,size*4.7f,size*1.55f,size*.55f,Rgba(.05f,.08f,.16f,.94f));
                m_fonts->AddText(ui,rec.percent().c_str(),x,ty,size*.88f,white,.35f,Fonts::Center);
            }
        }
        if(!nbstate::resumable(m_games[id].serial)) return;
        Fonts::AddRoundedRect(ui,x-size*3,y-size,size*6,size*1.7f,size*.65f,Rgba(.11f,.09f,.25f,.96f));
        const char* label=nbstate::saves.count(m_games[id].serial)?"Resume":"Backup";
        m_fonts->AddText(ui,label,x,y,size,white,0.35f,Fonts::Center);
    };
    if(n && nblib::library().view==nblib::ContinuePlaying && !gridui::info && !nbstate::prompt && !hub::home().open) {
        auto history=nblib::library().get(m_games[m_selected].path);
        std::string caption=history.played>0?"Last played   "+nbstate::localStamp(history.played):"Continue Playing";
        caption+="     /     "+nblib::duration(history.seconds);
        Fonts::AddRoundedRect(ui,W*.5f-650*k,1574*k,1300*k,80*k,38*k,Rgba(.08f,.07f,.17f,.95f));
        m_fonts->AddText(ui,caption.c_str(),W*.5f,1628*k,38*k,white,.3f,Fonts::Center);
    }
    if(n && !nblib::library().grid) badge(m_selected,W*.5f,1470*k,40*k);
    auto sprite=[&](int index,''')
edit('sprite(i,x,y,w,h);','sprite(i,x,y,w,h);badge(i,x+w*.5f,y+h-w*.16f,w*.125f);')
edit('else if(hub::home().open)', '''else if(nbstate::prompt) {
        if(m_games.empty()) nbstate::prompt=false;
        else if(nbstate::deleting) {
            if(in.circle && !m_prev.circle) nbstate::deleting=false;
            else if(in.cross && !m_prev.cross) {
                if(nbstate::panel==nbstate::Panel::Backup?nbstate::eraseBackup():nbstate::erasePrimary(m_games[m_selected].serial)) {
                    nbstate::prompt=false;
                    nbstate::refresh();
                    int keep=Chosen();query.clear();hits=hit=0;m_held=0;
                    ApplyHidden(keep);m_scroll=float(m_selected);m_scroll_vel=0;
                } else nbstate::deleteError=true;
            }
        }
        else if(nbstate::panel!=nbstate::Panel::Main) {
            const bool slots=nbstate::panel==nbstate::Panel::Slots;
            int delta=((in.down&&!m_prev.down)||(in.right&&!m_prev.right))-((in.up&&!m_prev.up)||(in.left&&!m_prev.left));
            if(in.circle && !m_prev.circle) {
                nbstate::panel=nbstate::Panel::Main;resumeDirty=true;
            } else if(!slots && delta) {
                nbstate::focus(delta);resumeDirty=true;
            } else if(!slots && !resumeDirty && in.r1 && !m_prev.r1) {
                nbstate::deleting=true;nbstate::deleteError=false;
            } else if(slots && delta && !nbstate::choices.empty()) {
                int count=int(nbstate::choices.size());
                nbstate::cursor=(nbstate::cursor+count+delta)%count;resumeDirty=true;
            } else if(in.cross && !m_prev.cross && !resumeDirty) {
                nbstate::manual=slots;nbstate::recovering=!slots;nbstate::prompt=false;
                hub::resume=m_games[m_selected].path;
                if(m_cfg.game_achievements.cancel) m_cfg.game_achievements.cancel();
                m_launching=true;m_launch_time=m_time;Sound(Sfx::Launch,0);
            }
        }
        else if(in.circle && !m_prev.circle) nbstate::prompt=false;
        else if(in.r1 && !m_prev.r1 && !nbstate::selected.empty()) {
            nbstate::deleting=true;nbstate::deleteError=false;
        }
        else if(in.l1 && !m_prev.l1 && !nbstate::previous.empty()) {
            nbstate::panel=nbstate::Panel::Backup;resumeDirty=true;
        }
        else if(in.triangle && !m_prev.triangle && nbstate::hasManual) {
            nbstate::panel=nbstate::Panel::Slots;nbstate::cursor=0;resumeDirty=true;
        }
        else if((in.cross && !m_prev.cross && nbstate::hasAuto) || (in.square && !m_prev.square)) {
            nbstate::manual=false;
            nbstate::prompt=false;
            hub::resume=in.square?std::string():m_games[m_selected].path;
            if(m_cfg.game_achievements.cancel) m_cfg.game_achievements.cancel();
            m_launching=true;m_launch_time=m_time;Sound(Sfx::Launch,0);
        }
        m_prev=in;
    }
    else if(hub::home().open)''')
edit('else if (BiosReady()) // vk-285-134','''else if (nbstate::inspect(picked.path,picked.serial) && BiosReady()) {
                    m_held=0;
                    if(nbstate::skip && nbstate::hasAuto && !nbstate::selected.empty()) {
                        hub::resume=picked.path;
                        if(m_cfg.game_achievements.cancel) m_cfg.game_achievements.cancel();
                        m_launching=true;m_launch_time=m_time;Sound(Sfx::Launch,0);
                    } else {nbstate::prompt=true;resumeDirty=true;}
                }
                else if (BiosReady()) // vk-285-134''')
edit('if(hub::home().open) {\n        auto& h=hub::home();\n        auto& db=nblib::library();\n        Fonts::AddRoundedRect', '''if(nbstate::prompt && n) {
        Fonts::AddRoundedRect(ui,0,0,W,H,0,Rgba(0,0,0,0.76f));
        Fonts::AddRoundedRect(ui,430*k,560*k,2980*k,1040*k,54*k,Rgba(0.065f,0.07f,0.13f));
        if(resumeSet && !resumeDirty) {
            Fonts::AddRoundedRect(ui,542*k,748*k,880*k,664*k,10*k,accent);
            sprite(-1,550*k,756*k,864*k,648*k);
        }
        else sprite(m_selected,729*k,720*k,506*k,720*k);
        auto center=[&](float y,float px,const std::string& value,uint32_t color){
            m_fonts->AddText(ui,Fit(*m_fonts,value,px*k,1750*k).c_str(),2390*k,y*k,px*k,color,0.4f,Fonts::Center);
        };
        center(705,46,m_games[m_selected].title,accent);
        auto action=[&](float x,float y,const char* button,const std::string& label) {
            m_fonts->AddText(ui,button,x*k,y*k,52*k,accent);
            m_fonts->AddText(ui,label.c_str(),(x+86)*k,y*k,40*k,white);
        };
        if(nbstate::panel==nbstate::Panel::Slots && !nbstate::choices.empty()) {
            int at=nbstate::cursor,count=int(nbstate::choices.size());
            center(815,53,"Manual saves     "+std::to_string(at+1)+" / "+std::to_string(count),white);
            int first=std::clamp(at-2,0,std::max(0,count-5));
            for(int i=first;i<std::min(count,first+5);++i) {
                const auto& choice=nbstate::choices[i];
                float y=938+(i-first)*94;
                if(i==at) Fonts::AddRoundedRect(ui,1640*k,(y-58)*k,1500*k,82*k,20*k,accent);
                center(y,40,"Slot "+std::to_string(choice.number)+"       "+choice.date,i==at?Rgba(.05f,.05f,.1f):white);
            }
            action(1610,1480,icon::DpadUpDown,"Select");
            action(2160,1480,icon::Cross,"Load");
            action(2690,1480,icon::Circle,"Back");
        } else if(nbstate::panel==nbstate::Panel::Backup && !nbstate::deleting) {
            center(870,56,"Backup   "+std::to_string(nbstate::position+1)+" / "+std::to_string(nbstate::history.size()),white);
            center(944,35,"Left / Right   Browse       R1   Delete backup",dim);
            center(1030,44,nbstate::previousStamp,accent);
            center(1180,38,resumeSet && !resumeDirty?"Load this backup?":"No screenshot available",dim);
            action(1750,1410,icon::Cross,"Load backup");
            action(2540,1410,icon::Circle,"Back");
        } else if(nbstate::deleting) {
            const bool backup=nbstate::panel==nbstate::Panel::Backup;
            const auto& target=backup?nbstate::previous:nbstate::selected;
            center(875,62,backup?"Delete this backup?":"Delete this automatic save?",white);
            center(1000,38,target.substr(target.find_last_of('/')+1),accent);
            center(1110,40,backup?nbstate::previousStamp:nbstate::stamp,white);
            center(1230,38,nbstate::deleteError?"Could not delete save":"Other saves will be kept",dim);
            action(1780,1400,icon::Cross,"Delete save");
            action(2480,1400,icon::Circle,"Cancel");
        } else {
            center(830,64,"Resume your game?",white);
            center(930,39,nbstate::hasAuto?nbstate::stamp:"No automatic save",accent);
            if(nbstate::hasAuto) action(1650,1060,icon::Cross,"Resume");
            if(nbstate::hasManual) action(2360,1060,icon::Triangle,"Manual saves");
            action(1650,1180,icon::Square,"Start fresh");
            action(2360,1180,icon::Circle,"Cancel");
            Fonts::AddRoundedRect(ui,1640*k,1250*k,1500*k,3*k,1*k,dim);
            if(!nbstate::previous.empty()) center(1360,39,"L1    Backups     "+nbstate::previousStamp,white);
            if(!nbstate::selected.empty()) center(1480,38,"R1    Delete automatic save",dim);
        }
    }
    if(hub::home().open) {
        auto& h=hub::home();
        auto& db=nblib::library();
        Fonts::AddRoundedRect''')
Path("/tmp/home_filter.inc").write_text(s[s.index("int App::PositionOf("):s.index("void App::Sound(")])
assert s.count("bridge::matches(m_games[i],query)")==2
s=s.replace("bridge::matches(m_games[i],query)","hub::home().search(m_games[i],query)")
edit('line(590,36,"GAME INFORMATION",accent);','''line(590,36,"GAME INFORMATION",accent);
        std::string sessions=stat.launches?std::to_string(stat.launches)+" launches    Avg "+nblib::duration(stat.tracked/stat.launches):"No tracked sessions";
        m_fonts->AddText(ui,Fit(*m_fonts,sessions,34*k,730*k).c_str(),1142*k,1660*k,34*k,dim,.3f,Fonts::Center);''')
edit('std::string info=stat.order?"Played "', 'std::string info=db.view==nblib::Recent && stat.played>0?"Last played "+nbstate::localStamp(stat.played):stat.order?"Played "')
edit('if (on_password && !m_account.password.empty())','''if(field) hint("#R1",nullptr,"Built-in keyboard");
            if (on_password && !m_account.password.empty())''')
edit('else if (pressed(in.cross, m_prev.cross) && m_account.Accept', '''else if (pressed(in.r1,m_prev.r1) && !m_account.editing && !m_account.account.busy &&
             !m_account.SignedIn() && m_account.row != Panel::RowSignIn)
        m_account.StartKeyboard();
    else if (pressed(in.cross, m_prev.cross) && m_account.Accept''')
app.write_text(s)
boot=fe.parent/"coreorbis/main-boot.cpp"
s='#include "../frontend/nb_state.h"\n#include "../frontend/hub.h"\n'+boot.read_text()
edit('EmuFolders::Savestates = OrbisDir("savestates");','''EmuFolders::Savestates = OrbisDir("savestates");
  nbstate::directory=EmuFolders::Savestates;''')
edit('nblib::session().start(s_game_path);','''nbstate::launched=s_game_path;
  if(!hub::resume.empty() && hub::resume==s_game_path) {
    hub::resume.clear();
    nbstate::gate.armed=true;
    nbstate::tracing=true;
    nbstate::trace("Test 40: queued",true);

  }
  nblib::session().start(s_game_path);''')
edit('snprintf(msg, sizeof(msg), fe::Tr(fe::Str::NotifyNowPlaying), title.c_str(), how);\n    sys_notify(msg);', 'snprintf(msg, sizeof(msg), fe::Tr(fe::Str::NotifyNowPlaying), title.c_str(), how); printf("%s\\n",msg);')
boot.write_text(s)
