# Test 54 • PS5SX2-NASBridge

Test 54 adds the 4K dashboard background. The launch splash and embedded PS5SX2 startup text are unchanged. Upgrade first and check the tile before launching.

Close PS5SX2 and keep an independent copy of /data/homebrew/PPSA99203 and /data/PCSX2. Run Install-NASBridge-54.elf once. Check the last line of /data/NASBridge-install-54.txt for a new install entry with code [0]. Logging requires a writable /data directory. Errors are also printed to standard output.

- Upgrade on a working console by leaving PPSA99203 in place. The installer moves it intact to /data/NASBridge-backup-54 after checking the staged files. Test 53's backup remains separate. Existing Test 54 backups, retired folders and incomplete app folders block installation.
- A fresh app install runs when PPSA99203 is absent. There is no rollback backup in this case. Use an empty test setup for a fresh dashboard branding check. This package supplies only the app folder. You still need your compatible launcher and existing emulator resources, BIOS and data.
- After an upgrade, close the app and run Restore-Previous-54.elf to return to the prior app. It moves Test 54 to /data/NASBridge-retired-54. If interrupted with no active app and a valid Test 54 backup, run restore. Neither tool modifies /data/PCSX2. App rollback does not rewind settings or game progress.
- The included folder is for manual use with a separate backup. Do not merge folders or run the installer after a manual copy.

The app uses the original PPSA99203 entry. An existing dashboard entry may still display old artwork. The installer does not edit dashboard databases. Check the displayed name, icon and background separately from the in-app branding. The exact Test 50 executable still reports nasbridge-smb-50. RetroAchievements Casual only.

[Emulator source and build workflow](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/tree/772cfdb9695ae108954fb6cfdc773b899339edfb). [Runtime](https://github.com/mihawk-99/PS5_Vulkan/tree/3f3ee69) by BlackBearReloaded and Mihawk-99, GPL-3.0-or-later.
