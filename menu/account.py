# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
root = Path("upstream/ps5/coreorbis")
p = root / "orbis-shims/ProsperoAchievements.cpp"
s = p.read_text()
a = s.index("struct stat st;", s.index("bool OrbisAchievementsInit("))
b = s.index("\n\t{", s.index("account.state.available = loaded", a))
s = "#include <cerrno>\n#include <fcntl.h>\n#include <unistd.h>\n" + s[:a] + """
    account.state = {};
    auto check = [&]() -> std::string {
        struct stat st{};
        const int fd = open(path.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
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
                return failure ? "Account permissions failed (" + std::to_string(failure) + ")"
                               : "Account permissions could not be verified";
        }
        if (st.st_size && !account.credentials->Load())
            return "Account INI read failed";
        return {};
    };
    account.state.message = check();
    account.state.available = account.state.message.empty();
    if (!account.state.available)
        account.credentials = std::make_unique<INISettingsInterface>(std::string{});
""" + s[b:]
s = s.replace('if (!account.state.available)\n\t\taccount.state.message = "Could not read or protect account storage.";', '')
assert "Could not read or protect" not in s
p.write_text(s)

p = root / "tests/achievements/test_account.cpp"
s = p.read_text()
a = s.index("// pr9n", s.index("const std::string path = directory"))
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
