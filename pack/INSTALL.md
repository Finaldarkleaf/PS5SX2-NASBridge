# PS5SX2-NASBridge Test 51

Use an existing working PS5SX2 data setup. Back up /data/PCSX2 before testing. Check that /data/homebrew/PPSA99517 is unused. Leave PPSA99203 intact.

Choose one method. Run PS5SX2-NASBridge.elf once in a compatible homebrew environment, or copy the entire PPSA99517 folder into /data/homebrew. The installer only stages and verifies files. It refuses an existing target. A compatible launcher is required. Discovery and launch under this test ID still need console verification.

First launch seeds /data/PCSX2/NASBridge with gs.ini and regular per-game .ini files up to 1 MiB. Existing destination files are preserved. Other data including saves, memory cards, network configuration and account data remain shared. RetroAchievements is Casual only.

Runtime source https://github.com/mihawk-99/PS5_Vulkan/tree/3f3ee69 (BlackBearReloaded and Mihawk-99, GPL-3.0-or-later). Build sources and workflow https://github.com/Finaldarkleaf/PS5SX2-NASBridge
