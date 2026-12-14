<p align="center"><img src="https://raw.githubusercontent.com/Finaldarkleaf/PS5SX2-NASBridge/main/pack/icon0.png" width="132" alt="NASBridge silver N"></p>

# PS5SX2-NASBridge

Play PS2 games on PS5 directly from an SMB share on your NAS. Browse local and network games together, resume a session from the shelf, and track RetroAchievements while you play.

**v1.0.0 · RetroAchievements Casual only**

[Full ZIP](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/releases/download/v1.0.0/PS5SX2-NASBridge-v1.0.0.zip) · [Installer ELF](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/releases/download/v1.0.0/PS5SX2-NASBridge.elf) · [Release notes](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/releases/tag/v1.0.0) · [Installation and rollback](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/blob/v1.0.0/pack/INSTALL.md) · [SMB configuration](#connect-your-nas) · [Controls](#controls)

> **Already using PS5SX2?** NASBridge shares its application ID, `PPSA99203`. Installing the fork replaces the existing app. Leave it installed for an automatic backup during the upgrade.

## Quick start

You need a compatible PS5 homebrew setup with PS5SX2 helper support, the emulator resources in `/data/PCSX2`, your own PS2 BIOS and your game images. The download contains the app and installation tools. Supply the other components separately.

1. Download and extract [PS5SX2-NASBridge-v1.0.0.zip](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/releases/download/v1.0.0/PS5SX2-NASBridge-v1.0.0.zip). The standalone [PS5SX2-NASBridge.elf](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/releases/download/v1.0.0/PS5SX2-NASBridge.elf) also works if you only need the installer.
2. Close PS5SX2. Keep a copy of `/data/PCSX2` and any existing `/data/homebrew/PPSA99203` folder.
3. Run **`PS5SX2-NASBridge.elf`** once. Look for a new `install [0]` entry in `/data/NASBridge-install-rc1.txt`.
4. Open the app from the dashboard. For NAS games, configure your share below and restart the app.

The archive also contains a manual installation folder. Use one installation method. See the [installation guide](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/blob/v1.0.0/pack/INSTALL.md) for manual setup or restoring a previous installation with `Restore-Previous.elf`.

## Connect your NAS

Give a dedicated NAS account read-only access to the game folder. For example, if your share is called **Games** and your discs are inside **PS2**, create a plain text file named `ps5sx2-smb.ini` with these settings.

```ini
server=192.168.1.50
share=Games
folder=PS2
username=ps5reader
password=REPLACE_LOCALLY
version=auto
```

Replace the example values locally. Copy the file to `/data/ps5sx2-smb.ini` on your PS5 and restart NASBridge. The password is stored in plain text. Keep the file out of screenshots, issue reports and commits.

The [included guest example](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/blob/main/ps5sx2-smb.ini) is for a NAS that already allows read-only guest access on a trusted local network. For a named account, use the example above and omit `guest=true`.

**If games are missing**, check that the share name and subfolder are separate and that the account can read both. During gameplay, open Quick Settings and select **NASBridge** to see the SMB session, cache usage, reads and failures. Press Cross to refresh or Square to save diagnostics.

## Controls

| Where | Button | Action |
| --- | --- | --- |
| Game shelf | Cross / Triangle | Play / search |
| Game shelf | Touchpad / R3 | Switch shelf and grid views / open game information |
| Game shelf | Options | Add or remove a favourite |
| Game shelf | L1 + Square | Manage RetroAchievements sign-in |
| In a game | L2 + Down | Open Quick Settings by default |
| Quick Settings | L1 / R1 | Switch tabs |
| Achievements | Square / L3 / R3 | Filter / sort / pin or unpin |
| Quick Settings | Circle | Resume gameplay |

## While you play

- **Library and saves.** Browse favourites, artwork and playtime. Resume from the shelf or manage save states and timed auto-saves in Quick Settings.
- **Achievements.** Sign in from the shelf and pin up to three goals per game. Pins persist across restarts. Adjust size, position, opacity and auto-dim under Gameplay. Hardcore mode is unavailable.
- **Cheats.** Browse cheats for the current game, filter enabled entries or disable them all. Relaunch the game when prompted.
- **Settings.** Change display options per game and tracker preferences across games. Settings backups are separate from game saves.

## Compatibility and support

Console checks included Tekken 5 and Soulcalibur II over SMB. Performance and compatibility vary by game and setup. The startup notification may still say PS5SX2 and the shelf shows the underlying emulator build identifier. The v1.0.0 binaries are identical to RC1. Existing RC1 users can keep their installation. The installer retains the RC1 marker and backup paths for rollback compatibility.

[Report an issue](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/issues) with the package version, game serial, image format, local or SMB source, and steps to reproduce. Remove private paths and credentials. Never attach `achievements-secrets.ini` or your live SMB configuration.

## Credits and source

PS5SX2-NASBridge is an independent fork of [Swordpdf’s PS5SX2](https://github.com/Swordpdf/PS5SX2), based on [PCSX2](https://github.com/PCSX2/pcsx2). Thanks to the upstream developers, [Mihawk-99](https://github.com/mihawk-99/PS5_Vulkan) for PS5 Vulkan, BlackBearReloaded and Mihawk-99 for the runtime, and the [RetroAchievements](https://retroachievements.org/) community.

[GPL-3.0-or-later and upstream credits](https://github.com/Swordpdf/PS5SX2/blob/fbc5c7ab35fff570484fb0fa3ae3b2610742da27/ps5/README.md#licence-and-credits) · [Emulator build sources](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/tree/772cfdb9695ae108954fb6cfdc773b899339edfb) · [Runtime source](https://github.com/mihawk-99/PS5_Vulkan/tree/3f3ee69) · [Packaging workflow](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/blob/main/.github/workflows/smb-link.yml)
