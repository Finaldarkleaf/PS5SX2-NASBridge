# Test 52 • PS5SX2-NASBridge

Close PS5SX2. Keep a separate copy of /data/homebrew/PPSA99203 and /data/PCSX2 before console testing. This test requires an existing working PPSA99203. Run Install-NASBridge-52.elf once. It verifies the staged files, moves the entire previous app to /data/NASBridge-backup-52 and puts Test 52 in its place. Keep the backup intact. Both apps use the same dashboard entry. Test 51 under PPSA99517 is separate.

To undo, close the app and run Restore-Previous-52.elf. It moves Test 52 to /data/NASBridge-retired-52 and returns the previous folder. Existing backups and retired folders block another install. If interrupted with the app absent and backup present, run restore. The installer and restore tool never change /data/PCSX2. App rollback does not rewind saves or settings.

The included folder is for inspection or manual installation. Manual installation requires a separate backup and manual restoration. Do not merge folders. The executable is the exact Test 50 build and still identifies itself as such. RetroAchievements Casual only. Dashboard refresh and launch require console testing.

[Emulator source and build workflow](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/tree/772cfdb9695ae108954fb6cfdc773b899339edfb). [Runtime](https://github.com/mihawk-99/PS5_Vulkan/tree/3f3ee69) by BlackBearReloaded and Mihawk-99, GPL-3.0-or-later.
