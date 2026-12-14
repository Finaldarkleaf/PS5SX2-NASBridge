# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
from shutil import copyfile
import json
root=Path("upstream/ps5")
out=Path("dist/PPSA99203")
sys=out/"sce_sys"
sys.mkdir(parents=True)
(out/"sce_module").mkdir()
cfg=json.loads((root/"sce_sys/param.json").read_text())
assert cfg["titleId"]=="PPSA99203"
(out/".nb52").write_text("Test 52\n")
for item in cfg["localizedParameters"].values():
    if isinstance(item,dict): item["titleName"]="PS5SX2-NASBridge"
(sys/"param.json").write_text(json.dumps(cfg,indent=2)+"\n")
copyfile("runtime.prx",out/"sce_module/libc.prx")
copyfile("baseline/eboot.bin",out/"eboot.bin")
for name in ("icon0.png","pic1.png"):
    copyfile(Path("previous/PPSA99517/sce_sys")/name,sys/name)
asm=['.section .rodata']
hdr=[]
items=[]
for i,path in enumerate(sorted(p for p in out.rglob("*") if p.is_file())):
    assert path.stat().st_size
    asm.extend([f'.globl a{i},z{i}',f'a{i}:',f'.incbin "{path}"',f'z{i}:'])
    hdr.append(f'extern const unsigned char a{i}[],z{i}[];')
    items.append(f'{{STAGE "/{path.relative_to(out)}",a{i},z{i}}}')
Path("assets.S").write_text("\n".join(asm)+"\n")
Path("manifest.h").write_text("\n".join(hdr)+"\nstatic const struct Asset files[]={"+",".join(items)+"};\n")
