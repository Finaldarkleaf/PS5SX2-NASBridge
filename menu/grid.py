# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
fe=Path("upstream/ps5/frontend")
(fe/"grid.h").write_bytes(Path("menu/grid.h").read_bytes())
def edit(old,new):
    global s
    assert s.count(old)==1, old
    s=s.replace(old,new)
p=fe/"fe_app.h"
s=p.read_text()
edit('bool l2 = false, r2 = false;', 'bool layout=false,sizekey=false,details=false;\n\tbool l2 = false, r2 = false;')
p.write_text(s)
p=fe/"fe_ps5.cpp"
s=p.read_text()
edit('in.l2 = (pd.buttons', '''in.layout=(pd.buttons & 0x00100000u)!=0;
            in.sizekey=(pd.buttons & 2u)!=0;
            in.details=(pd.buttons & 4u)!=0;
            in.l2 = (pd.buttons''')
edit('cc.download_usb_only = true;', 'cc.download_usb_only = false;')
p.write_text(s)
p=fe/"fe_covers.cpp"
s=p.read_text()
edit('if (m_offline || m_stop)', '''if (g.serial.empty() || g.serial.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.")!=std::string::npos)
        return false;
    if (m_offline || m_stop)''')
p.write_text(s)
p=fe/"fe_app.cpp"
s='#include "grid.h"\n'+p.read_text()
edit('else if (entry!=Entry::None)', '''else if(gridui::info) {
        if(in.circle || (in.details && !m_prev.details) || m_games.empty()) gridui::info=false;
        else if(in.sizekey && !m_prev.sizekey) {
            auto& prefs=nblib::library();
            prefs.grid=!prefs.grid;
            gridui::info=false;
            m_scroll=float(m_selected);m_scroll_vel=0;m_held=0;
            if(!prefs.save()) {m_note_text="Layout could not be saved";m_note_time=m_time;}
        }
        else if(in.cross && !m_prev.cross) shelfcache::queue(Chosen());
        m_prev=in;
    }
    else if (entry!=Entry::None)''')
edit('!any && !in.l2 && !in.r2;', '!any && !in.l2 && !in.r2 && !in.details && !in.layout && !in.sizekey;')
edit('else if(m_sheet_anim<0.05f && ((in.l2', '''else if(m_sheet_anim<0.05f && !m_games.empty() &&
            ((in.layout && !m_prev.layout) || (in.sizekey && !m_prev.sizekey && nblib::library().grid) ||
             (in.details && !m_prev.details))) {
            auto& prefs=nblib::library();
            m_held=0;m_scroll=float(m_selected);m_scroll_vel=0;
            if(in.details) gridui::info=true;
            else {
                if(in.layout) prefs.grid=!prefs.grid;
                else prefs.density=(prefs.density+1)%3;
                if(!prefs.save()) {m_note_text="Layout could not be saved";m_note_time=m_time;}
            }
            Sound(Sfx::Move,0);
        }
        else if(m_sheet_anim<0.05f && ((in.l2''')
edit('int target=nblib::jump(','''auto& prefs=nblib::library();
            int target=prefs.grid?gridui::Page(prefs.density,m_selected).move(m_selected,in.down?1:-1,int(m_games.size())):nblib::jump(''')
for sign in ['-','']:
    edit('Step('+sign+'5)', 'Step('+sign+'(nblib::library().grid?gridui::Page(nblib::library().density,m_selected).count:5))')
a=s.index('const int initial=nblib::letter')
b=s.index('m_fonts->AddText(ui,nav',a)
s=s[:a]+'''std::string nav=db.grid?"Touchpad  Carousel      L3  Size      R3  Info":"Touchpad  Grid      Up / Down  A-Z      R3  Info";
            '''+s[b:]
edit('f.ui_images = m_achievement_images;', 'f.ui_images.insert(f.ui_images.end(),m_achievement_images.begin(),m_achievement_images.end());')
edit('const size_t title_begin = ui.size();','''const size_t title_begin = ui.size();
    auto sprite=[&](int index,float x,float y,float w,float h) {
        auto set=m_slots[index].set?m_slots[index].set:waitingSet;
        if(!set) return;
        const uint32_t first_vertex=uint32_t(ui.size());
        const UiVertex a{x,y,0,0,white,0,0,0,2}, b{x+w,y,1,0,white,0,0,0,2};
        const UiVertex c{x+w,y+h,1,1,white,0,0,0,2}, d{x,y+h,0,1,white,0,0,0,2};
        ui.insert(ui.end(),{a,b,c,a,c,d});
        f.ui_images.push_back({first_vertex,6,set});
    };
    if(n && nblib::library().grid) {
        f.boxes.clear();f.reflections.clear();f.halo.enabled=false;
        gridui::Page page(nblib::library().density,m_selected);
        const float dx=3480*k/page.cols,dy=1300*k/page.rows;
        const float h=dy-44*k,w=h*0.704f;
        for(int i=page.first;i<std::min(int(n),page.first+page.count);++i) {
            int j=i-page.first;
            float x=(W-3480*k)*0.5f+(j%page.cols+0.5f)*dx-w*0.5f;
            float y=332*k+(j/page.cols)*dy;
            bool focus=i==m_selected;
            float pad=(focus?12:4)*k;
            Fonts::AddRoundedRect(ui,x-pad,y-pad,w+2*pad,h+2*pad,pad,focus?white:Rgba(0.13f,0.14f,0.22f));
            sprite(i,x,y,w,h);
            if(!focus) Fonts::AddRoundedRect(ui,x,y,w,h,0,Rgba(0,0,0,0.24f));
        }
    }''')
edit('BuildAccount(ui, W, H, k, accent);','''BuildAccount(ui, W, H, k, accent);
    if(gridui::info && n) {
        const auto& item=m_games[m_selected];
        const auto stat=nblib::library().get(item.path);
        Fonts::AddRoundedRect(ui,0,0,W,H,0,Rgba(0,0,0,0.80f));
        Fonts::AddRoundedRect(ui,670*k,420*k,2500*k,1320*k,58*k,Rgba(0.065f,0.07f,0.13f));
        sprite(m_selected,790*k,580*k,704*k,1000*k);
        auto line=[&](float y,float px,const std::string& value,uint32_t color){
            m_fonts->AddText(ui,Fit(*m_fonts,value,px*k,1440*k).c_str(),1610*k,y*k,px*k,color,0.3f);
        };
        line(590,36,"GAME INFORMATION",accent);
        line(715,64,item.title,white);
        line(840,42,item.serial+"    "+Region(item.region),dim);
        auto dot=item.path.find_last_of('.');
        std::string kind=dot==std::string::npos?"":item.path.substr(dot+1);
        for(char& c:kind) if(c>='a' && c<='z') c-='a'-'A';
        line(935,42,kind+"    "+SizeText(item.bytes),white);
        line(1030,42,stat.order?"Playtime    "+nblib::duration(stat.seconds):"Unplayed",white);
        line(1180,34,"CUSTOM ARTWORK",accent);
        auto name=item.serial.empty()?item.path.substr(item.path.find_last_of('/')+1):item.serial;
        if(item.serial.empty()) name=name.substr(0,name.find_last_of('.'));
        line(1260,36,"/data/PCSX2/covers/"+name+".jpg",dim);
        line(1390,38,shelfcache::message(Chosen()),accent);
        line(1550,38,"Cross   Refresh cover        Circle   Close",white);
    }''')
p.write_text(s)
