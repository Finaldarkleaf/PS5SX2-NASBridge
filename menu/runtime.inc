// SPDX-License-Identifier: GPL-3.0-or-later
#include "../frontend/fe_options.h"
#include "MTGS.h"
#include "SPU2/spu2.h"
#include <ctime>

extern "C" unsigned nb_smb_counter(int);
extern "C" uint64_t nb_smb_data_count(int);
static bool nb_paused;
void NbPauseCpu()
{
    if(nb::active && VMManager::GetState()==VMState::Running) {
        nb_paused=true;
        VMManager::SetPaused(true);
    } else nb::active=false;
}

static void NbLoop()
{
    using Sheet=fe::OptionsSheet;
    using Kind=Sheet::Kind;
    struct Page { std::string name; std::vector<Sheet::Row> rows; int tab=0; };
    fe::OptionsPaths paths;
    paths.gs_ini="/data/PCSX2/gs.ini";
    paths.settings_dir="/data/PCSX2/settings";
    paths.patches_dir=OrbisDir("patches");
    paths.cheats_dir=OrbisDir("cheats");
    fe::GameInfo game;
    game.file=VMManager::GetDiscPath();
    game.file.erase(0,game.file.rfind('/')+1);
    game.serial=VMManager::GetDiscSerial();
    game.stem=s_game_ini_path.substr(s_game_ini_path.rfind('/')+1);
    if(game.stem.size()>4) game.stem.resize(game.stem.size()-4);
    game.title=game.stem;
    Sheet sheet;
    bool global=game.stem.empty(), dirty=false;
    std::vector<Page> pages;
    auto build=[&]{
        sheet.Open(paths,global?nullptr:&game);
        pages={{"Game",{}},{"State slots UTC",{}},{"Audio",{}},{"NASBridge",{}}};
        for(int tab:{fe::kTabSettings,fe::kTabControls}) {
            sheet.SetTab(tab);
            std::string group;
            for(auto r:sheet.rows()) {
                if(r.kind==Kind::Header) {group=r.label;continue;}
                if(r.kind!=Kind::Option && r.kind!=Kind::Patch && r.kind!=Kind::Cheat) continue;
                if(pages.size()==4 || pages.back().name!=group || pages.back().tab!=tab)
                    pages.push_back({group,{},tab});
                pages.back().rows.push_back(r);
            }
        }
    };
    build();
    auto stamp=[&](int slot)->std::string {
        auto path=VMManager::GetSaveStateFileName(game.serial.c_str(),VMManager::GetDiscCRC(),slot);
        struct stat st{};
        if(stat(path.c_str(),&st)) return "Empty";
        char out[24]={};
        struct tm tm{};
        if(!gmtime_r(&st.st_mtime,&tm)) return "Used";
        strftime(out,sizeof(out),"%Y-%m-%d %H:%M",&tm);
        return out;
    };
    int page=0,row=0,confirm=0,request=0;
    std::string msg;
    nb::painted=false;
    nb::key=0;
    auto draw=[&]{
        nb::Frame f;
        auto& p=pages[page];
        f.title=p.name;
        f.scope=std::to_string(page+1)+"/"+std::to_string(pages.size())+"   PAUSED   ";
        f.scope+=global?"ALL GAMES":"THIS GAME";
        f.status=msg;
        int base=row/9*9;
        f.selected=row-base;
        auto add=[&](int i,std::string label,std::string value=""){
            if(i>=base && i<base+9) {
                f.label[i-base]=label;
                f.value[i-base]=value;
            }
        };
        if(page==0) {
            add(0,"Resume");add(1,"Fast forward","Toggle");
            add(2,"Next disc");add(3,"Next screen filter");
            add(4,"Restart game");add(5,"Back to shelf");
            if(!game.stem.empty()) add(6,"Edit settings for",global?"All games":"This game");
            f.hint="Cross  select     R1  state slots";
        } else if(page==1) {
            for(int i=0;i<10;i++) if(i>=base && i<base+9)
                add(i,"Slot "+std::to_string(i+1),stamp(i+1));
            f.hint="Square  save     Cross  load";
        } else if(page==2) {
            add(0,"Output volume",std::to_string(SPU2::GetOutputVolume())+"%");
            f.hint="Left / right  adjust     Triangle  100%";
            f.status="Session volume";
        } else if(page==3) {
            auto s=OrbisNfs::GetStats();
            add(0,"MiB read",std::to_string(s.bytes>>20));
            add(1,"Reads",std::to_string(s.reads));
            add(2,"Directory cache hits",std::to_string(s.cache_hits));
            add(3,"Opens",std::to_string(s.opens));
            add(4,"SMB reconnect tries",std::to_string(nb_smb_counter(0)));
            add(5,"SMB reads resumed",std::to_string(nb_smb_counter(1)));
            add(6,"SMB failures",std::to_string(nb_smb_counter(2)));
            for(const auto& share:OrbisNfs::Shares()) if(share.url=="smb://nas") {
                add(7,"SMB session",share.mounted?"Mounted":"Unavailable");
                f.status=share.state;
            }
            const auto hits=nb_smb_data_count(1),reads=nb_smb_data_count(0);
            add(8,"SMB reads from cache",reads?std::to_string(hits*100/reads)+"%":"No reads");
            f.hint="SMB and NFS totals     Cross  refresh";
        } else {
            sheet.SetTab(p.tab);
            for(int i=base;i<int(p.rows.size()) && i<base+9;i++)
                add(i,p.rows[i].label,sheet.Value(p.rows[i]));
            auto& r=p.rows[row];
            f.scope+="    "+std::to_string(row+1)+"/"+std::to_string(p.rows.size());
            if(msg.empty()) f.status=(r.def && !r.def->restart)?"Auto save / apply on resume":"Auto save / relaunch game";
            f.hint="Left / right  change    Triangle  reset";
        }
        std::lock_guard guard(nb::lock);
        nb::frame=std::move(f);
        ++nb::revision;
    };
    draw();
    MTGS::RunOnGSThread([]{ MTGS::SetRunIdle(true); });
    int ticks=0;
    while(VMManager::GetState()==VMState::Paused) {
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
        unsigned k=nb::key.exchange(0);
        if(k==0x2000) break;
        if(!nb::painted) {if(++ticks>180) break; continue;}
        if(!k) continue;
        int armed=confirm;
        confirm=0;msg.clear();
        int count=page==0?(game.stem.empty()?6:7):page==1?10:page<4?1:int(pages[page].rows.size());
        if(k==1024 || k==2048) {
            page=nb::wrap(page+(k==1024?-1:1),int(pages.size()));row=0;
        } else if(k==16 || k==64) row=nb::wrap(row+(k==16?-1:1),count);
        else if(page==0 && k==0x4000) {
            if(row==0) break;
            if(row==1 || row==2) { request=row==1?4:6;break; }
            if(row==3) { ++g_orbis_filter_cycle;break; }
            if(row==6) { global=!global;build(); }
            else if(!armed) {
                confirm=1;msg=row==4?"Cross again to restart":"Cross again to leave game";
            } else if(row==5) {request=3;break;}
            else if(VMManager::RequestReset()) break;
            else msg="Reset cancelled";
        } else if(page==1 && (k==0x4000 || k==0x8000)) {
            bool save=k==0x8000;
            bool empty=stamp(row+1)=="Empty";
            if(!save && empty) msg="Slot empty";
            else if(!empty && armed!=int(k)) {
                confirm=k;msg=save?"Square again to overwrite":"Cross again to load";
            } else if(save) {
                bool failed=false;
                VMManager::SaveStateToSlot(row+1,false,[&](const std::string&){failed=true;});
                msg=failed?"Save failed":"Saved";
            } else if(VMManager::LoadStateFromSlot(row+1,false,nullptr)) break;
            else msg="Load failed";
        } else if(page==2 && (k==32 || k==128 || k==4096)) {
            SPU2::SetOutputVolume(k==4096?100:std::clamp(int(SPU2::GetOutputVolume())+(k==32?5:-5),0,100));
        } else if(page>=4 && (k==32 || k==128 || k==4096 || k==0x4000)) {
            auto r=pages[page].rows[row];
            bool ok=k==4096?sheet.Reset(r):sheet.Step(r,k==128?-1:1);
            dirty|=ok;
            if(!ok) msg="No change / check settings file";
        }
        draw();
    }
    nb::active=false;
    nb_paused=false;
    MTGS::RunOnGSThread([]{ MTGS::SetRunIdle(false); });
    if(request==3) {OrbisBackToMenuCpu();return;}
    if(dirty) orbis_reload_gs_ini_cpu();
    if(request) g_orbis_state_request.store(request);
    if(VMManager::GetState()==VMState::Paused) VMManager::SetPaused(false);
}
