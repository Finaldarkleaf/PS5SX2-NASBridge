# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
base=Path("upstream/ps5/frontend")
(base/"nb_index.h").write_bytes(Path("menu/nb_index.h").read_bytes())
def sub(src,old,new):
    assert src.count(old)==1,old
    return src.replace(old,new)
network=base.parent/"coreorbis/orbis-shims/OrbisNfs.cpp"
src=network.read_text()
src=sub(src,"std::atomic<int> g_share_count{0};",'''std::atomic<int> g_share_count{0};
extern "C" unsigned long long nb_library_id() {
    std::lock_guard<std::mutex> lock(g_shares_mutex);
    unsigned long long id=14695981039346656037ULL;
    for(const auto& item:g_shares) if(item->smb) {
        std::lock_guard<std::mutex> guard(item->mutex);
        const auto& c=*item->smb;
        for(unsigned char ch:c.host+"/"+c.share+"/"+c.folder) id=(id^ch)*1099511628211ULL;
    }
    return id;
}''')
network.write_text(src)
g=base/"fe_games.cpp"
s='#include "nb_index.h"\nextern "C" unsigned long long nb_library_id();\n'+g.read_text()
s=sub(s,'std::string ChdSerial(const std::string& path)\n{\n\tconst std::string key = SerialKey(path);','''std::string ChdSerial(const std::string& path,bool useLegacy=true)
{
    const std::string key = useLegacy?SerialKey(path):std::string();''')
s=sub(s,'std::vector<std::string>* subdirs)\n{','std::vector<std::string>* subdirs, nbindex::Scan& scan)\n{')
s=sub(s,'std::any_of(games.begin(), games.end(), [&](const GameInfo& g) { return g.file == file; })','scan.seen.count(file)')
s=sub(s,'MakeTitle(g.stem, g.title, g.region, g.extra);','''MakeTitle(g.stem, g.title, g.region, g.extra);
        scan.seen.insert(file);
        if(scan.indexed) scan.metadata.push_back(st);''')
s=sub(s,'std::vector<GameInfo> ScanGames(const std::vector<std::string>& dirs)\n{','''static std::vector<GameInfo> ScanImpl(const std::vector<std::string>& dirs,nbindex::Scan& scan)
{''')
s=sub(s,'ScanDir(dir, games, &subdirs);','ScanDir(dir, games, &subdirs, scan);')
s=sub(s,'ScanDir(dir + "/" + sub, games, nullptr);','ScanDir(dir + "/" + sub, games, nullptr, scan);')
s=sub(s,'\tSortGames(games);\n\treturn games;',r'''    if(!scan.indexed) SortGames(games);
    return games;
}
std::vector<GameInfo> ScanGames(const std::vector<std::string>& dirs) {
    nbindex::Scan scan;
    return ScanImpl(dirs,scan);
}
std::vector<GameInfo> IndexedShelf(const std::vector<std::string>& dirs,const std::string& cache) {
    nbindex::Scan scan;
    scan.indexed=true;
    scan.source=std::to_string(nb_library_id());
    const auto file=cache+".nb13";
    scan.migrate=!cache.empty() && access(file.c_str(),F_OK)!=0;
    if(!cache.empty()) nbindex::load(file,scan.previous);
    auto games=ScanImpl(dirs,scan);
    for(size_t i=0;i<games.size();++i) {
        auto& g=games[i];
        g.serial=scan.identify(g.path,scan.metadata[i],[&]{
            const char* name=g.file.c_str();
            const bool compressed=HasExtension(name,".chd") || HasExtension(name,".cso") || HasExtension(name,".zso");
            return compressed?ChdSerial(g.path,scan.migrate):ReadSerial(g.path);
        });
    }
    const char* result="unchanged";
    if(!cache.empty() && !scan.current.empty() && scan.current!=scan.previous) {
        auto slash=file.rfind('/');
        if(slash!=std::string::npos) mkdir(file.substr(0,slash).c_str(),0777);
        result=nbindex::save(file,scan.current)?"saved":"write failed";
    }
    std::printf("[NASBridge] index: %u reused, %u probed, %zu valid, %s\n",scan.hits,scan.misses,scan.current.size(),result);
    return games;''')
start=s.index('void ReadBadges(')
end=s.index('bool ShowHiddenGames',start)
# Leave single-game updates on the original path.
s=s[:end]+r'''void ShelfBadges(std::vector<GameInfo>& games,const std::string& settings,const std::string& gs,const std::string& patches) {
    const auto scale=IniValue(gs,"upscale_multiplier");
    std::unordered_set<std::string> settingsFiles;
    const bool wide=IniValue(gs,"EmuCore/EnableWideScreenPatches")=="true";
    std::vector<std::string> patchFiles;
    DIR* d=opendir(settings.c_str());
    const bool listed=d!=nullptr;
    if(d) {
        while(const auto* entry=readdir(d)) settingsFiles.insert(entry->d_name);
        closedir(d);
    }
    if(wide && (d=opendir(patches.c_str()))) {
        while(const auto* entry=readdir(d)) patchFiles.emplace_back(entry->d_name);
        closedir(d);
        std::sort(patchFiles.begin(),patchFiles.end());
    }
    for(auto& g:games) {
        if(!listed || settingsFiles.count(g.stem+".ini")) {
            ReadBadges(g,settings,gs,patches);
            continue;
        }
        if(!scale.empty() && scale!="1") g.badges.push_back(scale+"x");
        if(!wide || g.serial.empty()) continue;
        auto i=std::lower_bound(patchFiles.begin(),patchFiles.end(),g.serial);
        for(;i!=patchFiles.end() && i->find(g.serial)==0;++i)
            if(FileHas(patches+"/"+*i,"[Widescreen 16:9]")) {g.badges.push_back("16:9");break;}
    }
}

'''+s[end:]
g.write_text(s)
fp=base/"fe_ps5.cpp"
s=fp.read_text()
pos=s.index("std::string orbis_frontend_run(")
s=s[:pos]+'''namespace fe {
std::vector<GameInfo> IndexedShelf(const std::vector<std::string>&,const std::string&);
void ShelfBadges(std::vector<GameInfo>&,const std::string&,const std::string&,const std::string&);
}
'''+s[pos:]
start=s.index('std::vector<GameInfo> games = ScanGames(dirs);',pos)
end=s.index('// vk-285-109: a CHD',start)
s=s[:start]+'''std::vector<GameInfo> games = IndexedShelf(dirs,paths.serial_cache);
    int on_usb=0;
    for(auto& g:games) {
        ApplyGameDbTitle(g);
        nbRegion(g.region,g.serial);
        on_usb+=OnUsb(g.path)?1:0;
        '''+s[end:]
s=sub(s,'SortGames(games); // vk-285-113: by the titles','ShelfBadges(games,paths.settings_dir,paths.gs_ini,paths.patches_dir);\n\tSortGames(games); // vk-285-113: by the titles')
(base/"region.h").write_bytes(Path("menu/region.h").read_bytes())
fp.write_text('#include "region.h"\n'+s)
