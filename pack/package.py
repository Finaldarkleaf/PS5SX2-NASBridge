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
(out/".nb-101rc2").write_text("NASBridge 1.0.1 RC2\n")
for item in cfg["localizedParameters"].values():
    if isinstance(item,dict): item["titleName"]="PS5SX2-NASBridge"
(sys/"param.json").write_text(json.dumps(cfg,indent=2)+"\n")
copyfile("runtime.prx",out/"sce_module/libc.prx")
copyfile("baseline/eboot.bin",out/"eboot.bin")
for name in ("icon0.png","pic1.png"):
    copyfile(Path("previous/PPSA99517/sce_sys")/name,sys/name)
# Encode the unmodified 4K splash as a single opaque BC7_UNORM DDS.
from PIL import Image, ImageChops, ImageStat
from struct import pack
import ispc_texcomp as codec
src=Image.open(sys/"pic1.png")
w,h=src.size
assert (w,h)==(3840,2160) and src.mode=="RGB"
surface=codec.RGBASurface(src.convert("RGBA").tobytes(),w,h,w*4)
settings=codec.BC7EncSettings.from_profile("basic")
payload=codec.compress_blocks_bc7(surface,settings)
assert len(payload)==w*h
fields=[124,0xa1007,h,w,len(payload),1,1]+[0]*11+[32,4,0x30315844]+[0]*5+[0x1000]+[0]*4+[98,3,0,1,1]
dds=sys/"pic0.dds"
dds.write_bytes(b"DDS "+pack("<36I",*fields)+payload)
assert dds.stat().st_size==8294548
decoded=Image.open(dds)
print(decoded.size,decoded.getchannel("A").getextrema())
assert decoded.size==src.size and min(decoded.getchannel("A").getextrema())>=254  # BC7 endpoint quantization
rms=ImageStat.Stat(ImageChops.difference(src,decoded.convert("RGB"))).rms
print("DDS round-trip RMS by channel",rms)
assert max(rms)<5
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
