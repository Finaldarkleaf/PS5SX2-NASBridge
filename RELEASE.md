# PS5SX2-NASBridge v1.0.1

## Changes since v1.0.0

- The installer adds missing shaders, GameIndex.yaml, gs.ini and live.ini while keeping existing files.
- Fresh installs and upgrades set the PCSX2 data directories the installer prepares to `0777`. This lets the app save settings, create memory cards and write save states when the installer runs under another user.
- Installation and restore notifications report results. Check `/data/PCSX2/NASBridge/logs/install.txt` for details.
- Each upgrade keeps one previous app in `/data/PCSX2/NASBridge/backup`. Older backup folders outside this location are left alone.
- The shelf and Quick Settings show the installed version.

## Installation and limitations

Close the app and back up `/data/PCSX2` and `/data/homebrew/PPSA99203`. Run **PS5SX2-NASBridge.elf** once. The shared app ID replaces PS5SX2. The full ZIP includes **Restore-Previous.elf** for rolling back the app after an upgrade. Keep separate backups of saves and settings.

Use a trusted console. Directory write access allows other local users to remove or replace files even when file permissions restrict reading. The installer leaves existing file permissions unchanged.

Bring your own BIOS, games and compatible helper. RetroAchievements supports Casual mode only.

[Setup and controls](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/blob/main/README.md) · [Installation and rollback](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/blob/main/pack/INSTALL.md)
