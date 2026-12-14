// SPDX-License-Identifier: GPL-3.0-or-later
#include "../frontend/fe_options.h"
#include "../frontend/NBProtect.h"
#include "Achievements.h"
#include "NBRecord.h"
#include "MTGS.h"
#include "SPU2/spu2.h"
#include <ctime>
#include "../frontend/fe_covers.h"
#include "NBPaint.h"
#include "NBPreview.h"
extern "C" const uint8_t fe_font_text[],fe_font_text_end[],fe_font_icons[],fe_font_icons_end[];
extern "C" void nb_selected_title(const char* title) {nb::gameTitle=title;}

static nb::Image NbCover(const fe::GameInfo& game,fe::Fonts& font) {
    fe::CoverFinder finder(OrbisDir("covers"),OrbisDir("cache")+"/covers");
    fe::CoverImage art;
    for(const auto& item:finder.Find(game)) {
        FILE* fp=std::fopen(item.path.c_str(),"rb");
        if(!fp) continue;
        std::fseek(fp,0,SEEK_END);
        long size=std::ftell(fp);
        std::rewind(fp);
        std::vector<uint8_t> data;
        if(size>0 && size<=12*1024*1024) data.resize(size);
        bool ok=!data.empty() && std::fread(data.data(),1,data.size(),fp)==data.size();
        std::fclose(fp);
        if(ok && fe::CoverService::Decode(data,384,art,768)) break;
        art=fe::CoverImage{};
    }
    if(art.rgba.empty()) fe::CoverService::PaintPlaceholder(font,game,art);
    nb::Image out;
    out.w=art.width;out.h=art.height;
    out.pixels.resize(art.rgba.size()/4);
    if(!out.pixels.empty()) std::memcpy(out.pixels.data(),art.rgba.data(),out.pixels.size()*4);
    return out;
}

extern "C" unsigned nb_smb_counter(int);
extern "C" uint64_t nb_smb_data_count(int);
extern "C" void NbStateStep(const char* step) {nbstate::trace(step);}
static bool NbWriteAuto(const std::string& autoPath,std::string& msg) {
        if(autoPath.empty()) {msg="No automatic save path";return false;}
        nbstate::report("Checking current save and preview");
        std::string rotated;
        nb::Image oldPic;
        bool rotate=nbstate::verify(autoPath);
        bool oldPreview=rotate && nb::preview(autoPath,oldPic,false);
        bool ok=nbstate::replace(autoPath,[](const std::string& tmp) {
            bool failed=false;
            nbstate::report("Writing pending state");
            VMManager::SaveState(tmp.c_str(),false,false,[&](const std::string& err){
                failed=true;nbstate::report("Save failed: "+err);
            });
            nbstate::report(failed?"State writer failed":"State writer returned");
            return !failed;
        },&rotated);
        if(!ok || !nbstate::verify(autoPath)) {
            msg="Save failed. Check free space and nasbridge-autosave.log";
            nbstate::report(msg);return false;
        }
        nbstate::report("Updating backup preview");
        if(!rotated.empty() && (!oldPreview || !nb::preview(rotated,oldPic,true)))
            std::remove((rotated+".nbpreview").c_str());
        oldPic={};
        nbstate::report("Capturing primary preview");
        nb::Image pic;
        if(!MTGS::SaveMemorySnapshot(360,270,true,true,&pic.w,&pic.h,&pic.pixels)
           || !nb::preview(autoPath,pic,true)) {
            std::remove((autoPath+".nbpreview").c_str());
            nbstate::report("Saved without preview");
        }
        nbstate::report("Updating shelf record");
        nbstate::remember(nbstate::launched,autoPath);
        struct stat st{};
        nbstate::valid(autoPath,st);
        return true;
}
// The CPU thread owns pins and font. The render thread sees immutable pixel buffers.
static fe::Fonts& NbFont() { static fe::Fonts font;return font; }
#include <cstdlib>
static bool NbFontReady() {
    auto& font=NbFont();
    static const bool ready=font.Init(fe_font_text,fe_font_text_end-fe_font_text,fe_font_icons,fe_font_icons_end-fe_font_icons);
    return ready;
}
static nb::Pins nbPins;
static unsigned nbPinGame=0,nbGeneration=0;
static int nbOpacity=2,nbBars=1;
static int nbHide=0;
static bool nbShow=true,nbCompact=false,nbFade=false,nbFlash=false;
static std::chrono::steady_clock::time_point nbWake;
static std::string nbLastLine,nbGoalKey;
struct NbBadge {unsigned id=0,tries=0; nb::Image img;};
static NbBadge nbBadges[3];
static std::string NbPinFile(unsigned game) {
    return "/data/PCSX2/nb-tracker-"+std::to_string(game)+".txt";
}
static bool NbWritePins(unsigned game) {
    auto name=NbPinFile(game),tmp=name+".tmp";
    if(!game && !nbprotect::protect(name,true)) return false;
    FILE* f=std::fopen(tmp.c_str(),"wb");
    if(!f) return false;
    bool ok=true;
    if(!game) ok=std::fprintf(f,"%d %d %d %d %d %d %d %d %d\n",nb::pinCorner.load(),nb::pinScale.load(),nbOpacity,nbBars,nbShow,nbCompact,nbFade,nbHide,nbra::toast.load())>0;
    else for(auto id:nbPins.ids) ok&=std::fprintf(f,"%u\n",id)>0;
    if(std::fclose(f)!=0 || !ok) return false;
    if(std::rename(tmp.c_str(),name.c_str())==0) {if(!game) nbprotect::protect(name,true);return true;}
    // Some filesystems refuse to rename over an existing destination.
    auto backup=name+".bak";
    if(std::rename(name.c_str(),backup.c_str())!=0) return false;
    if(std::rename(tmp.c_str(),name.c_str())!=0) {
        std::rename(backup.c_str(),name.c_str());return false;
    }
    std::remove(backup.c_str());if(!game) nbprotect::protect(name,true);return true;
}
static FILE* NbReadPins(unsigned game) {
    auto name=NbPinFile(game),backup=name+".bak";
    if(auto* f=std::fopen(name.c_str(),"rb")) return f;
    if(std::rename(backup.c_str(),name.c_str())==0) return std::fopen(name.c_str(),"rb");
    return nullptr;
}
static void NbPrefs() {
    static bool done=false;
    if(done) return;
    done=true;
    nbprotect::protect(NbPinFile(0),true);
    if(FILE* f=NbReadPins(0)) {
        char buf[32]={};
        if(std::fgets(buf,sizeof(buf),f) && std::strlen(buf)>=7 &&
           buf[0]>='0' && buf[0]<='3' && buf[2]>='0' && buf[2]<='2' &&
           buf[4]>='0' && buf[4]<='3' && buf[6]>='0' && buf[6]<='1') {
            nb::pinCorner=buf[0]-'0';nb::pinScale=buf[2]-'0';nbOpacity=buf[4]-'0';nbBars=buf[6]-'0';
            if(std::strlen(buf)>=13 && buf[8]>='0' && buf[8]<='1' &&
               buf[10]>='0' && buf[10]<='1' && buf[12]>='0' && buf[12]<='1') {
                nbShow=buf[8]=='1';nbCompact=buf[10]=='1';nbFade=buf[12]=='1';
                if(std::strlen(buf)>=17 && buf[14]>='0' && buf[14]<='3' && buf[16]>='0' && buf[16]<='2') {
                    nbHide=buf[14]-'0';nbra::toast=buf[16]-'0';
                }
            }
        }
        std::fclose(f);
    }
}
static void NbPinSession(unsigned game) {
    NbPrefs();
    if(nbPinGame==game) return;
    nbFlash=false;nbGoalKey.clear();nbPinGame=game;nbPins.ids.clear();nbLastLine.clear();nb::trackRevision=0;
    for(auto& badge:nbBadges) badge={};
    if(!game) return;
    if(FILE* f=NbReadPins(game)) {
        char buf[32];
        for(int i=0;i<3 && std::fgets(buf,sizeof(buf),f);++i) nbPins.add(unsigned(std::strtoul(buf,nullptr,10)));
        std::fclose(f);
    }
}
static void NbRenderPins(const fe::GameAchievementsState& snapshot) {
    if(!nbPinGame || snapshot.game_id!=nbPinGame || !NbFontReady()) return;
    std::vector<const fe::GameAchievement*> entries;
    auto previous=nbPins.ids;
    for(auto id:previous) for(const auto& a:snapshot.entries) if(a.id==id) {
        if(a.unlocked) nbPins.drop(id);
        entries.push_back(&a);
        break;
    }
    nbFlash=previous!=nbPins.ids;
    if(nbFlash) NbWritePins(nbPinGame);
    if(!nbShow || entries.empty()) {nb::trackRevision=0;nbLastLine.clear();return;}
    std::string key;
    for(size_t i=0;i<entries.size();++i) {
        const auto& a=*entries[i];
        auto& b=nbBadges[i];
        if(b.id!=a.id) {b={};b.id=a.id;}
        if(b.img.pixels.empty() && b.tries<6) {
            ++b.tries;
            auto bytes=Achievements::GetPS5AchievementBadge(a.id);
            fe::CoverImage art;
            if(!bytes.empty() && fe::CoverService::Decode(bytes,96,art,512) && art.width>0 && art.height>0 &&
                art.rgba.size()==size_t(art.width)*art.height*4) {
                b.img.w=art.width;b.img.h=art.height;b.img.pixels.resize(art.rgba.size()/4);
                std::memcpy(b.img.pixels.data(),art.rgba.data(),art.rgba.size());
                for(auto& px:b.img.pixels) px=nb::grayscale(px);
            }
        }
        key+=std::to_string(a.id)+":"+a.measured+(b.img.pixels.empty()?"-":"+")+";";
    }
    auto now=std::chrono::steady_clock::now();
    if(key!=nbGoalKey || nbFlash) {nbGoalKey=key;nbWake=now;}
    int age=int(std::chrono::duration_cast<std::chrono::seconds>(now-nbWake).count());
    constexpr int timeout[]={0,30,60,120};
    if(nbHide && age>=timeout[nbHide]) {
        nb::trackRevision=0;nbLastLine.clear();return;
    }
    int dim=nbFade?std::clamp(age-59,0,5):0;
    key+=std::to_string(dim)+(nbFlash?"!":"");
    if(key==nbLastLine) return;
    constexpr int W=nb::trackW,H=nb::trackH;
    auto out=std::make_shared<nb::Pixels>(W*H,0);
    const int stride=nbCompact?68:104, height=stride-8, side=nbCompact?44:64;
    int top=nb::pinCorner.load()>=2?H-stride*int(entries.size()):0;
    for(size_t index=0;index<entries.size();++index,top+=stride) {
    const auto& a=*entries[index];
    const auto& icon=nbBadges[index].img;
    int left=icon.pixels.empty()?20:(nbCompact?68:90);
    unsigned opacity[]={128,178,224,255};
    for(int y=0;y<height;++y) {
        int inset=0,dy=std::max(0,15-std::min(y,height-1-y));
        while((15-inset)*(15-inset)+dy*dy>225) ++inset;
        std::fill_n(out->data()+(top+y)*W+inset,W-2*inset,(opacity[nbOpacity]<<24)|0x201712u);
    }
    if(!icon.pixels.empty()) for(int y=0;y<side;++y) for(int x=0;x<side;++x)
        (*out)[(top+(nbCompact?8:14)+y)*W+13+x]=icon.pixels[(y*icon.h/side)*icon.w+x*icon.w/side]|0xff000000u;
    auto line=[&](std::string str,int y,int size,uint32_t color){
        auto& font=NbFont();
        while(!str.empty() && font.Measure(str.c_str(),size)>W-left-16) {
            size_t n=str.size()-1;
            while(n && (str[n]&0xc0)==0x80) --n;
            str.resize(n);
        }
        if(str.empty()) return;
        std::vector<uint8_t> mask;
        int w=0,h=0,base=0;
        font.Raster(str.c_str(),size,mask,w,h,base);
        if(w<=0 || h<=0 || mask.size()<size_t(w)*h) return;
        for(int j=0;j<h;++j) for(int i=0;i<w;++i) {
            int yy=top+y+j-h/2;
            if(unsigned(yy)>=H || i+left>=W) continue;
            unsigned alpha=mask[j*w+i];
            if(!alpha) continue;
            auto& dst=(*out)[yy*W+i+left];
            uint32_t c=0xff000000u;
            for(int shift:{0,8,16}) c|=((((color>>shift)&255)*alpha+((dst>>shift)&255)*(255-alpha))/255)<<shift;
            dst=c;
        }
    };

    line((a.unlocked?"Unlocked! ":"")+a.title,nbCompact?30:22,23,a.unlocked?0xff89ee85u:0xffffffffu);
    if(nbCompact) continue;
    std::string detail=a.measured.empty()?a.description:"Progress   "+a.measured;
    size_t cut=detail.size();
    while(cut && NbFont().Measure(detail.substr(0,cut).c_str(),18)>W-left-16) {
        auto split=detail.rfind(' ',cut-1);
        if(split==std::string::npos || !split) break;
        cut=split;
    }
    line(detail.substr(0,cut),cut<detail.size()?48:55,18,0xffffd7c9);
    if(cut<detail.size()) line(detail.substr(cut+1),69,18,0xffffd7c9);
    if(nbBars && !a.measured.empty() && a.percent>=0 && a.percent<=100) {
        int width=W-left-18;
        auto bar=out->data()+(top+80)*W+left;
        for(int y=0;y<5;++y) {
            std::fill_n(bar+y*W,width,0xff554440u);
            std::fill_n(bar+y*W,int(width*a.percent/100.f),0xffffbca8u);
        }
    }
    }
    if(dim) for(auto& px:*out) px=(px&0xffffffu)|((((px>>24)*(10-dim))/10)<<24);
    {std::lock_guard guard(nb::lock);nb::trackSurface=out;}
    nb::flashRevision=nbFlash?nbGeneration+1:0;
    nbLastLine=key;nb::trackRevision=++nbGeneration;
}
static void NbTrackTick() {
    if(nb::active || VMManager::GetState()!=VMState::Running) return;
    using Clock=std::chrono::steady_clock;
    static Clock::time_point next{};
    auto now=Clock::now();
    if(now<next) return;
    next=now+std::chrono::seconds(1);
    unsigned game=0;
    {auto guard=Achievements::GetLock();
     if(Achievements::HasActiveGame() && !Achievements::IsHardcoreModeActive()) game=Achievements::GetGameID();}
    static unsigned seen=0,recorded=0;
    static Clock::time_point retry{};
    if(game!=nbPinGame) {recorded=0;retry={};}
    NbPinSession(game);
    unsigned changes=nbra::changes.load();
    bool capture=game && (changes!=seen || (game!=recorded && now>=retry));
    if(!capture && !nbFlash && nbPins.ids.empty()) return;
    auto snapshot=Achievements::GetPS5GameAchievements();
    if(capture && !snapshot.busy && snapshot.game_id==game) {
        retry=now+std::chrono::seconds(10);
        seen=changes;
        std::string user;
        {auto guard=Achievements::GetLock();
         if(Achievements::HasActiveGame() && Achievements::GetGameID()==game)
            if(auto name=Achievements::GetLoggedInUserName()) user=name;}
        auto serial=VMManager::GetDiscSerial();
        nb::Progress stats;
        stats.update(snapshot.entries,3);
        if(stats.total && !user.empty() && !serial.empty()) {
            std::string recent;
            if(!stats.visible.empty()) {
                const auto& a=snapshot.entries[stats.visible.front()];
                if(a.unlocked_at>0) recent=a.title;
            }
            nbra::save(user,serial,{stats.earned,stats.total,stats.score,stats.points,recent});
            recorded=game;
        } else recorded=0;
    }
    if(nbFlash || !nbPins.ids.empty()) NbRenderPins(snapshot);
}
void NbResumeTick(bool userAction) {
    NbTrackTick();
    auto& gate=nbstate::gate;
    if(!gate.armed) {
        int mode=nbstate::interval.load();
        if(mode && !nbstate::checkFrames && !userAction && !nb::active &&
           VMManager::GetState()==VMState::Running && VMManager::Internal::HasBootedELF() &&
           nbstate::timer.tick(std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch()).count(),mode,true)) {
            const auto serial=VMManager::GetDiscSerial();
            auto crc=VMManager::GetDiscCRC();
            if(!serial.empty() && crc) {
                auto file=nbstate::automatic(VMManager::GetSaveStateFileName(serial.c_str(),crc,1));
                std::string status;
                nbstate::report("Test 50 timed save "+serial,true);
                if(!NbWriteAuto(file,status)) {nbstate::interval=0;sys_notify(status.c_str());}
                else nbstate::report("Timed save verified");
            }
        }
        if(nbstate::checkFrames) {
            if(nbstate::checkFrames==120) nbstate::trace("CPU polling resumed");
            if(nbstate::checkFrames==119 || nbstate::checkFrames==111 || nbstate::checkFrames==91 ||
               nbstate::checkFrames==61) {
                char progress[120];
                std::snprintf(progress,sizeof(progress),"Poll %u  EE PC %08x  FPS %u",
                    121-nbstate::checkFrames,unsigned(cpuRegs.pc),nb::fps.load());
                nbstate::trace(progress);
            }
            if(!--nbstate::checkFrames) {
                nbstate::trace("120 post-load polls reached");nbstate::tracing=false;
            }
        }
        return;
    }
    using Gate=nbstate::ResumeGate;
    const bool running=VMManager::GetState()==VMState::Running;
    const auto result=gate.tick(userAction || nb::active,
        running && VMManager::Internal::HasBootedELF() && VMManager::GetDiscCRC()!=0);
    if(result==Gate::Wait) return;
    if(result!=Gate::Restore) {
        nbstate::trace(result==Gate::Timeout?"Timed out":"Cancelled");
        nbstate::tracing=false;
        sys_notify(result==Gate::Timeout?"Resume timed out. Starting normally.":"Resume cancelled by input.");
        return;
    }
    if(Achievements::IsHardcoreModeActive()) {
        nbstate::trace("Hardcore blocked restore");
        nbstate::tracing=false;
        nbstate::protect=true;
        sys_notify("Hardcore: starting without a save state.");
        return;
    }
    nbstate::trace("Game started. Selecting state");
    nbstate::protect=true;
    const auto serial=VMManager::GetDiscSerial();
    const auto crc=VMManager::GetDiscCRC();
    auto path=[&](int i){return VMManager::GetSaveStateFileName(serial.c_str(),crc,i);};
    int slot=0;
    if(nbstate::manual && !serial.empty() && crc && nbstate::cursor<int(nbstate::choices.size()))
        slot=nbstate::chosenSlot(path(nbstate::choices[nbstate::cursor].number));
    const auto primary=nbstate::automatic(path(1));
    const auto automatic=nbstate::recovering?nbstate::recoveryPath(primary,nbstate::alternate()):
        nbstate::locate(primary,nbstate::alternate());
    const bool found=!serial.empty() && crc && nbstate::verify(automatic);
    const bool useAuto=!nbstate::manual;
    nbstate::trace(found?"Matched automatic state":"No matching automatic state");
    nbstate::trace(("Newest manual slot: "+std::to_string(slot)).c_str());
    if(!nbstate::choose(nbstate::manual,found,slot!=0)) {
        nbstate::trace("Requested type missing. No fallback.");nbstate::tracing=false;
        sys_notify("No matching state of that type. Starting fresh.");return;
    }
    nbstate::trace(useAuto?"Loading automatic state":("Loading manual slot "+std::to_string(slot)).c_str());
    Error err;
    bool loaded=useAuto?VMManager::LoadState(automatic.c_str(),&err):VMManager::LoadStateFromSlot(slot,false,&err);
    if(!loaded) {
        nbstate::trace("Load failed");nbstate::trace(err.GetDescription().c_str());nbstate::tracing=false;
        sys_notify("Resume failed. Check nasbridge-resume.log");return;
    }
    nbstate::trace("Load returned successfully");
    nbstate::checkFrames=120;
}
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
    game.title=nb::gameTitle.empty()?game.stem:nb::gameTitle;
    if(game.title.empty()) game.title="PS2 system menu";
    auto& font=NbFont();
    NbPrefs();
    if(!NbFontReady()) {
        nb_paused=false;nb::active=false;VMManager::SetPaused(false);return;
    }
    const auto cover=NbCover(game,font);
    std::string elapsed="Playtime unavailable";
    {
        auto& session=nblib::session();
        std::lock_guard guard(session.mutex);
        if(session.game) elapsed="Playtime   "+nblib::duration(session.game->seconds);
    }
    auto slotPath=[&](int slot){return VMManager::GetSaveStateFileName(game.serial.c_str(),VMManager::GetDiscCRC(),slot);};
    nb::Image shot;
    int seen=-1;
    Sheet sheet;
    bool global=game.stem.empty(), dirty=false;
    std::vector<Page> pages;
    auto build=[&]{
        sheet.Open(paths,global?nullptr:&game);
        pages={{"Game",{}},{"State slots",{}},{"Audio",{}},{"NASBridge",{}},{"Gameplay",{}},{"Achievements",{}},{"Cheats",{}}};
        for(int tab:{fe::kTabSettings,fe::kTabControls}) {
            sheet.SetTab(tab);
            std::string group;
            for(auto r:sheet.rows()) {
                if(r.kind==Kind::Header) {group=r.label;continue;}
                if(r.kind!=Kind::Option && r.kind!=Kind::Patch && r.kind!=Kind::Cheat) continue;
                if(r.kind==Kind::Cheat) {pages[6].rows.push_back(r);continue;}
                if(pages.size()==7 || pages.back().name!=group || pages.back().tab!=tab)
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
        return nbstate::localStamp(st.st_mtime);
    };
    const char* profileNames[]={"Performance  2x","Balanced  4x","Quality  6x"};
    const char* corners[]={"Top right","Top left","Bottom right","Bottom left"};
    const char* modes[]={"Off","FPS","FPS + load"};
    const char* combos[]={"L2 + Down","L2 + Up","L1 + Touchpad"};
    auto saveOption=[&](std::string key,int value) {
        auto s=std::to_string(value);
        bool ok=sheet.OwnValue(key)==s || sheet.SetOwn(key,s,"NASBridge");
        if(ok) dirty=true;
        return ok;
    };
    auto canAuto=[&]{return !game.serial.empty() && VMManager::GetDiscCRC()!=0;};
    const auto autoPath=nbstate::automatic(slotPath(1));
    bool savedNow=false;
    bool existsNow=nbstate::verify(autoPath);
    int page=0,row=0,confirm=0,request=0;
    std::string msg;
    nb::painted=false;
    nb::key=0;
    int first=0;
    fe::GameAchievementsState achievements;
    nb::Progress progress;
    int order=0,filter=0,badgeTicks=0;
    nb::Image badge;
    auto updateList=[&]{
        progress.update(achievements.entries,filter==4?0:filter,order);
        if(filter==4) {
            auto& v=progress.visible;
            v.erase(std::remove_if(v.begin(),v.end(),[&](int i){
                return nbPinGame!=achievements.game_id || !nbPins.has(achievements.entries[i].id);
            }),v.end());
        }
    };
    auto refreshSet=[&]{
        achievements=Achievements::GetPS5GameAchievements();
        if(!achievements.busy) NbPinSession(Achievements::IsHardcoreModeActive()?0:achievements.game_id);
        updateList();
    };
    const int shortcuts=game.stem.empty()?7:8;
    int cheatFilter=0;
    std::vector<int> cheats;
    auto rowCount=[&]{return page==0?shortcuts+2:page==5?std::max(1,int(progress.visible.size())):page==6?int(cheats.size())+1:page==1?10:page<4?1:page==4?22:int(pages[page].rows.size());};
    auto draw=[&]{
        nb::Frame f;
        auto& p=pages[page];
        f.title=page==0?"Quick Settings  v1.0.1 RC6":page==1?"Save states":p.name;
        f.prev=pages[nb::wrap(page-1,int(pages.size()))].name;
        f.next=pages[nb::wrap(page+1,int(pages.size()))].name;
        f.states=page==1; f.confirm=confirm!=0;
        f.game=game.title;f.serial=game.serial.empty()?"PS5SX2":game.serial;
        f.time=elapsed;
        unsigned fps=nb::fps.load();
        f.performance=fps?"Before pause   "+std::to_string(fps)+" FPS":"FPS unavailable";
        auto accesses=nb_smb_data_count(0);
        f.network=accesses?"SMB cache   "+std::to_string(100*nb_smb_data_count(1)/accesses)+"%":"No SMB reads";
        if(f.states && seen!=row) {shot={};nb::preview(slotPath(row+1),shot,false);seen=row;}
        if(!f.states) seen=-1;
        f.scope=std::to_string(page+1)+"/"+std::to_string(pages.size())+"   PAUSED   ";
        f.scope+=global?"ALL GAMES":"THIS GAME";
        f.status=msg;
        if(page==0 || page==5 || page==6 || page==1)
            f.notice=Achievements::IsHardcoreModeActive()?"RA: Hardcore":Achievements::IsActive()?"RA: Casual":"RA: Inactive";
        if(page==6) {
            sheet.SetTab(fe::kTabSettings);
            cheats.clear();
            if(!global) cheats=nb::cheatIndices(p.rows,cheatFilter,[&](const auto& item){return sheet.NbEnabled(item);});
            row=std::min(row,int(cheats.size()));
        }
        f.total=rowCount();
        first=nb::scrollStart(first,row,f.total);
        int base=f.first=first;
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
            add(4,"Restart game");add(5,"Back to shelf",savedNow?"Saved":!nb::autosave?"Save off":canAuto()?"Auto-save":"Unavailable");
            add(6,"Create auto-save now",savedNow?"Verified":existsNow?"Replace":"Create");
            if(!game.stem.empty()) add(7,"Edit settings for",global?"All games":"This game");
            add(shortcuts,"Achievements","View set");
            add(shortcuts+1,"Cheats","This game");
            f.hint=row==5?"Cross   Leave     Square   Leave without saving":"Cross  Select    Triangle  Achievements    R1  Saves";
        } else if(page==1) {
            for(int i=0;i<10;i++) if(i>=base && i<base+9)
                add(i,"Slot "+std::to_string(i+1),stamp(i+1));
            f.hint="Square   Save      Cross   Load";
            if(msg.empty()) f.status="Slot "+std::to_string(row+1)+" of 10     /     PS5 local time";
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
                if(msg.empty()) f.status=share.state;
            }
            const auto hits=nb_smb_data_count(1),reads=nb_smb_data_count(0);
            add(8,"SMB reads from cache",reads?std::to_string(hits*100/reads)+"%":"No reads");
            f.hint="Cross  Refresh     Square  Save diagnostics";
        } else if(page==4) {
            auto res=sheet.OwnValue("upscale_multiplier");
            add(0,"Save on return",nb::autosave?"On":"Off");
            add(1,"Resolution profile",res=="2"?profileNames[0]:res=="4"?profileNames[1]:res=="6"?profileNames[2]:"Custom / inherited");
            add(2,"Info box",g_orbis_overlay_mode<0?"Default":modes[g_orbis_overlay_mode.load()]);
            add(3,"Box position",corners[nb::corner.load()]);
            add(4,"Box size",std::to_string(75+25*nb::scale.load())+"%");
            add(5,"FPS graph",g_orbis_fps_graph?"On":"Off");
            add(6,"Quick Settings shortcut",combos[nb::shortcut.load()]);
            add(7,"Game shortcuts","Configure");
            int period=nbstate::minutes[nbstate::interval.load()];
            add(9,"Timed auto-save",period?std::to_string(period)+" min":"Off");
            add(10,"Tracker position",corners[nb::pinCorner.load()]);
            add(11,"Tracker size",std::to_string(80+20*nb::pinScale.load())+"%");
            const char* opacityNames[]={"50%","70%","88%","100%"};
            add(12,"Tracker opacity",opacityNames[nbOpacity]);
            add(13,"Tracker progress bars",nbBars?"On":"Off");
            add(14,"Show tracker",nbShow?"On":"Off");
            add(15,"Compact tracker",nbCompact?"On":"Off");
            add(16,"Auto-dim tracker",nbFade?"After 60s":"Off");
            constexpr const char* timers[]={"Off","After 30s","After 60s","After 120s"};
            constexpr const char* styles[]={"Full","Compact","Off"};
            add(17,"Auto-hide tracker",timers[nbHide]);
            add(18,"RA unlock pop-up",styles[nbra::toast.load()]);
            add(19,"Settings backup v1",nbprotect::status());
            add(20,"Reset display options",global?"All games":"This game");
            add(21,"Reset tracker options","All games");
            add(8,"Auto-resume (all games)",nbstate::skip?"On":"Off");
            f.hint=row>=19?"Cross   Select":"Left / Right   Change      Cross   Select";
            if(msg.empty()) f.status=row==19?"Cross checks global, game and tracker backups. Saves are separate.":
                row==20?"Reset resolution scale, FPS overlay, graph, size and position. Relaunch to apply.":
                row==21?"Restore tracker and unlock pop-up defaults. Keep pinned goals.":
                row==18?"Casual only. Compact shows the badge, title and points. Sound is separate.":
                row==17?"Progress updates or resuming from Quick Settings bring hidden pins back.":
                row>=10?"All games. Pin up to three goals with R3 in Achievements.":row==0?"Separate automatic save. Manual slots stay untouched.":
                row==1?"Changes internal resolution only. Relaunch if needed.":
                row==9?"May briefly pause gameplay. Three backups per disc.":
                row==8?"Cross resumes automatically. R3 then Triangle shows launch choices.":
                row==6?"Hold for two seconds. Avoid overlapping game shortcuts.":"Changes apply on resume";
        } else if(page==5) {
            const auto& list=progress.visible;
            f.title=filter==4?"Pinned":filter==1?"Locked":filter==2?"Unlocked":filter==3?"Recently unlocked":"Achievements";
            if(filter!=3 && order) f.title+=order==1?" / Points":" / A-Z";
            f.scope=std::to_string(progress.earned)+" / "+std::to_string(progress.total)+"   "+
                progress.percentage()+"    "+std::to_string(progress.score)+" / "+std::to_string(progress.points)+" pts";
            if(progress.total) f.completion=int(progress.basisPoints());
            if(progress.warning && !Achievements::IsHardcoreModeActive()) f.notice="RA Casual - Unknown emulator";
            if(list.empty()) {
                add(0,progress.total?"No matching achievements":"No achievements loaded");
                if(msg.empty()) f.status=progress.total?"Square changes the filter":achievements.message.empty()?"Check sign-in on the shelf with L1 + Square":achievements.message;
            } else {
                for(int i=base;i<int(list.size()) && i<base+9;++i) {
                    const auto& a=achievements.entries[list[i]];
                    std::string value=a.unlocked?"Unlocked":a.measured.empty()?"Locked":a.measured;
                    add(i,(nbPins.has(a.id) && nbPinGame==achievements.game_id?"[Pin] ":"")+a.title,value+"   "+std::to_string(a.points)+" pts");
                }
                const auto& selected=achievements.entries[list[row]];
                f.status=msg.empty()?selected.description:msg;
                if(selected.unlocked && selected.unlocked_at>0) {
                    auto timeText=nbstate::localStamp(selected.unlocked_at);
                    if(!timeText.empty()) f.unlockedAt="Unlocked "+timeText;
                }
                f.badge=!badge.pixels.empty();
            }
            f.hint=filter==4?"L3 Sort   R3 Unpin   Square Filter   Cross Unpin all   Triangle Menu":filter==3?"Square Filter   Cross Refresh   Triangle Menu":"L3 Sort   R3 Pin   Square Filter   Cross Refresh   Triangle Menu";
        } else if(page==6) {
            f.scope="THIS GAME";
            if(global) {
                add(0,game.stem.empty()?"No game settings available":"Switch to This game");
                f.hint="Triangle  Menu";
                if(!game.stem.empty()) f.hint="Cross  Switch scope    Triangle  Menu";
            } else if(p.rows.empty()) {
                add(0,"No named cheats found");
                f.status="Check "+paths.cheats_dir+" for "+game.serial+" .pnach files";
                f.hint="Triangle  Menu";
            } else {
                f.title=cheatFilter==1?"Enabled cheats":cheatFilter==2?"Disabled cheats":"Cheats";
                f.scope=std::to_string(sheet.NbCount())+" enabled    THIS GAME";
                for(int i=base;i<int(cheats.size()) && i<base+9;++i) {
                    const auto& item=p.rows[cheats[i]];
                    bool enabled=sheet.NbEnabled(item);
                    add(i,item.label,enabled?"On":"Off");
                    f.enabled[i-base]=enabled;
                }
                add(int(cheats.size()),"Disable all cheats");
                if(msg.empty()) {
                    if(row==int(cheats.size())) f.status=cheats.empty()?"No matching cheats. Disable all affects every filter for this game.":"Clear all cheat selections for this game across every filter";
                    else {
                        const auto& item=p.rows[cheats[row]];
                        f.status=item.patch_desc.empty()?item.label:item.patch_desc;
                    }
                }
                f.hint="Cross  Select   Square  Filter   Relaunch to apply   Triangle  Menu";
            }
        } else {
            sheet.SetTab(p.tab);
            for(int i=base;i<int(p.rows.size()) && i<base+9;i++)
                {add(i,p.rows[i].label,sheet.Value(p.rows[i]));f.restart[i-base]=!p.rows[i].def || p.rows[i].def->restart;}
            auto& r=p.rows[row];
            f.scope+="    "+std::to_string(row+1)+"/"+std::to_string(p.rows.size());
            if(msg.empty()) f.status=(r.def && !r.def->restart)?"Auto save / apply on resume":"Auto save / relaunch game";
            f.hint="Left / right  change    Triangle  reset";
        }
        auto surface=nb::compose(f,f.badge?badge:f.states?shot:cover,font);
        std::lock_guard guard(nb::lock);
        nb::surface=std::move(surface);
        ++nb::revision;
    };
    draw();
    MTGS::RunOnGSThread([]{ MTGS::SetRunIdle(true); });
    auto saveNow=[&]()->bool {
        nbstate::report("Test 50: "+game.serial+" CRC "+std::to_string(VMManager::GetDiscCRC())+" target "+autoPath,true);
        if(!canAuto() || autoPath.empty()) {
            msg=game.serial.empty()?"No disc serial":autoPath.empty()?"Missing state path":"No disc CRC";
            nbstate::report(msg);return false;
        }
        nbstate::report("Drawing save status");
        msg="Writing automatic save...";draw();
        if(!NbWriteAuto(autoPath,msg)) return false;
        struct stat st{};
        nbstate::valid(autoPath,st);
        existsNow=savedNow=true;
        msg="Auto-save verified  "+std::to_string(st.st_size/1048576)+" MiB";
        nbstate::report(msg);return true;
    };
    int ticks=0,refresh=0;
    while(VMManager::GetState()==VMState::Paused) {
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
        unsigned k=nb::key.exchange(0);
        if(k==0x2000) break;
        if(!nb::painted) {if(++ticks>180) break; continue;}
        if(!k) {
            if(page==5 && !progress.visible.empty() && badgeTicks<=200 && (++badgeTicks==14 || badgeTicks==80 || badgeTicks==200)) {
                auto bytes=Achievements::GetPS5AchievementBadge(achievements.entries[progress.visible[row]].id);
                fe::CoverImage art;
                if(!bytes.empty() && fe::CoverService::Decode(bytes,192,art,512) && !art.rgba.empty()) {
                    badge.w=art.width;badge.h=art.height;
                    badge.pixels.resize(art.rgba.size()/4);
                    std::memcpy(badge.pixels.data(),art.rgba.data(),badge.pixels.size()*4);
                    if(!achievements.entries[progress.visible[row]].unlocked)
                        for(auto& pixel:badge.pixels) pixel=nb::grayscale(pixel);
                    badgeTicks=201;draw();
                }
            }
            if(page==3 && ++refresh>=62) { refresh=0;draw(); }
            continue;
        }
        badge={};badgeTicks=0;
        int armed=confirm;
        confirm=0;msg.clear();
        int count=rowCount();
        if(k==1024 || k==2048) {
            page=nb::wrap(page+(k==1024?-1:1),int(pages.size()));row=first=0;
            if(page==5) refreshSet();
        } else if(page==0 && (k==4096 || (k==0x4000 && row>=shortcuts))) {
            page=k==4096 || row==shortcuts?5:6;
            first=row=0;
            if(page==5) refreshSet();
        } else if((page==5 || page==6) && k==4096) {
            page=row=first=0;
        } else if(page==5 && k==2 && filter!=3) {
            order=(order+1)%3;first=row=0;
            updateList();
        } else if(page==5 && k==4 && !progress.visible.empty()) {
            const auto& item=achievements.entries[progress.visible[row]];
            if(Achievements::IsHardcoreModeActive()) msg="Tracking is available in Casual only";
            else if(item.id && achievements.game_id) {
                NbPinSession(achievements.game_id);
                bool remove=nbPins.has(item.id);
                if(remove) nbPins.drop(item.id);
                else if(item.unlocked) {msg="Choose a locked achievement to track";draw();continue;}
                else if(!nbPins.add(item.id)) {msg="Three pins in use. Unpin one with R3 first.";draw();continue;}
                nbLastLine.clear();
                NbRenderPins(achievements);
                if(filter==4) {updateList();first=row=0;}
                msg=std::to_string(nbPins.ids.size())+"/3 pinned. Circle to resume.";
                if(!NbWritePins(nbPinGame)) msg="Pins changed for this session only. Save failed.";
            }
        } else if(page==5 && k==0x8000) {
            filter=(filter+1)%5;
            updateList();
            first=row=0;
        } else if(page==5 && k==0x4000) {
            if(filter!=4) {refreshSet();row=std::min(row,rowCount()-1);}
            else if(!nbPinGame || nbPinGame!=achievements.game_id || nbPins.ids.empty()) msg="No pins for this game";
            else if(armed!=702) {confirm=702;msg="Press Cross again to unpin all goals for this game";}
            else {
                nbPins.ids.clear();nbFlash=false;nbLastLine.clear();nb::trackRevision=0;
                msg=NbWritePins(nbPinGame)?"All goals unpinned":"Cleared for this session only. Save failed.";
                first=row=0;updateList();
            }
        } else if(page==6 && k==0x8000 && !global && !pages[6].rows.empty()) {
            cheatFilter=(cheatFilter+1)%3;first=row=0;
        } else if((page==5 || page==6) && (k==32 || k==128)) {
            row=std::clamp(row+(k==32?9:-9),0,count-1);
        } else if(page==6 && k==0x4000) {
            if(global) {if(!game.stem.empty()) {global=false;build();row=first=0;}}
            else if(!pages[6].rows.empty() && row==int(cheats.size())) {
                if(!sheet.NbCount()) msg="No cheats enabled";
                else if(armed!=700) {confirm=700;msg="Press Cross again to disable all cheats for this game";}
                else msg=sheet.NbDisableAll()?"Cheats disabled. Relaunch to apply":"Could not save cheat settings";
            } else if(!pages[6].rows.empty()) {
                auto r=pages[6].rows[cheats[row]];
                if(!sheet.NbEnabled(r) && Achievements::IsHardcoreModeActive()) {
                    msg="Cheats unavailable in Hardcore mode";draw();continue;
                }
                if(!sheet.NbEnabled(r) && Achievements::IsActive() && armed!=701) {
                    confirm=701;msg="RetroAchievements active. Cheats may affect progress. Cross again to enable.";
                    draw();continue;
                }
                bool ok=sheet.Step(r,1);
                msg=ok?"Cheat setting saved. Relaunch to apply":"Could not save cheat setting";
            }
        } else if(k==16 || k==64) row=nb::wrap(row+(k==16?-1:1),count);
        else if(page==0 && row==5 && k==0x8000) {
            if(armed==0x8000) {request=3;break;}
            confirm=0x8000;msg="Square again to leave without saving";
        }
        else if(page==0 && k==0x4000) {
            if(row==0) break;
            if(row==1 || row==2) { request=row==1?4:6;break; }
            if(row==3) { ++g_orbis_filter_cycle;break; }
            if(row==7) { global=!global;build(); }
            else if(row==6) {
                if(existsNow && armed!=2) {confirm=2;msg="Cross again to replace automatic save";}
                else saveNow();
            }
            else if(armed!=1) {
                confirm=1;msg=row==4?"Cross again to restart":savedNow?"Cross again to leave with verified save":
                    nb::autosave?"Cross again to save and leave":"Cross again to leave without saving";
            } else if(row==5) {
                if(!savedNow && nb::autosave && !saveNow()) {draw();continue;}
                if(!savedNow) nbstate::report("Back to shelf: Save on return is off",true);
                request=3;break;
            }
            else if(VMManager::RequestReset()) break;
            else msg="Reset cancelled";
        } else if(page==1 && (k==0x4000 || k==0x8000)) {
            bool save=k==0x8000;
            bool empty=stamp(row+1)=="Empty";
            if(!save && Achievements::IsHardcoreModeActive()) msg="State loading unavailable in Hardcore mode";
            else if(!save && empty) msg="Slot empty";
            else if(!empty && armed!=int(k)) {
                confirm=k;msg=save?"Square again to overwrite":"Cross again to load";
            } else if(save) {
                bool failed=false;
                VMManager::SaveStateToSlot(row+1,false,[&](const std::string&){failed=true;});
                msg=failed?"Save failed":"Saved";
                if(!failed) {
                    nb::Image pic;
                    seen=-1;
                    if(!MTGS::SaveMemorySnapshot(360,270,true,true,&pic.w,&pic.h,&pic.pixels)
                        || !nb::preview(slotPath(row+1),pic,true)) msg="Saved without preview";
                }
            } else if(VMManager::LoadStateFromSlot(row+1,false,nullptr)) break;
            else msg="Load failed";
        } else if(page==2 && (k==32 || k==128 || k==4096)) {
            SPU2::SetOutputVolume(k==4096?100:std::clamp(int(SPU2::GetOutputVolume())+(k==32?5:-5),0,100));
        } else if(page==3 && k==0x8000) {
            bool ok=false;
            if(FILE* out=fopen("/data/PCSX2/nasbridge-diagnostics.txt","wb")) {
                auto stats=OrbisNfs::GetStats();
                int written=fprintf(out,"PS5SX2-NASBridge v1.0.1 RC6\nFPS before pause %u\nRead MiB %llu\nSMB reads %llu\nSMB cache hits %llu\nReconnect attempts %u\nRecovered reads %u\nFailures %u\n",
                    unsigned(nb::fps.load()),(unsigned long long)(stats.bytes>>20),
                    (unsigned long long)nb_smb_data_count(0),(unsigned long long)nb_smb_data_count(1),
                    nb_smb_counter(0),nb_smb_counter(1),nb_smb_counter(2));
                ok=fclose(out)==0 && written>0;
            }
            msg=ok?"Saved /data/PCSX2/nasbridge-diagnostics.txt":"Could not write diagnostics";
        } else if(page==4 && (k==32 || k==128 || k==0x4000)) {
            int step=k==128?-1:1;
            bool ok=true;
            if(row>=19) {
                if(k!=0x4000) {draw();continue;}
                if(row==19) {
                    nbprotect::warning=false;
                    nbprotect::protect(paths.gs_ini);
                    if(!game.stem.empty()) nbprotect::protect(s_game_ini_path);
                    nbprotect::protect(NbPinFile(0),true);
                    msg=nbprotect::warning?"Check settings files or free space. Backup unavailable.":
                        nbprotect::recovered?"Recovery detected. Relaunch to apply restored settings.":"Existing settings checked. Backup format v1.";
                } else if(armed!=800+row) {
                    confirm=800+row;
                    msg=row==21?"Cross again to reset tracker options for all games":
                        global?"Cross again to reset global display options":"Cross again to reset this game's display options";
                } else if(row==20) {
                    std::vector<fe::settings::Change> reset;
                    for(auto key:{"upscale_multiplier","PS5SX2/Overlay","PS5SX2/NBCorner","PS5SX2/NBSize","PS5SX2/FpsGraph"})
                        reset.push_back({fe::settings::Change::Unset,key,{}});
                    ok=sheet.NbDisplayReset(reset);
                    if(ok) {build();msg="Display options reset. Relaunch to apply.";}
                } else {
                    int old[]={nb::pinCorner.load(),nb::pinScale.load(),nbOpacity,nbBars,nbShow,nbCompact,nbFade,nbHide,nbra::toast.load()};
                    auto setPrefs=[](const int* v) {
                        nb::pinCorner=v[0];nb::pinScale=v[1];nbOpacity=v[2];nbBars=v[3];
                        nbShow=v[4];nbCompact=v[5];nbFade=v[6];nbHide=v[7];nbra::toast=v[8];
                    };
                    const int defaults[]={3,1,2,1,1,0,0,0,0};
                    setPrefs(defaults);
                    ok=NbWritePins(0);
                    if(!ok) setPrefs(old);
                    else {nbLastLine.clear();msg="Tracker options reset. Pins preserved.";}
                }
            } else if(row>=10) {
                if(row==10) nb::pinCorner=nb::wrap(nb::pinCorner.load()+step,4);
                if(row==11) nb::pinScale=nb::wrap(nb::pinScale.load()+step,3);
                if(row==12) nbOpacity=nb::wrap(nbOpacity+step,4);
                if(row==13) nbBars=!nbBars;
                if(row==14) nbShow=!nbShow;
                if(row==15) nbCompact=!nbCompact;
                if(row==16) nbFade=!nbFade;
                if(row==17) nbHide=nb::wrap(nbHide+step,4);
                if(row==18) nbra::toast=nb::wrap(nbra::toast.load()+step,3);
                if(!nbShow) nb::trackRevision=0;
                nbLastLine.clear();
                if(nbFlash || !nbPins.ids.empty()) NbRenderPins(Achievements::GetPS5GameAchievements());
                ok=NbWritePins(0);
            } else if(row==9) {
                int next=nb::wrap(nbstate::interval.load()+step,5);
                ok=saveOption("PS5SX2/NBInterval",next);
                if(ok) {nbstate::interval=next;nbstate::timer={};}
            } else if(row==8 && Achievements::IsHardcoreModeActive() && !nbstate::skip)
                msg="Auto-resume unavailable in Hardcore mode";
            else if(row==8) ok=nbstate::toggle();
            else if(row==7) {
                bool found=false;
                for(int j=7;j<int(pages.size()) && !found;++j)
                    for(int i=0;i<int(pages[j].rows.size());++i) {
                        auto def=pages[j].rows[i].def;
                        if(def && def->key=="PS5SX2/SaveButton1") {
                            page=j;row=i;found=true;break;
                        }
                    }
                if(!found) msg="Open Controls from the shelf";
            } else if(row==1) {
                auto res=sheet.OwnValue("upscale_multiplier");
                int cur=res=="2"?0:res=="4"?1:res=="6"?2:1-step;
                ok=saveOption("upscale_multiplier",2+2*nb::wrap(cur+step,3));
            } else {
                auto adjust=[&](const char* key,std::atomic<int>& setting,int choices) {
                    int next=nb::wrap(setting.load()+step,choices);
                    ok=saveOption(key,next);
                    if(ok) setting=next;
                };
                if(row==0) adjust("PS5SX2/NBAuto",nb::autosave,2);
                if(row==2) adjust("PS5SX2/Overlay",g_orbis_overlay_mode,3);
                if(row==3) adjust("PS5SX2/NBCorner",nb::corner,4);
                if(row==4) adjust("PS5SX2/NBSize",nb::scale,4);
                if(row==5) adjust("PS5SX2/FpsGraph",g_orbis_fps_graph,2);
                if(row==6) adjust("PS5SX2/NBShortcut",nb::shortcut,3);
            }
            if(!ok) msg="Could not save setting";
        } else if(page>=7 && (k==32 || k==128 || k==4096 || k==0x4000)) {
            auto r=pages[page].rows[row];
            if(Achievements::IsHardcoreModeActive() && (r.kind==Kind::Patch ||
                (r.def && nb::restrictedOption(r.def->key)))) {
                msg="Setting locked in Hardcore mode";draw();continue;
            }
            bool ok=k==4096?sheet.Reset(r):sheet.Step(r,k==128?-1:1);
            dirty|=ok;
            if(!ok) msg="No change / check settings file";
        }
        draw();
    }
    nbWake=std::chrono::steady_clock::now();
    nb::active=false;
    {std::lock_guard guard(nb::lock);nb::surface.reset();}
    nb_paused=false;
    MTGS::RunOnGSThread([]{ MTGS::SetRunIdle(false); });
    if(request==3) {OrbisBackToMenuCpu();return;}
    if(dirty) orbis_reload_gs_ini_cpu();
    if(request) g_orbis_state_request.store(request);
    if(VMManager::GetState()==VMState::Paused) VMManager::SetPaused(false);
}
