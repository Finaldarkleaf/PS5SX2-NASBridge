else if(hub::home().open) {
        auto& h=hub::home();
        auto& db=nblib::library();
        int keep=m_games.empty()?-1:Chosen();
        auto id=keep<0?std::string():db.id(m_games[m_selected].path);
        auto rebuild=[&](int target) {
            query.clear();hits=hit=0;m_held=0;
            ApplyHidden(target);
            m_scroll=float(m_selected);m_scroll_vel=0;
        };
        int dir=(in.right&&!m_prev.right)-(in.left&&!m_prev.left);
        bool select=in.cross&&!m_prev.cross;
        if(in.circle || (in.details&&!m_prev.details)) h.open=false;
        else if((in.r1&&!m_prev.r1)||(in.l1&&!m_prev.l1)) {
            h.page=(h.page+(in.r1?1:2))%3;h.row=0;h.note.clear();
            if(h.page==2) rebuild(keep);
        } else if(h.page==2) {
            if(select) {db.view=nblib::Most;h.clear();h.active.clear();rebuild(-1);h.open=false;
                if(!db.save()){m_note_text="Could not save view";m_note_time=m_time;}}
        } else if((in.up&&!m_prev.up)||(in.down&&!m_prev.down)) {
            int rows=h.page?7:9;
            h.row=(h.row+(in.down?1:rows-1))%rows;h.note.clear();
        } else if(select || dir) {
            h.note.clear();
            int step=dir<0?-1:1;
            if(h.page) {
                if(h.row<2) {
                    if(h.row==0) hub::cycle(h.region,h.regions,step);
                    else hub::cycle(h.language,h.langs,step);
                    rebuild(-1);
                } else if(h.row==2) {
                    auto pref=h.preferred;
                    hub::cycle(pref,h.regions,step);
                    auto next=h.data;
                    if(pref.empty()) next.erase("preferred");
                    else {next["preferred"]=pref;next["group"]="1";}
                    if(h.commit(std::move(next))) {
                        h.preferred=pref;
                        if(!pref.empty()) h.grouped=true;
                        rebuild(keep);
                    }
                } else if(h.row==3 && select) {
                    h.added=!h.added;
                    db.view=nblib::All;h.active.clear();rebuild(-1);
                    if(m_games.empty()) h.note="No new matches since the first scan";
                    else h.open=false;
                } else if(h.row==4 && select) {
                    int n=int(m_games.size());
                    if(!n) h.note="No matching games";
                    else {
                        query.clear();hits=hit=0;m_held=0;
                        auto seed=uint64_t(std::chrono::steady_clock::now().time_since_epoch().count());
                        seed^=seed>>12;seed^=seed<<25;seed^=seed>>27;
                        int delta=n>1?1+int((seed*2685821657736338717ULL)%(n-1)):0;
                        Step((m_selected+delta)%n-m_selected);
                        m_scroll=float(m_selected);m_scroll_vel=0;h.open=false;
                    }
                } else if(h.row==6 && keep>=0) {
                    auto title=m_games[m_selected].title;
                    auto value=h.overrideFor(title);
                    std::vector<std::string> available;
                    for(int index:h.versions[hub::fold(title)]) for(auto& r:h.areas[index])
                        if(std::find(available.begin(),available.end(),r)==available.end()) available.push_back(r);
                    std::sort(available.begin(),available.end());
                    hub::cycle(value,available,step);
                    if(h.setRegion(title,value)) rebuild(keep);
                } else if(h.row==5 && select) {
                    h.clear();h.active.clear();db.view=nblib::All;rebuild(-1);
                }
            } else if(h.row==0 && select && keep>=0) {
                auto& game=m_games[m_selected];
                if(!game.damaged.empty() || game.serial.empty()) h.note="Readable disc with serial required";
                else if(BiosReady()) {
                    if(m_cfg.game_achievements.cancel) m_cfg.game_achievements.cancel();
                    hub::resume=game.path;
                    m_launching=true;m_launch_time=m_time;Sound(Sfx::Launch,0);
                    h.open=false;
                } else h.open=false;
            } else if((h.row==1 || h.row==8) && select) {
                db.view=h.row==1?nblib::Recent:nblib::All;
                h.clear();h.active.clear();rebuild(-1);h.open=false;
                if(!db.save()){m_note_text="Could not save view";m_note_time=m_time;}
            } else if(h.row==2) {
                if(h.preference(h.grouped,(h.sort+4+step)%4)) rebuild(keep);
            } else if(h.row==3) {
                if(h.preference(!h.grouped,h.sort)) rebuild(keep);
            } else if(h.row==4 && keep>=0) {
                auto& v=h.versions[hub::fold(m_games[m_selected].title)];
                if(v.size()>1) {
                    int pos=int(std::find(v.begin(),v.end(),keep)-v.begin());
                    h.manual=true;rebuild(v[(pos+step+int(v.size()))%int(v.size())]);
                }
            } else if(h.row==5 && select) {
                h.open=false;
                entry=Entry::Collection;
                m_picker=FolderPicker();
                m_picker.typing=m_cfg.text_entry.open && m_cfg.text_entry.open("Collection name","",false,30);
                m_picker.osk=!m_picker.typing;
            } else if(h.row==6 || h.row==7) {
                if(h.names.empty()) h.note="Create a collection first";
                else if(dir) h.pick=(h.pick+step+int(h.names.size()))%int(h.names.size());
                else if(h.row==6 && keep>=0) {
                    if(h.toggle(id)) {rebuild(keep);h.note="Membership updated";}
                } else if(h.row==7) {
                    h.added=false;db.view=nblib::All;h.active=h.current();rebuild(-1);h.open=false;
                }
            }
        }
        m_prev=in;
    }
    else if(gridui::info)