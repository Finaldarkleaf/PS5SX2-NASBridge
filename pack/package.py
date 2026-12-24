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
(out/".nb-102").write_text("NASBridge 1.0.2\n")
cfg["contentVersion"]="02.000.002"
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
from hashlib import sha256
from zipfile import ZipFile
expected={
  "gs.ini": "29ddc16855e7503957eeea4c80ef6b40c99709912b4834c68991f3a50fec181e",
  "live.ini": "763e7842a43b65e719d370aaf02699e013d3068115e3b679869c5dbcef08d75a",
  "resources/GameIndex.yaml": "9e167e216cb194e90f1850921bb81112d121f45ba8466605b2cca0ba757a5020",
  "resources/shaders/common/ffx_a.h": "a77e8b8cb03eefc7259cce808fb0c7ed37a97c9d2424a7e6c263bae96871ea68",
  "resources/shaders/common/ffx_cas.h": "58e3eec49d30207287c9a6d692111bf5395f11a181bb40da5a81514f8c4c5a84",
  "resources/shaders/common/fxaa.fx": "c769d784c3cd47760ed7bf85b867cda545237d4d52feac7290a059d3ff5848fb",
  "resources/shaders/vulkan/cas.glsl": "ea3f65c6d1b18abe23b42a3d9ddf48d787df287feef6cfac52ca6109d8852d97",
  "resources/shaders/vulkan/convert.glsl": "60481829961e1df9e622ada651e8fbee76a4f1946a5dfbd436aeeb785899d989",
  "resources/shaders/vulkan/imgui.glsl": "372e33cccb520a987983dd897c51c6b7e609f16badd67d056a95799a7f768566",
  "resources/shaders/vulkan/interlace.glsl": "af535e4b871b188957a7169ed883f6f8a209f0908e5b7aff17755605c8d07857",
  "resources/shaders/vulkan/merge.glsl": "3c0eb665db06c289841829a6aa4716e46ce5ae8e08005a82ad4f3020bd8406e7",
  "resources/shaders/vulkan/present.glsl": "82ac89fb87c4b91975c0174a1b33aa88a82ae2c73dfaf7993a67777e1d256382",
  "resources/shaders/vulkan/shadeboost.glsl": "e20463f6d6c06afc795f15e8fd6fb39dc32667427fa1d724d037a9554ee3018b",
  "resources/shaders/vulkan/tfx.glsl": "1eff65e48a4cf8c617cbced18e9d69e31ee26a9fcc2e5c7015b67dfeb4ee66ba"
}
defaults=[]
with ZipFile("stock.zip") as stock:
    for name in ("NOTICE.txt","THIRD-PARTY-LICENSES.txt"):
        Path("dist",name).write_bytes(stock.read("PS5SX2-vk-285-139/"+name))
    for name,digest in expected.items():
        data=stock.read("PS5SX2-vk-285-139/PCSX2/"+name)
        assert sha256(data).hexdigest()==digest,name
        path=Path("dist/PCSX2",name)
        path.parent.mkdir(parents=True,exist_ok=True)
        path.write_bytes(data)
        i=len(items)+len(defaults)
        asm.extend([f'.globl a{i},z{i}',f'a{i}:',f'.incbin "{path}"',f'z{i}:'])
        hdr.append(f'extern const unsigned char a{i}[],z{i}[];')
        defaults.append(f'{{DATA "/PCSX2/{name}",a{i},z{i}}}')
hdr.append("static const struct Asset defaults[]={"+",".join(defaults)+"};")
Path("assets.S").write_text("\n".join(asm)+"\n")
Path("manifest.h").write_text("\n".join(hdr)+"\nstatic const struct Asset files[]={"+",".join(items)+"};\n")
