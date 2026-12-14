# Installing PS5SX2-NASBridge

**This fork replaces PS5SX2 under the same application ID, `PPSA99203`.** Close the app first. Back up `/data/homebrew/PPSA99203` if present and keep a separate copy of `/data/PCSX2`. The installer handles the application only. It does not install BIOS files, games, helper software or the emulator data directory.

The v1.0.0 installer and restore tool retain the RC1 filenames for backups and logs. If you already installed RC1, no upgrade is needed.

## ELF installation

1. Extract the download on your computer. Use a compatible PS5 homebrew environment and your existing PS5SX2 resources.
2. Run **`PS5SX2-NASBridge.elf`** once. Leave an existing installation in place for an upgrade.
3. Look for a new `install [0]` entry at the end of `/data/NASBridge-install-rc1.txt`. The installer also prints its result if the log cannot be written.
4. Open the PS5SX2 dashboard entry. Existing entries may retain earlier artwork. Check the NASBridge name in the game library before considering a reinstall.

The installer verifies the staged files before moving an existing app to `/data/NASBridge-backup-rc1`. A fresh install creates no rollback copy. An existing v1.0.0 backup, retired directory, incomplete app or staging directory can block installation. Check the log and preserve those folders until you know which copy you need.

## Restore after an ELF upgrade

Close the app and run **`Restore-Previous.elf`** once. It moves v1.0.0 to `/data/NASBridge-retired-rc1` and restores the previous application. If an interrupted upgrade left no active app and a valid v1.0.0 backup exists, the same tool can restore it. Check for `restore [0]` in the log.

Rollback affects the app only. It does not restore saves or settings. A fresh installation has no previous app to restore.

## Manual installation

Choose this method instead of the ELF. Move any existing app folder to a safe backup location first. Copy the entire supplied `PPSA99203` directory to `/data/homebrew/`, including hidden files. Preserve executable permissions on `eboot.bin` and `sce_module/libc.prx` (0755). Avoid merging old and new files. To undo a manual installation, move the new folder aside and put your saved folder back in its original location.

## Package contents

The archive includes the installer, restore tool, application folder, sample SMB configuration, documentation, licence and SHA-256 checksums. From the extracted directory, use `sha256sum -c SHA256SUMS` on systems with GNU coreutils.
