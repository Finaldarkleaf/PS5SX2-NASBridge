from pathlib import Path
boot=Path('upstream/ps5/coreorbis/main-boot.cpp')
s=boot.read_text()
for old,new in [('/data/homebrew/PPSA99203/','/data/homebrew/PPSA99517/'),('/mnt/sandbox/PPSA99203_000/app0/sce_sys/param.json','/mnt/sandbox/PPSA99517_000/app0/sce_sys/param.json'),('/data/PCSX2/gs.ini','/data/PCSX2/NASBridge/gs.ini'),('/data/PCSX2/settings','/data/PCSX2/NASBridge/settings')]:
    s=s.replace(old,new)
anchor='nbprotect::protect("/data/PCSX2/NASBridge/gs.ini");'
assert s.count(anchor)==1
boot.with_name('NBMigrate.h').write_bytes(Path('pack/migrate.h').read_bytes())
boot.write_text('#include "NBMigrate.h"\n'+s.replace(anchor,'nb51::migrate("/data/PCSX2");\n  '+anchor))
