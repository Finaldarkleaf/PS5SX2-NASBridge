set -euo pipefail
echo "8b825f42fe1b790abc26bc5eb268091280290aa80dba98f9dac451b77e3e1811  baseline/eboot.bin" | sha256sum -c -
(cd previous && sha256sum -c SHA256SUMS)
cp previous/PPSA99517/sce_module/libc.prx runtime.prx
echo "e6ff45d16adf687855cc3b33b0c8a4132b6504360b221e0a34c7e99fb3ba0036  runtime.prx" | sha256sum -c -
python3 pack/package.py
clang-18 -I. -DDATA='"sandbox"' pack/install.c assets.S -o verify
clang-18 -DRESTORE -DDATA='"sandbox"' pack/install.c -o restore
app=sandbox/homebrew/PPSA99203
mkdir -p "$app/sce_sys" sandbox/PCSX2 sandbox/homebrew/PPSA99517
echo save > sandbox/PCSX2/test
echo old > "$app/eboot.bin"
cp upstream/ps5/sce_sys/param.json "$app/sce_sys/"
echo extra > "$app/extra"
cp -a "$app" original
reject(){ if "$@"; then exit 1; fi; }
reject ./restore
mkdir sandbox/NASBridge-backup-52
reject ./verify
diff -r original "$app"
rmdir sandbox/NASBridge-backup-52
./verify
diff -r original sandbox/NASBridge-backup-52
diff -r dist/PPSA99203 "$app"
test -x "$app/eboot.bin"
test -x "$app/sce_module/libc.prx"
reject ./verify
./restore
diff -r original "$app"
diff -r dist/PPSA99203 sandbox/NASBridge-retired-52
reject ./restore
grep -Fx save sandbox/PCSX2/test
test -d sandbox/homebrew/PPSA99517
cc="$PS5_PAYLOAD_SDK/bin/prospero-clang"
"$cc" -I. pack/install.c assets.S -o dist/Install-NASBridge-52.elf
"$cc" -DRESTORE pack/install.c -o dist/Restore-Previous-52.elf
cp upstream/COPYING.GPLv3 dist/
cp upstream/ps5/README.md dist/UPSTREAM.md
cp pack/INSTALL.md dist/
cd dist
sha256sum *.elf PPSA99203/.nb52 PPSA99203/eboot.bin PPSA99203/sce_*/* > SHA256SUMS
sha256sum -c SHA256SUMS
