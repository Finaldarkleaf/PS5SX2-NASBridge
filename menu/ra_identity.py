# SPDX-License-Identifier: GPL-3.0-or-later
"""Set the fork product for both RetroAchievements clients before linking."""
from pathlib import Path
import re
import sys

root = Path("upstream")
match = re.fullmatch(r"nasbridge-smb-([1-9][0-9]*)", sys.argv[1])
if not match:
    raise SystemExit("Expected numeric NASBridge test build")
product = "PS5SX2-NASBridge/0.0." + match[1]
core = root / "ps5/coreorbis"
boot = core / "main-boot.cpp"
src = boot.read_text()
start = src.index("std::string OrbisUserAgentProduct()\n{")
end = src.index("\n}", start)
assert 'std::string("PS5SX2/")' in src[start:end]
src = src[:start] + 'std::string OrbisUserAgentProduct()\n{\n  return "' + product + '";' + src[end:]
boot.write_text(src)

# Do not silently lose the shared identity or the Casual-only restriction on rebase.
runtime = (root / "pcsx2/Achievements.cpp").read_text()
browser = (core / "orbis-shims/ProsperoAchievementBrowser.cpp").read_text()
for client in (runtime, browser):
    assert "HTTPDownloader::Create(Host::GetHTTPUserAgent())" in client
assert 'return OrbisUserAgentProduct() + " " + clause;' in (root / "pcsx2/Host.cpp").read_text()
assert 'm_client.user_agent = user_agent;' in (core / "orbis-shims/ProsperoHTTPConsole.cpp").read_text()
assert 'const bool wanted_hardcore_mode = false;' in runtime
assert '"ChallengeMode", false' in (core / "orbis-shims/ProsperoAchievements.cpp").read_text()
print("Checked Casual client product", product)

# Carry the live client's unlock time through the read-only snapshot.
header = root / "ps5/frontend/fe_game_achievements.h"
data = header.read_text()
anchor = "std::shared_ptr<const std::vector<uint8_t>> image;"
assert data.count(anchor) == 1
header.write_text(data.replace(anchor, anchor + "\n\t\tint64_t unlocked_at = 0;\n\t\tstd::string measured; float percent = 0;"))
(core/"include-orbis/NBRecord.h").write_bytes(Path("menu/record.h").read_bytes())
runtime='#include "../ps5/coreorbis/include-orbis/NBRecord.h"\n'+runtime
anchor = "entry.unlocked = achievement->unlocked != RC_CLIENT_ACHIEVEMENT_UNLOCKED_NONE;"
assert runtime.count(anchor) == 1
# Reuse native badge, sound and notification preferences. Don't synthesize unlocks on refresh.
def once(old, new):
    global runtime
    assert runtime.count(old) == 1, old
    runtime = runtime.replace(old, new)

once('void Achievements::HandleUnlockEvent(const rc_client_event_t* event)\n{',
     'void Achievements::HandleUnlockEvent(const rc_client_event_t* event)\n{\n\t++nbra::changes;')
once('PS5Toast(PS5ToastKind::Unlock, title, cheevo->description, badge_path, badge_url);',
     'if (int mode=nbra::toast.load(); mode!=2) PS5Toast(PS5ToastKind::Unlock, std::to_string(cheevo->points) + " pts - " + title, mode==0 && cheevo->description ? cheevo->description : "", badge_path, badge_url);')
once('PS5Toast(PS5ToastKind::Mastery, title, message, s_game_icon, s_game_icon_url);',
     '''PS5Toast(PS5ToastKind::Mastery, std::string("Set complete - ") + s_game_title,
            std::to_string(s_game_summary.num_unlocked_achievements) + " achievements, " +
            std::to_string(s_game_summary.points_unlocked) + " pts", s_game_icon, s_game_icon_url);''')
vm = (root / "pcsx2/VMManager.cpp").read_text()
for check in ("ClampSpeed(EmuConfig.EmulationSpeed.SlomoScalar);", "EmuConfig.EnableCheats = false;",
              "ClampSpeed(EmuConfig.EmulationSpeed.NominalScalar);"):
    assert check in vm, check
(root / "pcsx2/Achievements.cpp").write_text(runtime.replace(anchor, anchor +
    "\n\t\t\t\tif (entry.unlocked) entry.unlocked_at = achievement->unlock_time;\n\t\t\t\telse { entry.measured = achievement->measured_progress; entry.percent = achievement->measured_percent; }"))
