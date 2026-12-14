set -euo pipefail
echo "8b825f42fe1b790abc26bc5eb268091280290aa80dba98f9dac451b77e3e1811  baseline/eboot.bin" | sha256sum -c -
(cd previous && sha256sum -c SHA256SUMS)
cp previous/PPSA99517/sce_module/libc.prx runtime.prx
echo "e6ff45d16adf687855cc3b33b0c8a4132b6504360b221e0a34c7e99fb3ba0036  runtime.prx" | sha256sum -c -
.encoder/bin/python pack/package.py
cmp baseline/eboot.bin dist/PPSA99203/eboot.bin
git -C upstream grep -nF 'PS5SX2: starting' -- ps5 | cut -c1-160 || true
clang-18 -I. -DDATA='"sandbox"' pack/install.c assets.S -o verify
clang-18 -DRESTORE -DDATA='"sandbox"' pack/install.c -o restore
mkdir sandbox
reject(){ if "$@"; then exit 1; fi; }
app=sandbox/homebrew/PPSA99203
log=sandbox/NASBridge-install-rc1.txt
./verify
grep -F 'Fresh install complete' "$log"
diff -r dist/PPSA99203 "$app"
test ! -e sandbox/NASBridge-backup-rc1
reject ./verify
reject ./restore
diff -r dist/PPSA99203 "$app"
mv sandbox fresh-test
mkdir -p "$app/sce_sys" sandbox/PCSX2 sandbox/homebrew/PPSA99517 sandbox/NASBridge-backup-54
echo preserved > sandbox/NASBridge-backup-54/check
echo save > sandbox/PCSX2/test
reject ./verify
grep -F 'Existing app incomplete' "$log"
echo 'Previous build' > "$app/.nb54"
echo old > "$app/eboot.bin"
cp upstream/ps5/sce_sys/param.json "$app/sce_sys/"
echo extra > "$app/extra"
cp -a "$app" original
reject(){ if "$@"; then exit 1; fi; }
reject ./restore
mkdir sandbox/NASBridge-backup-rc1
reject ./verify
diff -r original "$app"
rmdir sandbox/NASBridge-backup-rc1
./verify
diff -r original sandbox/NASBridge-backup-rc1
diff -r dist/PPSA99203 "$app"
test -x "$app/eboot.bin"
test -x "$app/sce_module/libc.prx"
reject ./verify
./restore
diff -r original "$app"
diff -r dist/PPSA99203 sandbox/NASBridge-retired-rc1
reject ./restore
grep -Fx save sandbox/PCSX2/test
test -d sandbox/homebrew/PPSA99517
grep -Fx preserved sandbox/NASBridge-backup-54/check
grep -F 'Upgrade complete' "$log"
grep -F 'Previous app restored' "$log"
mv sandbox upgrade-test
mkdir -p sandbox/homebrew
cp -a original sandbox/NASBridge-backup-rc1
reject ./verify
./restore
diff -r original "$app"
cc="$PS5_PAYLOAD_SDK/bin/prospero-clang"
"$cc" -I. pack/install.c assets.S -o dist/PS5SX2-NASBridge.elf
"$cc" -DRESTORE pack/install.c -o dist/Restore-Previous.elf
cp upstream/COPYING.GPLv3 dist/
cp upstream/ps5/README.md dist/UPSTREAM.md
cp pack/INSTALL.md README.md ps5sx2-smb.ini dist/
test -s dist/PS5SX2-NASBridge.elf
test -s dist/Restore-Previous.elf
test "$(find dist -name '*.elf' | wc -l)" -eq 2
cd dist
sha256sum *.elf *.md *.ini COPYING.GPLv3 PPSA99203/.nb-rc1 PPSA99203/eboot.bin PPSA99203/sce_*/* > SHA256SUMS
sha256sum -c SHA256SUMS
