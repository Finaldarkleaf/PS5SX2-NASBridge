set -euo pipefail
test -s baseline/eboot.bin
(cd previous && sha256sum -c SHA256SUMS)
cp previous/PPSA99517/sce_module/libc.prx runtime.prx
echo "e6ff45d16adf687855cc3b33b0c8a4132b6504360b221e0a34c7e99fb3ba0036  runtime.prx" | sha256sum -c -
.encoder/bin/python pack/package.py
cmp baseline/eboot.bin dist/PPSA99203/eboot.bin

clang-18 -I. -DDATA='"sandbox"' pack/install.c assets.S -o verify
clang-18 -DRESTORE -DDATA='"sandbox"' pack/install.c -o restore
umask 022
check_modes(){
  for d in . NASBridge NASBridge/logs bios cheats flags games patches settings memcards savestates covers logs textures overlays resources resources/shaders resources/shaders/common resources/shaders/vulkan; do
    test "$(stat -c %a sandbox/PCSX2/$d)" = 777
  done
  test "$(stat -c %a sandbox/homebrew)" = 755
}
mkdir sandbox
reject(){ if "$@"; then exit 1; fi; }
app=sandbox/homebrew/PPSA99203
log=sandbox/PCSX2/NASBridge/logs/install.txt
./verify
check_modes
for d in bios cheats flags games patches settings memcards savestates covers logs textures overlays resources/shaders/{common,vulkan}; do
  test -d "sandbox/PCSX2/$d"
done
diff -r dist/PCSX2/resources sandbox/PCSX2/resources
cmp dist/PCSX2/gs.ini sandbox/PCSX2/gs.ini
cmp dist/PCSX2/live.ini sandbox/PCSX2/live.ini
echo "Verified fresh install resources"
grep -F 'Fresh install complete' "$log"
diff -r dist/PPSA99203 "$app"
test ! -e sandbox/PCSX2/NASBridge/backup
reject ./verify
reject ./restore
diff -r dist/PPSA99203 "$app"
mv sandbox fresh-test
mkdir -p sandbox/PCSX2 outside
ln -s "$PWD/outside" sandbox/PCSX2/resources
reject ./verify
grep -F 'Cannot prepare directory sandbox/PCSX2/resources' "$log"
test ! -e outside/shaders
test ! -e "$app"
mv sandbox blocked-link
mkdir -p "$app/sce_sys" sandbox/PCSX2 sandbox/homebrew/PPSA99517 sandbox/NASBridge-backup-rc1
echo preserved > sandbox/NASBridge-backup-rc1/check
echo save > sandbox/PCSX2/test
reject ./verify
grep -F 'Existing app incomplete' "$log"
echo 'Previous build' > "$app/.nb-rc1"
echo old > "$app/eboot.bin"
cp upstream/ps5/sce_sys/param.json "$app/sce_sys/"
echo extra > "$app/extra"
cp -a "$app" original
mkdir -p sandbox/PCSX2/{memcards,savestates,settings,bios,resources/shaders/common}
for path in memcards/card.ps2 savestates/game.p2s settings/game.ini bios/placeholder gs.ini live.ini resources/GameIndex.yaml resources/shaders/vulkan/present.glsl resources/shaders/common/existing; do
  echo "unchanged $path" > "sandbox/PCSX2/$path"
done
chmod 700 sandbox/PCSX2/memcards
(cd sandbox/PCSX2 && find . -type f ! -path ./NASBridge/logs/install.txt -exec sha256sum {} +) > saved.sha
rmdir sandbox/PCSX2/games
echo conflict > sandbox/PCSX2/games
reject ./verify
grep -F 'Cannot prepare directory sandbox/PCSX2/games' "$log"
grep -Fx conflict sandbox/PCSX2/games
diff -r original "$app"
mv sandbox/PCSX2/games blocked-file
reject(){ if "$@"; then exit 1; fi; }
reject ./restore
mkdir sandbox/PCSX2/NASBridge/backup
reject ./verify
diff -r original "$app"
rmdir sandbox/PCSX2/NASBridge/backup
./verify
diff -r original sandbox/PCSX2/NASBridge/backup
diff -r dist/PPSA99203 "$app"
test -x "$app/eboot.bin"
test -x "$app/sce_module/libc.prx"
reject ./verify
./restore
diff -r original "$app"
diff -r dist/PPSA99203 sandbox/PCSX2/NASBridge/backup
reject ./restore
grep -Fx save sandbox/PCSX2/test
(cd sandbox/PCSX2 && sha256sum -c ../../saved.sha)
check_modes
test -d sandbox/PCSX2/resources/shaders/vulkan
test -d sandbox/homebrew/PPSA99517
grep -Fx preserved sandbox/NASBridge-backup-rc1/check
grep -F 'Upgrade complete' "$log"
grep -F 'Previous app restored' "$log"
base=sandbox/PCSX2/NASBridge
echo preserve > "$base/backup/extra"
reject ./verify
grep -Fx preserve "$base/backup/extra"
diff -r original "$app"
mv "$base/backup/extra" extra-test
sed 's/rename(STAGE,APP)/-1/' pack/install.c > failed.c
clang-18 -I. -DDATA='"sandbox"' failed.c assets.S -o failed
reject ./failed
diff -r original "$app"
diff -r dist/PPSA99203 "$base/backup"
./verify
diff -r original "$base/backup"
diff -r dist/PPSA99203 "$app"
test ! -e "$base/.swap"
echo "Rotation and activation recovery passed"
mv sandbox rotation-test
mkdir -p sandbox/homebrew sandbox/PCSX2/NASBridge sandbox/PCSX2/covers
cp -a dist/PPSA99203 "$app"
mv "$app/.nb-101rc7" "$app/.nb-101rc6"
echo "NASBridge 1.0.1 RC6" > "$app/.nb-101rc6"
cp -a "$app" expected3
cp -a "$app" "$base/backup"
mv "$base/backup/.nb-101rc6" "$base/backup/.nb-101rc2"
for item in achievements-secrets.ini nasbridge-ra-private.ini covers/SLUS-20643.jpg; do
  echo fixture > sandbox/PCSX2/"$item"
done
chmod 600 sandbox/PCSX2/*.ini
mkdir -p sandbox/PCSX2/{memcards,savestates,overlays,textures}
mkdir -p sandbox/PCSX2/settings
chmod 755 sandbox/PCSX2 sandbox/PCSX2/{settings,NASBridge,memcards,savestates,overlays,textures}
sha256sum sandbox/PCSX2/*.ini sandbox/PCSX2/covers/*.jpg > preserved.sha
./verify
check_modes
for item in sandbox/PCSX2/{achievements-secrets,nasbridge-ra-private}.ini; do test "$(stat -c %a "$item")" = 600; done
(cd sandbox/PCSX2 && sudo -u nobody sh -ec 'for d in . settings NASBridge; do echo first > "$d/test-write"; echo second > "$d/test-temp"; mv "$d/test-temp" "$d/test-write"; grep -qx second "$d/test-write"; rm "$d/test-write"; done; test ! -w achievements-secrets.ini; test ! -w nasbridge-ra-private.ini')
echo "RC7 directory and credential permissions passed"
diff -r expected3 "$base/backup"
sha256sum -c preserved.sha
./restore
diff -r expected3 "$app"
sha256sum -c preserved.sha
echo "RC6 layout upgrade and restore passed"
mv sandbox upgrade-test
mkdir -p sandbox/homebrew sandbox/PCSX2/NASBridge/logs
cp -a original sandbox/PCSX2/NASBridge/backup
reject ./verify
./restore
diff -r original "$app"
cc="$PS5_PAYLOAD_SDK/bin/prospero-clang"
"$cc" -I. pack/install.c assets.S -o dist/PS5SX2-NASBridge.elf
"$cc" -DRESTORE pack/install.c -o dist/Restore-Previous.elf
cp upstream/COPYING.GPLv3 dist/
cp upstream/ps5/README.md dist/UPSTREAM.md
cp pack/INSTALL.md README.md ps5sx2-smb.ini dist/
sed -i 's@NASBridge-install-rc1.txt@PCSX2/NASBridge/logs/install.txt@g; s@/blob/v1.0.0/pack/INSTALL.md@/blob/main/pack/INSTALL.md@g; s@^\*\*v1.0.0 ·@**v1.0.1 RC7 ·@; s@^1. Download and extract .*@1. Extract the candidate archive and follow INSTALL.md. The download links above point to the stable release.@; s@The v1.0.0 binaries.*@This installer creates missing data directories. See INSTALL.md for prerequisites.@' dist/README.md
test -s dist/PS5SX2-NASBridge.elf
test -s dist/Restore-Previous.elf
test "$(find dist -name '*.elf' | wc -l)" -eq 2
cd dist
sha256sum *.txt PCSX2/*.ini PCSX2/resources/GameIndex.yaml PCSX2/resources/shaders/*/* *.elf *.md *.ini COPYING.GPLv3 PPSA99203/.nb-101rc7 PPSA99203/eboot.bin PPSA99203/sce_*/* > SHA256SUMS
sha256sum -c SHA256SUMS
