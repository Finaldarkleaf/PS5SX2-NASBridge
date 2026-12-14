# PS5SX2-NASBridge

[Test 54 fresh install, upgrade and restore instructions](pack/INSTALL.md) · Reuses the Test 50 executable. Test 53 launched on console. Test 54 adds dashboard artwork pending console validation.

Baseline 1 reached the shelf and gameplay on PS5. SMB Test 7 adds direct, read-only network reads to the same RADV build. The console tester confirmed that Test 7 listed games and played over SMB with working sound, loading and graphics. The console tester confirmed faster shelf browsing in Test 11. Test 13 worked well on console. Test 14 gameplay was confirmed on console. Test 15 worked on console. Test 16 screenshots confirm the pause menu and save preview on console. NFS regression checks remain open.

## Test 50 — Settings protection

Close the app and replace only eboot.bin for this upgrade. Keep /data/PCSX2 and the NAS configuration in place. No save migration is required. Test 49 streaming and input behavior are retained.

Settings backup v1 checks gs.ini at startup, each game INI when opened, and global tracker preferences when loaded. Existing valid settings get adjacent .nb-v1 snapshots with a checksum and a previous generation (.prev) on changes. Keep these files private like the original settings. Clearly damaged files such as binary or truncated input are copied to .nb-damaged before recovery from a verified snapshot. Missing files stay missing. The checks cannot catch every invalid option or syntactically plausible edit.

In Quick Settings → Gameplay, select Settings backup v1 and press Cross to check current files. Reset display options clears only the resolution multiplier and FPS overlay settings for the chosen scope. Reset tracker options restores global tracker and pop-up defaults. Both require Cross twice. Relaunch after display reset or recovery.

Snapshots cover settings only. Keep separate backups of memory cards, save states, game data, NAS profiles and account files. These and library history, favourites and pinned goals are outside the reset.

## Test 49 — Test 47 gameplay baseline

Restores Test 47 streaming and recovery behavior after reports of higher latency and missed inputs in Test 48. The cause is unconfirmed. Compare identical scenes and controller settings on console. Test 47 features and Casual-only achievements remain enabled.

## Test 47 — Casual achievement summaries

RetroAchievements runs in **Casual mode only**. Hardcore is disabled. The shelf shows the last known percentage on covers after playing signed in. R3 Game Information shows counts, points and the most recent dated unlock. These are local snapshots grouped by account and disc serial, so progress earned elsewhere may be stale until you play again. Local nb-ra-*.txt files contain totals and the latest title. They do not store credentials.

In Gameplay, choose Full, Compact or Off for the native RA unlock pop-up. The main notification setting still applies. Sound and pinned highlights are separate. Optional auto-hide hides pins after 30, 60 or 120 seconds without progress. Progress changes and resuming from Quick Settings show them again. Defaults preserve Test 46 behavior.

## Test 46 — Tracker controls

In Achievements, cycle Square to Pinned. R3 removes one goal. Press Cross twice to clear this game's pins. Other filters retain Cross to refresh. Gameplay adds Show tracker, Compact tracker (badges and titles), and optional auto-dimming to half opacity after a minute of unchanged progress. Resume or a progress update restores brightness. A completed pin briefly highlights in green and slides before leaving the tracker. Existing pins and layout preferences carry over.

## Test 45 — Three achievement trackers

Use L2 + Down → Achievements. R3 toggles a locked goal, up to three per game. Pins are stored locally by RetroAchievements game ID, shared by accounts on this console. Unlocked goals leave the tracker automatically. Cards use grayscale badges when available and show the objective when no measured progress is supplied.

Scroll below Timed auto-save on Gameplay for tracker position, size, background opacity and progress bars. These preferences apply across games independently of the FPS box. The default is bottom left at 100% scale with 88% background opacity. Pins and preferences use /data/PCSX2/nb-tracker-*.txt. Casual only. Console validation pending.

## Test 44 — Gameplay tracker fix

Test 43 showed the pin in the pause menu but missed gameplay frames. Test 44 prepares the text on R3 and draws it on the normal and generated gameplay paths, including when FPS is hidden. The panel is at the bottom opposite the configured FPS side. Press Circle to resume. R3 on the same row clears the pin. Console verification pending.

## Test 43 — Track a locked achievement

Open L2 + Down → Achievements. Click L3 to cycle through default order, highest points first and A–Z. Square changes the filter. Recently unlocked keeps its chronological order. Left and Right still page through the list.

Click R3 on a locked entry to pin it for this session. Circle resumes with the tracker opposite the configured FPS corner. Click R3 again on that entry to clear it, or pin another to replace it. The tracker checks once per second, shows measured progress where supplied and otherwise displays a short preview of the goal. It clears on unlock or game change. Locked badges appear in grayscale when available.

RetroAchievements remains Casual only. Console checks pending for the tracker, native unlock alert and performance.

## Test 42 — Recent unlocks and native notifications

In L2 + Down → Achievements, Square cycles All, Locked, Unlocked and Recently unlocked. Recent shows unlocked entries newest first, with undated entries last. Times use the PS5 clock format and time zone, falling back to labeled UTC. Cross refreshes the list without replaying notifications.

With notifications enabled, new unlocks use the native badge notification with points before the title. The game completion event shows set totals. PS5 notification preferences still apply.

RetroAchievements stays Casual only. The pause menu shows session status. Additional checks cover deferred state restores, auto-resume, patches and selected settings if Hardcore ever becomes active. These are partial safeguards only.

## Test 41 — Pause menu testing

Open with L2 + Down. Achievements shows whole-set progress to two decimal places and the selected unlock time in UTC when supplied. Square cycles the filters. Cross refreshes the set.

In Cheats, Square cycles All, Enabled and Disabled. Left and Right move nine rows. Cross changes a selection. Confirm when prompted and relaunch to apply. The final Disable all cheats action applies to the entire game, including hidden rows. Press Cross twice to confirm.

The previous console test confirmed cheats in Soulcalibur II. Test 41 needs console verification. RetroAchievements remains Casual only. The new pause-menu guards for enabling cheats and loading manual states are partial preparation for Hardcore.

## Test 39 — Achievement progress and cheat controls

[Download Test 39](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49198571569/artifacts/16711078565). Close the app and replace only /data/homebrew/PPSA99203/eboot.bin.

In Quick Settings press Triangle from the first page. Square cycles All, Locked and Unlocked. Totals cover the full set. The unknown emulator warning appears separately. Pause on an entry to request its badge. The cover stays visible if the badge is unavailable.

R1 opens Cheats. Green dots show enabled groups. Cross again confirms enabling a cheat with RetroAchievements active or disabling all groups for this game. Relaunch to apply. Console verification pending.

## Test 38 — In-game achievements and cheats

[Download Test 38](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49197081933/artifacts/16711360658). Close the app and replace only /data/homebrew/PPSA99203/eboot.bin. The separate ELF inspection artifact is experimental. Return to shelf still depends on /app0/eboot.bin.

Use L1 + Square on the shelf for account management. Test 37 was confirmed on PS5 with Soulcalibur II, an online unlock and persistent sign-in.

Open Quick Settings with L2 + Down by default. On the first page press Triangle for the active achievement set, Left/Right to page and Cross to refresh. R1 from Achievements opens Cheats. Cross toggles an installed named per-game cheat. Relaunch the game to apply changes. Triangle returns to the first page from either view. Console verification pending.

## Test 37 — RetroAchievements access denied

[Download Test 37](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49191225865/artifacts/16708297229). Close the app and replace only eboot.bin. If the original account file denies access, NASBridge uses a separate private nasbridge-ra-private.ini in the same directory. The original takes priority if readable again. Keep both files private. Signing out affects only the active file.

Simulated access denial, sign-in, reload and logout passed. Live console login still needs verification.

## Test 36 — RetroAchievements account file lookup

[Download Test 36](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49190268390/artifacts/16707767955). Close the app and replace only the installed eboot.bin. Keep the existing achievements-secrets.ini private.

Test 36 uses open and fstat to check the account file after Test 35 reported a lookup failure on PS5. The host tests include symlink rejection and simulated sign-in. Live console sign-in remains unverified.

## Test 35 — RetroAchievements storage checks

[Download Test 35](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49160939721/artifacts/16695788227). Replace only the installed eboot.bin while the app is closed. Keep achievements-secrets.ini private.

Account startup skips redundant permission changes on private files, accepts empty private files and reports lookup, permissions and read failures separately. The simulated login and persistence tests passed. Live PS5 sign-in remains unverified.

## Test 34 — RetroAchievements access and Quick Settings

[Download Test 34](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49159727834/artifacts/16694189931). Close the app and replace only `/data/homebrew/PPSA99203/eboot.bin`.

Highlight a game and press R3, then L1 to open the RetroAchievements account panel. L1 + Square still works on the shelf. On each field use Cross for the console keyboard or R1 for the built-in keyboard. Use your account username and password. Select Sign in. Live login still needs console verification.

Long settings lists scroll by row. In Quick Settings on the NASBridge page, Square writes performance and read counters to `/data/PCSX2/nasbridge-diagnostics.txt`. This excludes paths, server addresses and credentials. Test 33 remains the console-tested fallback.

## Test 33 — Investigating automatic save replacement on PS5

[Download Test 33](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49155743530/artifacts/16693896134). Test 32 crashed on console after confirming Replace. The root cause is unconfirmed. Test 33 removes the pre-save statfs call, keeps backup selection local to each write, refuses to overwrite unreadable automatic saves and logs individual stages to `/data/PCSX2/nasbridge-autosave.log`. Free space is no longer checked in advance.

Host checks passed with six synthetic 47 MiB states and simulated write failures. PS5 confirmation pending. Back up important states externally first. Leave timed saves off and test with a disposable save. If a crash recurs, copy the log before relaunching.

## Test 32 — Automatic save protection

[Download Test 32](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49154208163/artifacts/16693440955). Close the app and replace only `/data/homebrew/PPSA99203/eboot.bin`. Console verification pending.

- Each disc can have three previous automatic states (.bak, .bak2, .bak3). The oldest copy rotates out. Existing single backups remain readable. New backups retain available previews.
- From the shelf resume prompt, L1 opens backups. Left/Right browses, Cross loads, and R1 then Cross deletes the selected backup. Circle cancels. With auto-resume enabled use R3 then Triangle to reach the prompt.
- Quick Settings → Gameplay → Timed auto-save defaults off. Choose 5, 10, 15 or 30 minutes. A save may briefly interrupt play. Timed saves use the same rotation as Save on return. A failure suspends timed saves for the current run.
- Free-space preflight runs when filesystem statistics are available. Staged writes and structural checks reject malformed or truncated automatic saves. This does not detect every payload error or guarantee recovery after power loss. Keep independent copies of important saves.

## Test 31 — SMB profiles and diagnostics

[Download Test 31](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49148748828/artifacts/16691460068). Close the app and replace only `/data/homebrew/PPSA99203/eboot.bin`. Tester reported success on PS5.

Under All games → Settings → Folders → SMB share, Left/Right browses four profiles. Cross edits a guest address. Triangle tests the displayed profile in an independent read-only session. R3 selects it for the next restart. One profile mounts at a time. Test a second profile without pressing R3 to keep the first selected.

Profile 1 uses `/data/ps5sx2-smb.ini`. Profiles 2–4 append `.2`, `.3` or `.4` to that filename. The selection is stored in `/data/ps5sx2-smb.ini.active`. Configure authenticated profiles via INI only.

The test samples 2 MiB from a top-level ISO or CHD and reports first-read time and throughput. Server caches can influence results. Subfolder-only shares can report connection status without speed. Quick Settings → NASBridge shows read and cache statistics. Fast transport failures during gameplay can trigger one additional reconnect attempt. Prolonged outages can still interrupt the game.

Dashboard storage totals use decimal TB above 1 TB.

## Test 30 — Library dashboard and search

[Download the signed Test 30 build](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49145446209/artifacts/16688798542). Close the app and replace only `/data/homebrew/PPSA99203/eboot.bin`. Dashboard and Discover screens confirmed on PS5. Other firmware versions are unverified.

- R3 → Square opens Library. L1 opens Dashboard with library totals, favourites, played and unplayed counts and up to five most-played entries. Cross opens Most played. Counts include separate versions and exclude hidden entries unless shown.
- From Library use R1 → Discover → Region for this title. A specific region enables grouping and takes priority over the global preference when available.
- Triangle searches the current shelf by title, filename, serial and available developer/publisher metadata. Try `serial:SLUS-21059`, `title:Tekken`, `dev:Namco` or `pub:Namco`. Metadata is optional in `/data/PCSX2/nasbridge-metadata.tsv`.
- Recently played shows PS5-local dates when recorded. R3 shows launch counts and average active time per launch starting with Test 30. Prior playtime stays in totals.

## Test 29 — Shelf save browser and PS5 local time

[Download the signed Test 29 build](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49140060771/artifacts/16687237572). Close the app and replace only `/data/homebrew/PPSA99203/eboot.bin`. Manual slot loading confirmed by the PS5 tester.

- Open the resume dialog with Cross, or R3 then Triangle when auto-resume is enabled. Triangle in the dialog browses occupied manual slots. Use the D-pad to select, Cross to load and Circle to return. The selected path must match the running disc and slot.
- L1 previews the backup before Cross loads it. Screenshots are carried forward when an automatic save with a preview is replaced. Older backups may show cover art. The backup timestamp records when the backup copy was created.
- Save dates follow PS5 time zone and 12/24-hour preferences with a labelled UTC fallback. Last played records launch time starting with Test 29. Previously recorded playtime and favourites remain available.
- Continue Playing distinguishes backup-only games and displays playtime and available last-played dates.

## Test 28 — Continue Playing and recovery

[Download the signed Test 28 build](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49134648717/artifacts/16684791795). Close the app and replace only `/data/homebrew/PPSA99203/eboot.bin`. The tester reported success on PS5.

- From All games, tap L2 for Continue Playing. It includes automatic saves and backups, matched by serial. The running disc CRC is checked on load.
- Open the resume prompt with Cross or use R3 then Triangle if auto-resume is enabled. Save times use Oslo time (CET/CEST).
- L1 loads the previous backup directly when available. The preview shows the current automatic state. Returning to the shelf with Save on return enabled can rotate the backup again.
- R1 opens deletion confirmation for the displayed primary file. Cross deletes it and its preview. Circle cancels. Manual slots and the backup are retained, so the game can remain in Continue Playing.

## Test 27 — Resume previews and backups

[Download the signed Test 27 executable](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49128140233/artifacts/16682595289). Close the app and replace only `/data/homebrew/PPSA99203/eboot.bin`. Tekken 5 preview and automatic resume confirmed on PS5 by the tester. The tester confirmed Test 26 resumed Tekken 5 in gameplay.

- Create a new automatic save for a screenshot. Earlier saves fall back to the cover. The prompt shows the file time in UTC. Resume badges match by serial, and the loader checks the disc CRC at startup.
- Quick Settings → Gameplay → Auto-resume (all games) defaults off. When enabled, Cross skips the prompt for games with an automatic save. Press R3 then Triangle on the shelf to see launch choices.
- Each successful replacement keeps the previous valid automatic state alongside the primary as `.nb-auto.p2s.bak`. To recover, close the app, copy both files somewhere safe, then copy the backup over the matching `.nb-auto.p2s` file. Allow room for a temporary state and backup during saves.
- Routine launch and resume success messages are silent. Failure notifications and diagnostic logs remain available.

## Test 26 — VU1 restore order

[Download Test 26](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49126703687/artifacts/16681158305) · [Build and checks](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49126703687) · [Samba tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49126703699)

Replace only `/data/homebrew/PPSA99203/eboot.bin`. SHA-256 is `1821c876ffb79d320e129294183cf1c87a07062941e9abf2051b8044870e7100`.

Test 25 reported a successful auto-save load but froze shortly afterwards. Test 26 queues VU1 updates after extracting the saved memory and microcode, waits for the worker to finish, and checks both buffers against the state file. It also restores the saved VU cycle history. The host test simulates deferred writes. Console validation remains open.

Use Cross to retry the same automatic save. If it freezes, close the app directly and copy `/data/PCSX2/nasbridge-resume.log` before retrying. Square twice on Back to shelf exits without overwriting the previous automatic save.

## Test 25 — Verify automatic saves in Quick Settings

[Download Test 25](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49123507059/artifacts/16679842851) · [Build and checks](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49123507059) · [Samba tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49123507065)

Replace only `/data/homebrew/PPSA99203/eboot.bin`. SHA-256 is `aeb3ce1ad91c8c303b635c64d2ea6b9cd8b69d2d324f8e898f46bce1b8513be0`.

Select Square for a fresh start. During gameplay open Quick Settings and select Create auto-save now. This works independently of Save on return. It checks the saved header and file size, leaving manual slots alone. Select Back to shelf from the same pause to reuse that save. Resume checks both the top-level PCSX2 folder and savestates for an exact automatic filename when loading. If missing, collect `/data/PCSX2/nasbridge-autosave.log`. A freeze during loading still needs `/data/PCSX2/nasbridge-resume.log`. Hardware verification is pending.

## Test 24 — Explicit resume source

[Download Test 24](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49122160714/artifacts/16679377232) · [Build and checks](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49122160714) · [Samba tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49122160511)

Replace only `/data/homebrew/PPSA99203/eboot.bin`. SHA-256 is `6e4aa2cc92786e3c5c99195ef717f6b902bb30d6b05dc34b600d4dffcd808fb6`.

The Test 23 console log showed a manual slot 1 restore. Test 24 separates Cross (automatic save) and Triangle (newest manual slot). Square starts fresh. Continue playing uses the automatic save only. The prompt checks the serial, then the emulator checks the precise disc CRC before loading. Missing matches start normally without switching save types.

The freeze after restore remains under investigation. If it happens, collect `/data/PCSX2/nasbridge-resume.log` before another attempt. To leave without replacing an automatic save, press Square twice on Back to shelf.

## Test 23 — Resume freeze investigation

[Download Test 23](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49120700516/artifacts/16679505058) · [Build and checks](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49120700516) · [Samba tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49120700467)

Test 22 froze at the Namco logo on Tekken 5. Test 23 tries the CPU input polling point used by the emulator's load shortcut, skipping the extra pause. The hardware result is pending. Keep the original state and replace only `/data/homebrew/PPSA99203/eboot.bin`. SHA-256 is `fbf251c72723a34ab17cf4c94c15f2e155f15e13e0a7d80f3fdbcd74278bc3e4`.

Select Resume once. If it freezes, close the app directly and collect `/data/PCSX2/nasbridge-resume.log` before another Resume attempt replaces the log. Square at the launch prompt starts fresh. To exit without replacing the automatic save, highlight Back to shelf and press Square twice.

## Test 22 — Deferred resume

[Download Test 22](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49119644965/artifacts/16678751715) · [Build and checks](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49119644965) · [Samba tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49119644941)

Close the app and replace only `/data/homebrew/PPSA99203/eboot.bin`. Keep your saves and settings. Extracted SHA-256 is `0d4b23d883a0ce124153ff4f5a7ea0d7ab4acb3906406aa603e03d3b3c4bf7c3`.

Test 21 had a reported black screen on Resume. Test 22 waits until the game executable is running, pauses the VM and attempts one load outside the execution loop. A brief normal startup is expected. Select Cross to resume or Square to start fresh at the shelf prompt. To preserve your current auto-save, highlight Back to shelf in Quick Settings and press Square twice. Cross twice can replace your auto-save.

Automated tests cover startup gating, timeout, cancellation and save handling. PS5 rendering after restore still needs confirmation.

## Test 21 — Resume lookup and SMB performance comparison

[Download Test 21](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49111706435/artifacts/16674798239) · [Build and checks](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49111706435) · [Samba tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49111706363)

Close the app and replace only `/data/homebrew/PPSA99203/eboot.bin`. Keep the existing save folders and settings. Extracted SHA-256 is `59bb596f99401b23f7d56ed377ddb52e2ea29c80e0f676ce4e5d655105e8bd53`.

Test 20 received reports of slower gameplay and a missing Resume prompt. Test 21 restores Test 19's SMB read code, removing per-read timing and the corresponding throughput and latency display. Cache and reconnect counters remain. Console comparison is pending.

The shelf now uses the emulator's resolved save directory, including the fallback to `/data/PCSX2`. It checks the last automatic save directly before scanning by serial. The local `nasbridge-last-auto.txt` records the image path and save filename for the prompt. The emulator still checks the actual disc serial and CRC when resuming.

Confirm Back to shelf and look for “Automatic save written”. Reopen the same disc and press Cross to resume. If saving was disabled or the disc lacked a serial or CRC, the notification explains why.

## Test 20 — Automatic saves and Gameplay settings

[Download Test 20](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49109341771/artifacts/16673569523) · [Build and tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49109341771) · [Samba tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49109341747)

Close the app, keep a backup of Test 19 and your saves, and replace only `/data/homebrew/PPSA99203/eboot.bin`. The extracted executable is 41,234,654 bytes with SHA-256 `6f647d139367f400e89e1b5b2ff109b909a91c93016a4526a5b58fbf1d30fd9b`.

- Confirming Back to shelf in Quick Settings saves to a separate `.nb-auto.p2s` file for discs with a serial and CRC. This is enabled by default. A failed save leaves the game paused. Retry or disable Save on return to leave without saving. Closing the app directly skips this step.
- Launching from the shelf prompts when a state exists for that serial. Cross resumes, Square starts fresh and Circle cancels. Resume and Library → Continue playing compare the newest matching manual slot (1–10) with the automatic save after the actual disc CRC is known. Without a match the game boots normally. Starting fresh and returning to shelf with auto-save enabled replaces the previous auto-save.
- Hold L2 + Down for two seconds and release. Press R1 four times for Gameplay. Resolution presets change internal resolution only (Performance 2×, Balanced 4×, Quality 6×). Check This game or All games before editing. You can adjust the FPS display, corner, size, graph and shortcuts. Alternative two-second menu shortcuts are L2 + Up and L1 + touchpad click.
- NASBridge shows average throughput during successful SMB reads and time per successful read alongside cache statistics.

Automated checks passed. Test 19 was reported working on console. Test 20 awaits hardware testing of auto-save, resume and gameplay controls.

## Test 19 — Discover

[Download Test 19](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49102921789/artifacts/16672065128) · [Build and library tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49102921789) · [SMB tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49102921846)

Back up Test 18, close the app and replace only `/data/homebrew/PPSA99203/eboot.bin`. The extracted executable is 41,221,822 bytes with SHA-256 `4f11d1ad81973327fd57838e798217d2cc3aae4948926c0134f26c66dd555abf`.

Open R3 → Square → R1 on the shelf. Use Up/Down to choose a row and Left/Right to change it. Circle closes the panel. Circle again on the filtered shelf clears filters.

- Region and Language narrow your current shelf. Unknown means no recognized tag. Language codes such as (En,Ja) come from game name tags or local metadata.
- Preferred region persists and enables grouping. It selects that region among matching titles when available. Other titles remain visible. Library → Versions lets you switch manually.
- Recently added lists paths first seen after your first scan, newest scan first. Renames count as additions. Keep `/data/PCSX2/nasbridge-seen.dat` to retain history.
- Random game selects another game from the current shelf without launching it.
- R3 shows additional details when supplied in optional UTF-8 `/data/PCSX2/nasbridge-metadata.tsv`. Use one game per line, with tab-separated serial, developer, publisher, genre, year and optional comma-separated language codes. Leave missing fields empty. Restart after editing. No online metadata service is required.

Region sorting was confirmed on Test 18. Test 19 passed automated checks and awaits PS5 testing.

## Test 18 — Library and Continue Playing

[Download Test 18](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49101217365/artifacts/16670494726) · [Build and library tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49101217365) · [Samba tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49101217322)

Close the app and back up the console-tested Test 17 executable. Replace only `/data/homebrew/PPSA99203/eboot.bin`. Keep your configuration, index, library, artwork and saves. The extracted executable is 41,181,758 bytes with SHA-256 `22b42ce48b73b0c8f51b03760aa2ad0e41688d070463ba523fdd48882da9c89b`.

On the shelf press R3, then Square for Library. On an empty shelf R3 opens Library directly. Use Up/Down to navigate, Left/Right to change values, Cross to select and Circle to close.

- Continue playing opens the selected disc and looks up the newest nonempty slot from 1 through 10 by disc serial and CRC. Without a match it starts normally. Regular shelf Play stays unchanged.
- Recently played opens your history with the newest game first. Recently played and Most played keep their primary order when sorting.
- Sort by title, region, size or playtime. Optional grouping combines matching titles ignoring ASCII case. Use Versions to switch discs. Check the region and serial before launching.
- New collection includes the selected game. Pick a collection with Left/Right on Membership, then Cross to add or remove the game. Open collection filters the shelf. Circle on the filtered shelf returns to All games.
- Totals count individual visible disc entries across the library before grouping and collection filters. Grid browsing queues up to eight covers from the next page.
- Collection membership, grouping and sort preferences use `/data/PCSX2/nasbridge-collections.dat`.

Host tests and Samba checks passed. Test 18 still needs PS5 validation, particularly loading a state on launch and switching disc versions.

## Test 17 — Grid and cover controls

[Download Test 17](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49099266454/artifacts/16670167027) · [Build and grid tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49099266454) · [Samba tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49099266425)

Close the app, back up Test 16, and replace only `/data/homebrew/PPSA99203/eboot.bin`. Keep your INI, library, index and saves. The extracted executable is 41,149,038 bytes with SHA-256 `b090462b2163e8f7839655b7603029164af468f872f649211748ec22a113e036`.

Click the touchpad on the shelf to switch between carousel and grid. Click L3 in grid view to cycle 6×2, 9×3 and 12×4. Layout and size persist. Up and Down move by row in the grid. L1/R1 page through games or jump between search matches.

Click R3 for game details. Cross refreshes the cover and Circle closes the panel. Put custom artwork in `/data/PCSX2/covers/` using the serial, for example `SLUS-21059.jpg` or `SLUS-21059.png`. The cover worker checks local artwork first and attempts missing downloads for visible or nearby games with serials when online downloads are enabled. Online lookup sends the game serial to the cover provider. The existing `nocoverdl` flag disables downloads.

Host tests passed with 6,303 entries. Console checks remain for grid rendering, fast paging, persistent preferences, online artwork and custom refresh.

## Test 16 — Quick Settings and save previews

[Download Test 16](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49097669370/artifacts/16668549313) · [Build and rendering tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49097669370) · [Samba tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49097669384)

Close the app, back up Test 15 and replace only `/data/homebrew/PPSA99203/eboot.bin`. Keep your INI, index, library and saves. The extracted executable is 41,140,894 bytes with SHA-256 `30a6e0547b76d2572f1eedd50386f245ef278de81f8f80773908d71138b364b4`.

Hold L2 + Down for two seconds, then release. L1/R1 change pages. Circle resumes. The translucent panel uses the shelf font, local or cached cover artwork, tracked playtime and the last gameplay FPS reading. The NASBridge page refreshes counters while paused. Restart labels indicate settings that need a game relaunch.

On Save states, select an empty slot and press Square. Quick Settings attempts to store a separate .nbpreview file beside the state. Older states and saves without previews still load. Cross twice loads a populated slot and Square twice overwrites one. Verify the preview after reopening the menu and check that gameplay resumes with audio. Host tests exercise composition and preview files. PS5 GPU capture and blending require console validation.

## Test 15 — library collections and playtime

[Download Test 15](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49095811171/artifacts/16669000495) · [Build and 6,303-game test](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49095811171) · [Samba checks](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49095811166)

Close the app, back up Test 14 and replace only `/data/homebrew/PPSA99203/eboot.bin`. Keep the INI and game index. The extracted executable is 41,138,974 bytes with SHA-256 `18eccb382fc51fdd92a84b63d754f89063afbfc5d945a6b43378845d6f50d162`.

- L2/R2 cycle All games, Favourites, Recently played, Most played, Unplayed, ISO and CHD. The active collection is remembered. Circle clears search, then returns to All games.
- Options toggles a favourite on the shelf. Cross launches. D-pad Up/Down jumps between available initials, with non-Latin and numeric initials grouped under #. Triangle searches the current collection.
- History starts with Test 15. Time counts while the emulator runs, including game menus. Quick Settings pauses the timer. Checkpoints occur every 30 seconds and when pausing or returning to the shelf. An abrupt exit can lose the latest interval.
- Back up `/data/PCSX2/nasbridge-library.dat` to retain history, favourites and collection choice. Records use image paths and distinguish SMB locations. Moving or renaming an image can start a new record.

## Test 14 — SMB seek cache

[Download Test 14](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49093655364/artifacts/16667731268) · [Build](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49093655364) · [Samba comparison](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49093655345)

Close the app, back up Test 13 and replace only `/data/homebrew/PPSA99203/eboot.bin`. Keep the INI and game index. The extracted file is 41,120,814 bytes with SHA-256 `a28af4d933434d8c0eb9dba41916d757f9cac8af206a4ccfac0796cbbe4eeed1`.

SMB keeps up to three recent regions per open file (384 KiB extra) alongside the existing sequential window. Reconnecting invalidates cached regions. Hold L2 + Down for two seconds, select NASBridge and press Cross to refresh. SMB reads from cache counts the percentage of nonempty SMB reads served entirely from memory across the session. Directory cache hits count metadata lookups separately.

In the loopback Samba comparison, 64 reads cycling between four offsets in synthetic ISO and CHD files took 64 server read calls with Test 13 and 4 with Test 14. A 2 MiB sequential read trace took 3 calls in both versions. These tests measure file access, not PS5 loading times or CHD decoding.

## Test 13 — persistent game index

[Download Test 13](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49092183636/artifacts/16667062392) · [Build and index checks](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49092183636) · [Samba tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49092183559)

Close the app, back up the current executable and replace only `/data/homebrew/PPSA99203/eboot.bin`. Keep the SMB INI and existing CHD cache. The extracted executable is 41,119,278 bytes with SHA-256 `ddf6b6fe2d3cfad920f41e05ab4e1d9a8a76131139834c4a6afd7364ba229e51`.

The first shelf scan builds `chd-serials.txt.nb13` beside the existing serial cache and can reuse legacy compressed-image serials. Subsequent launches list folders to detect additions and removals. The index matches path, file ID, size and modification time, plus the SMB location for SMB games. Images without a serial are retried. Settings and patch discovery are batched for games without individual settings files.

Compare two launches of the same library. Look for `[NASBridge] index` and the frontend scan time in the log. Check game count, Triangle search, badges, hidden titles and launching a game. The 6,303-entry host test uses simulated metadata. Console startup times remain unmeasured.

## Test 12 — SMB diagnostics and interrupted reads

[Download Test 12](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49070585835/artifacts/16658062632) · [Build](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49070585835) · [Samba tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49070719573)

Close the app and back up Test 11. Replace only `/data/homebrew/PPSA99203/eboot.bin` and keep the existing SMB INI. The extracted executable is 41,103,678 bytes with SHA-256 `41388f009e16139a9d8ca305e1e3658b62eebaebf18a89a59e71b52f19214993`.

- In All games → Settings → Folders, highlight SMB share and press Triangle. The help text shows the result of testing the saved configuration in a separate session. Restart the app to apply edited settings.
- In a game, hold L2 + Down for two seconds and use R1 to reach NASBridge. Cross refreshes the session status, reconnect attempts, resumed reads and failure counters. Mounted reflects the session state. Use the shelf test for a fresh connectivity check.
- An interrupted SMB read gets one reconnection attempt using the existing login and protocol settings. The reader checks file ID, size and modification time before retrying at the original offset. A changed image or a prolonged outage can still stop playback.
- Host tests restart Samba while two sparse test images are open, verify bytes above 4 GiB and reject an image with a changed timestamp. They cover guest and authenticated connections in both read modes.

## Test 11 — large libraries and shelf branding

[Download Test 11](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49055038050/artifacts/16651730026) · [Build and cache test](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49055038050) · [Samba checks](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49055038084)

Replace only the extracted eboot.bin with the app closed. Keep the SMB INI. The shelf header now reads PS5SX2-NASBridge and omits the social handles. Based on [swordpdf's PS5SX2](https://github.com/Swordpdf/PS5SX2).

For libraries over 100 entries, the shelf loads textures near the selection and scrolling position, retaining up to 58 game slots. Distant artwork loads on demand. A temporary case appears while the correct one loads. Test rapid L1/R1 scrolling, Triangle search jumps and returning to previous selections on console.

## Test 10 — shelf search and guest SMB settings

[Download Test 10](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49049315043/artifacts/16649075651) · [Build](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49049315043) · [Samba tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49049315135)

Close the app and back up the existing executable. Replace only `/data/homebrew/PPSA99203/eboot.bin` (41,091,918 bytes). Keep your existing SMB INI.

- Triangle on the shelf opens Search in place of the QR code. Submit a partial title, filename or disc serial to jump to the first match. L1/R1 cycle matches, Circle clears the query, and Cross plays the selected game. Left/Right returns to regular browsing. The fallback keyboard uses Cross to type, Square to delete, Options to submit and Circle to cancel.
- Under All games → Settings → Folders, SMB share appears below NFS shares. Cross edits one guest address in the form `smb://server/share/optional folder`. Changing it rewrites the guest configuration, preserving the protocol version. Restart the app to connect. Password-based configurations remain managed through `/data/ps5sx2-smb.ini`.
- Search uses the current shelf list. ASCII letters match regardless of case. Test 10 still needs console testing.

## Test 9 — paused Quick Settings

[Download the Test 9 executable](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49048223436/artifacts/16648520607) · [Build](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49048223436) · [Samba tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49048223403)

Back up the working executable. Close the app and replace only `/data/homebrew/PPSA99203/eboot.bin` with the extracted file. Keep the SMB INI unchanged. The executable is 41,069,854 bytes with SHA-256 `76d4fe56d2ebfa1a6fdf9aced281618243ecf24bfa3651ad60a10a51ffd267fe`.

Hold L2 and D-pad Down for two seconds in a game, then release both. The emulator pauses and draws its own panel. Circle resumes. L1/R1 move between pages and Up/Down select rows.

- **Game** — Cross selects an action. Restart and Back to shelf require a second Cross. Wait until memory card activity finishes before leaving. The existing L1 + R1 + touchpad shortcut still leaves immediately.
- **State slots** — Square saves, Cross loads. Confirm overwrites and loads by pressing the same button again. There are ten slots with UTC timestamps. Try an empty slot first.
- **Audio** — Left/Right change session volume in 5% steps. Triangle sets 100%.
- **NASBridge** — Cross refreshes combined network file counters. MiB read includes cached data.
- **Settings and controls** — Left/Right changes a value and Triangle resets it. Changes write immediately to the shelf settings files. Live settings apply on resume. Relaunch the game for options marked for relaunch. Use Edit settings for on the Game page to switch between this game and all games. Game overrides take precedence. Patch and cheat pages depend on available groups.

First check that gameplay and audio stop while the menu is visible, Circle resumes both, and Back to shelf retains the game list. Check that a second game launches over SMB and repeat with NFS if available.

## Test 8 — controller and shelf navigation

[Download the Test 8 executable](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49043582939/artifacts/16645873821) · [Build log](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49043582939)

Keep Test 7 for rollback. Close the emulator, replace only the executable and retain the same SMB configuration. The extracted Test 8 file is 41,044,254 bytes with SHA-256 `faff268b4342404988ac6c862416746d6c67925b93f55e3868b0b91f747221f2`.

- Hold L1 and R1 and click the touchpad to return to the shelf. The game still flushes saves before requesting a restart. The executable path now uses `/app0/eboot.bin` as in [upstream's self-exec fix](https://github.com/Swordpdf/PS5SX2/commit/105db9ff).
- Hold L2 and D-pad Down for two seconds for Quick Settings. The game continues running. Pause in the game first if needed. Up and Down select a row, Left and Right change settings, Circle closes the panel and Cross selects Back to Shelf.
- The panel adjusts the filter, performance overlay, FPS graph, vibration and strength for the running session. Use Square on the shelf for full settings. The existing web page is still available by QR code.

For console validation, save in-game, open and close the panel, check input returns, use the return shortcut and launch a second SMB game.

## SMB Test 7

[Build and download](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49040600148) · [Configuration template](ps5sx2-smb.ini.example) · [Samba tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/workflows/smb-test.yml)

The extracted `eboot.bin` is 41,037,486 bytes. Its SHA-256 is `461785f92897a03621731ecacd37634ea9accef9fb881ab5e9845b8f1cf9131e`.

### Guest access

Use the new executable above and edit [ps5sx2-smb.ini](ps5sx2-smb.ini) locally. Set the server, share and folder. Copy it to `/data/ps5sx2-smb.ini` and restart. Keep `guest=true` and omit username, password and domain. The NAS must allow guest access. Use only a read-only games share on a trusted LAN. Guest sessions lack signing and encryption. Failed authenticated connections never retry as guest.

Test 6 mounted a guest share on PS5 over SMB 2.1, then the emulator reported directory open error 45. Test 7 routes directory calls and access checks through the network layer before local RADV fallback. Compare the raw SMB entry count and top-level ISO/CHD count in the status file. The raw count can include folders and other files.

Test 7 checks socket readiness before reads and returns control after each complete reply chain. The status distinguishes a share error from acceptance. Host tests run on normal and forced-blocking sockets. The Test 7 shelf and gameplay were confirmed on PS5.

Use a numeric IPv4 address for the server. Test 7 uses the PS5 IPv4 resolver from NASBridge Library and reports connection stages in the status file. Each guest connection attempt has a three-second poll deadline. The host tests include a server that accepts TCP but never replies to SMB negotiation.

With guest access and `version=auto`, Test 7 tries SMB2 with the username `guest` and a blank password first. If that fails, normal negotiation follows, with anonymous fallback on access denial. The initial SMB wait is limited to 10 seconds. The scanner reuses the root listing for 30 seconds. Check `/data/ps5sx2-smb-status.txt` for the startup stage. If startup stalls, close the app, temporarily rename the INI and relaunch to isolate network access.

[Host tests](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49040476520) passed on Samba with guest SMB 2.1, 3.1.1 and automatic negotiation, and with authenticated SMB 2.1 and 3.1.1.

### Authenticated setup

1. Back up the working executable and saves. Replace only the executable as described below.
2. Create a dedicated NAS user with read-only permission to your game folder. Copy the example to `/data/ps5sx2-smb.ini` on the PS5 and edit the values locally. The password is plaintext. Keep the file private and out of logs, screenshots and commits.
3. For `\\192.168.1.50\Games\PS2`, use the following layout. Use an empty `folder=` for the share root or forward slashes for nested folders. Keep one field per line without quotes or spaces around the equals sign. An optional `domain=` is supported.
   
```ini
server=192.168.1.50
share=Games
folder=PS2
username=ps5reader
password=REPLACE_LOCALLY
version=auto
```

4. Restart the emulator. One SMB share is mounted automatically alongside existing NFS entries. Its virtual path is `/nfs/@smb` because it uses the existing network file layer. Leave NFS settings unchanged. Look for `SMB mounted` in the boot log. The client requests signing and accepts SMB2 or SMB3 by default. Set `version=2` or `version=3` to restrict negotiation.
5. Test an ISO and a CHD that are only on the NAS. Check cover browsing, gameplay, a level change, returning to the shelf and reopening each title. Check an existing NFS game and a local game afterward. To disable SMB, remove the configuration file and restart.

The [integration patch](smb/stream.patch) adds directory listing, stat, open, positioned reads and close using [libsmb2](https://github.com/sahlberg/libsmb2/tree/3284118c1d94a09cbb87b2457e88dfca27c4fde5). Existing emulator code handles read-ahead, seeking and CHD decompression. [Build the client](.github/workflows/smb-client.yml) before [linking SMB](.github/workflows/smb-link.yml) if the pinned client artifact expires. Update the client run ID in the link workflow after rebuilding.

## Baseline and rollback

[Host checks](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49029457234) passed with signed SMB2 and SMB3 on Samba using synthetic files over 4 GiB. They exercise the file layer, not game decoding.

[Baseline 1 build](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49027800325) passed linking and signing. The shelf and gameplay were confirmed on PS5. The extracted `eboot.bin` is 40,755,678 bytes with SHA-256 `4aa46d5632428bfa33c202938e90190c05eb99282b452a3ee1e26d31830c8657`.

## Test on an existing PS5SX2 installation

1. With the original executable, check the shelf and a local game. Note the firmware, PS5SX2 version and graphics settings.
2. Close PS5SX2. Back up saves, settings and the original `/data/homebrew/PPSA99203/eboot.bin` outside the app folder.
3. From a successful [link run](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/workflows/emulator-link.yml), download `ps5sx2-nasbridge-smb-7-eboot` for SMB or `ps5sx2-nasbridge-experimental-eboot` for the baseline. Extract it and compare the file's SHA-256 with the link log. Replace only `eboot.bin`. Keep the existing assets, `sce_sys`, `sce_module/libc.prx` and Helper.
4. Check the shelf, controller input and cover rendering. Launch the same local game, check picture and audio, then return to the shelf.
5. Test a known-good ISO and CHD over NFS. For each, play through a loading transition, return to the shelf and reopen the game. Record hangs, missing graphics or slow reads.
6. If the app fails, close it and restore the original executable. Report the last successful step and sanitized `boot.log` and `stderr.log` from the configured PCSX2 data folder. Remove private paths and credentials. Never share `achievements-secrets.ini`.

## Build

The [GitHub Actions workflow](.github/workflows/emulator-link.yml) pins [PS5SX2](https://github.com/Swordpdf/PS5SX2/tree/fbc5c7ab35fff570484fb0fa3ae3b2610742da27) and reuses the emulator objects, RADV platform and driver, glslang libraries and host tools from prior runs. When artifacts expire, rebuild the matching inputs and update the run IDs together.

The workflow extracts graphics export names for link-time use only. NFS handles remote files first. For other files, close and flush pass through RADV's memory stream handlers before libc. A successful link cannot verify these paths on a console.

PS5SX2 is GPL-3.0-or-later. See [upstream licensing and credits](https://github.com/Swordpdf/PS5SX2/blob/fbc5c7ab35fff570484fb0fa3ae3b2610742da27/ps5/README.md#licence-and-credits).
