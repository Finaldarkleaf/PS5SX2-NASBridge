set -euo pipefail
mkdir -p sample/settings
echo global > sample/gs.ini
echo game > sample/settings/game.ini
ln -s ../gs.ini sample/settings/link.ini
echo '#include "pack/migrate.h"
int main(){nb51::migrate("sample");}' > verify.cpp
clang++-18 -std=c++17 verify.cpp -o migrate
./migrate
cmp sample/gs.ini sample/NASBridge/gs.ini
cmp sample/settings/game.ini sample/NASBridge/settings/game.ini
test ! -e sample/NASBridge/settings/link.ini
echo edited > sample/NASBridge/gs.ini
./migrate
grep -Fx edited sample/NASBridge/gs.ini
grep -Fx global sample/gs.ini
git clone --filter=blob:none https://github.com/mihawk-99/PS5_Vulkan.git driver
git -C driver checkout 3f3ee69
native=driver/tooling/native
clang++-18 -std=c++20 -O2 "$native/libc_builder.cpp" -o runtime-builder
clang++-18 -std=c++20 -O2 "$native/native_app_builder.cpp" "$native/self_container.cpp" "$native/elf_object.cpp" "$native/sce_module_writer.cpp" -lz -o runtime-tool
./runtime-builder "$native/runtime/api-surface.txt" "$native/runtime/imports.txt" runtime.raw.elf
./runtime-tool self --sign --in runtime.raw.elf --out runtime.prx
echo "e6ff45d16adf687855cc3b33b0c8a4132b6504360b221e0a34c7e99fb3ba0036  runtime.prx" | sha256sum -c -
python3 pack/package.py
clang-18 -I. -DROOT='"sandbox"' pack/install.c assets.S -o verify
mkdir -p sandbox/PPSA99203
echo original > sandbox/PPSA99203/eboot.bin
./verify
diff -r dist/PPSA99517 sandbox/PPSA99517
if ./verify; then exit 1; fi
grep -Fx original sandbox/PPSA99203/eboot.bin
diff -r dist/PPSA99517 sandbox/PPSA99517
"$PS5_PAYLOAD_SDK/bin/prospero-clang" -I. pack/install.c assets.S -o dist/PS5SX2-NASBridge.elf
llvm-readelf-18 -h dist/PS5SX2-NASBridge.elf
cp upstream/COPYING.GPLv3 dist/
cp upstream/ps5/README.md dist/UPSTREAM.md
cp pack/INSTALL.md dist/
cd dist
sha256sum PS5SX2-NASBridge.elf PPSA99517/eboot.bin PPSA99517/sce_*/* > SHA256SUMS
sha256sum -c SHA256SUMS
