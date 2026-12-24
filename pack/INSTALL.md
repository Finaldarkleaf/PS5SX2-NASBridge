# Installing PS5SX2-NASBridge

**This fork replaces PS5SX2 under the same application ID, `PPSA99203`.** Close the app first. Back up `/data/homebrew/PPSA99203` if present and keep a separate copy of `/data/PCSX2`. The v1.0.4 ELF creates missing directories under `/data/PCSX2` on fresh installs and upgrades. It sets `/data/PCSX2` and all emulator data directories it prepares to 0777 on new installs and upgrades. Other local users with access can add, remove or replace entries there, including private files even when their contents cannot be read. Use only on a trusted device. Backup contents and arbitrary nested folders are excluded. Keep independent backups. Existing files and credential permissions are unchanged. Restoring the previous app leaves these directory permissions in place. Manual app copies do not run this step.

Before first launch, supply your own BIOS in `bios/` and a compatible helper setup. The ELF installs missing GameIndex.yaml, 11 shaders, gs.ini and live.ini from vk-285-139. Existing files take precedence. Manual installs should copy only missing files from PCSX2/. Rollback leaves newly added data files in place. Use `games/` for local images or configure your NAS separately. Empty directories alone cannot run games. The installer also prepares cheats, flags, patches, settings, covers, logs, overlays, textures, memory cards and save states.

If the log shows code 9, check the named path for a file, symbolic link or permission problem. The app stays in place. Empty folders already created remain available on retry.


## ELF installation

1. Extract the download on your computer. Use a compatible PS5 homebrew environment with helper support.
2. Run **`PS5SX2-NASBridge.elf`** once. Leave an existing installation in place for an upgrade.
3. Look for a new `install [0]` entry at the end of `/data/PCSX2/NASBridge/logs/install.txt`. The installer also prints its result if the log cannot be written.
4. Open the PS5SX2 dashboard entry. Existing entries may retain earlier artwork. Check the NASBridge name in the game library before considering a reinstall.

The installer verifies the staged files before moving an existing app to `/data/PCSX2/NASBridge/backup`. If the app is absent, a valid existing backup stays in place for rollback. A fresh install creates no rollback copy. Each upgrade keeps one previous app. The installer removes the older recognized copy after activation. Unknown files or links stop rotation. Preserve and move any unrecognized backup before retrying. Older versioned folders in /data remain untouched. If interrupted, preserve both backup and .swap for recovery. Code 10 means installation succeeded but cleanup needs attention.

## Restore after an ELF upgrade

Close the app and run **`Restore-Previous.elf`** once. It moves v1.0.4 to `/data/PCSX2/NASBridge/backup` and restores the previous application. If an interrupted upgrade left no active app and a valid previous app backup exists, the same tool can restore it. Check for `restore [0]` in the log.

Rollback affects the app only. It does not restore saves or settings. A fresh installation has no previous app to restore.

## Manual installation

Choose this method instead of the ELF. Move any existing app folder to a safe backup location first. Copy the entire supplied `PPSA99203` directory to `/data/homebrew/`, including hidden files. Preserve executable permissions on `eboot.bin` and `sce_module/libc.prx` (0755). Avoid merging old and new files. To undo a manual installation, move the new folder aside and put your saved folder back in its original location.

## Package contents

The archive includes the installer, restore tool, application folder, sample SMB configuration, documentation, licence and SHA-256 checksums. From the extracted directory, use `sha256sum -c SHA256SUMS` on systems with GNU coreutils.
