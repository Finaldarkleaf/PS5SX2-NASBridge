# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
root = Path("upstream/ps5/coreorbis")
p = root / "orbis-shims/ProsperoAchievements.cpp"
s = p.read_text()
a = s.index("const std::string path = directory", s.index("bool OrbisAchievementsInit("))
b = s.index("\n\t{", s.index("account.state.available = loaded", a))
s = "#include <cerrno>\n#include <fcntl.h>\n#include <unistd.h>\n" + s[:a] + """
    account.state = {};
    const std::string original = directory + "/achievements-secrets.ini";
    const std::string alternate = directory + "/nasbridge-ra-private.ini";
    std::string path = original;
    bool denied = false;
    auto check = [&]() -> std::string {
        struct stat st{};
        account.credentials = std::make_unique<INISettingsInterface>(path);
        const int flags = O_RDONLY | O_NOFOLLOW | O_NONBLOCK;
        int fd = open(path.c_str(), flags);
        if (fd < 0 && path == original && (errno == EACCES || errno == EPERM)) {
            denied = true;
            return "Account access denied";
        }
        if (fd < 0 && errno == ENOENT && path == alternate) {
            fd = open(path.c_str(), flags | O_CREAT | O_EXCL, 0600);
            if (fd < 0) return "Private account create failed (" + std::to_string(errno) + ")";
        }
        if (fd < 0) {
            if (errno == ENOENT) return {};
            return "Account open failed (" + std::to_string(errno) + ")";
        }
        struct Guard { int value; ~Guard() { close(value); } } guard{fd};
        if (fstat(fd, &st) != 0)
            return "Account fstat failed (" + std::to_string(errno) + ")";
        if (!S_ISREG(st.st_mode)) return "Account path is not a regular file";
        // A private file created by mkstemp needs no chmod on startup.
        if ((st.st_mode & 0777) != 0600) {
            const int failure = fchmod(fd, 0600) == 0 ? 0 : errno;
            if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) ||
                (st.st_mode & 0777) != 0600)
            {
                if (path == original && (failure == EPERM || failure == EACCES))
                    denied = true;
                return failure ? "Account permissions failed (" + std::to_string(failure) + ")"
                               : "Account permissions could not be verified";
            }
        }
        if (st.st_size && !account.credentials->Load())
            return "Account INI read failed";
        return {};
    };
    account.state.message = check();
    if (denied) {
        path = alternate;
        account.state.message = check();
    }
    account.state.available = account.state.message.empty();
    if (denied && account.state.available)
        account.state.message = "Using private NASBridge account storage";
    if (!account.state.available)
        account.credentials = std::make_unique<INISettingsInterface>(std::string{});
""" + s[b:]
s = s.replace('if (!account.state.available)\n\t\taccount.state.message = "Could not read or protect account storage.";', '')
assert "Could not read or protect" not in s
assert 'if (starts("Invalid credentials"))' in s
s=s.replace('if (starts("Invalid credentials"))','''if (starts("NB_SAVE_FAILED"))
            message = "Account accepted. Could not save login in /data/PCSX2. Check storage and permissions.";
        else if (starts("Failed to create client") || starts("Failed to create login request"))
            message = "Could not start RetroAchievements connection. Restart the app and try again.";
        else if (starts("rc_client_get_user_info"))
            message = "Missing account details in server response. Try again later.";
        else if (starts("Invalid credentials"))''',1)
p.write_text(s)
ra=Path("upstream/pcsx2/Achievements.cpp")
src=ra.read_text()
a=src.index("if (!secretsInterface->Save(params->error))")
b=src.index("params->result = false;",a)
ra.write_text(src[:b]+'Error::SetString(params->error, "NB_SAVE_FAILED");\\n        '+src[b:])
boot=root/"main-boot.cpp"
src=boot.read_text()
a=src.index("  fe.gamedb_file =")
boot.write_text(src[:a]+'''  static const bool checked_resources = [](){
    auto missing=[](const char* name){
      struct stat st{};
      auto path=std::string(OrbisDir("resources"))+"/"+name;
      return stat(path.c_str(),&st)!=0 || !S_ISREG(st.st_mode) || !st.st_size;
    };
    const bool db=missing("GameIndex.yaml");
    const bool shaders=missing("shaders/common/fxaa.fx") || missing("shaders/vulkan/convert.glsl") || missing("shaders/vulkan/present.glsl");
    if(db||shaders) sys_notify(shaders ? (db ? "Check /data/PCSX2/resources for GameIndex.yaml and shaders" : "Check /data/PCSX2/resources/shaders for missing files") : "GameIndex.yaml missing or unreadable. Using filenames and serials.");
    return true;
  }();
  (void)checked_resources;
'''+src[a:])
# Host-only fault injection, including when CI runs as root.
mock = s.replace("int fd = open(path.c_str(), flags);",
    "int fd = path == original ? (errno = EACCES, -1) : open(path.c_str(), flags);")
assert mock != s
(root / "tests/achievements/denied.cpp").write_text(mock)

p = root / "tests/achievements/test_account.cpp"
s = p.read_text()
a = s.index("// pr9n", s.index("const std::string path = directory"))
(p.parent / "denied_test.cpp").write_text(s[:a] + """
    std::ofstream(path) << "original";
    MemorySettingsInterface settings;
    assert(OrbisAchievementsInit(settings,directory));
    auto service=OrbisAchievementsAccountService();
    assert(service.login("first","synthetic-password"));
    OrbisAchievementsWaitForLogin();
    assert(service.state().authenticated);
    auto other=directory+"/nasbridge-ra-private.ini";
    struct stat st{};
    assert(stat(other.c_str(),&st)==0 && (st.st_mode & 0777)==0600);
    assert(OrbisAchievementsInit(settings,directory));
    assert(service.state().saved && service.state().username=="first");
    service.logout();
    assert(!service.state().saved);
    std::string original;
    std::ifstream(path) >> original;
    assert(original=="original");
}
""")
p.write_text(s[:a] + """
    {
        MemorySettingsInterface probe;
        assert(mkdir(path.c_str(),0700)==0);
        assert(!OrbisAchievementsInit(probe,directory));
        assert(!OrbisAchievementsAccountService().login("blocked","dummy"));
        assert(rmdir(path.c_str())==0);
        assert(symlink("missing.ini",path.c_str())==0);
        assert(!OrbisAchievementsInit(probe,directory));
        assert(unlink(path.c_str())==0);
        std::ofstream(path).close();
        assert(chmod(path.c_str(),0644)==0);
        assert(OrbisAchievementsInit(probe,directory));
        struct stat st{};
        assert(stat(path.c_str(),&st)==0 && (st.st_mode & 0777)==0600);
        assert(unlink(path.c_str())==0);
    }
    """ + s[a:])

fault = (root / "orbis-shims/ProsperoAchievements.cpp").read_text()
assert fault.count("fchmod(fd, 0600)") == 1
(root / "tests/achievements/chmod.cpp").write_text(fault.replace("fchmod(fd, 0600)", "(path == original ? (errno = EPERM, -1) : fchmod(fd, 0600))"))
(p.parent / "chmod_test.cpp").write_text((p.parent / "denied_test.cpp").read_text().replace('<< "original";','<< "original"; assert(chmod(path.c_str(),0644)==0);'))
