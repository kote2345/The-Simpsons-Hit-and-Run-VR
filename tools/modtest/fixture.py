"""Run the loader against isolated, synthetic Lucas-mod fixtures."""
import struct
import subprocess
import sys
import tempfile
from pathlib import Path


def sector(data):
    return data.ljust(512, b"\0")


def package():
    data = sector(b"LSPA\5") + sector(b"") + sector(b"\0\0\1\0\1")
    for name, kind in [("CustomFiles", 1), ("art", 0)]:
        data += sector(b"\0\0" + name.encode("utf-16le"))
        data += sector(b"\0\0\1\0" + bytes([kind]))
    data += sector(b"\2\0" + "a.p3d".encode("utf-16le"))
    return data + sector(struct.pack("<12xQQ", 5, 9 * 512)) + b"HELLO"


with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    exe = Path(sys.argv[1]).resolve()
    subprocess.run([exe, "vanilla"], cwd=root, check=True)
    mods = root / "Mods"
    mod = mods / "Hello World"
    art = mod / "CustomFiles/Art"
    art.mkdir(parents=True)
    (art / "a.p3d").write_bytes(b"lower priority")
    (art / "B").write_bytes(b"loose")
    (mods / "enabled.txt").write_text("# first wins\nbad.lmlm\nA.lmlm\nHello World\n", encoding="utf-8-sig")
    (mods / "bad.lmlm").write_bytes(package()[:-1])
    (mods / "A.lmlm").write_bytes(package() + b"not part of the asset")
    library = mods / "Library v2"
    library.mkdir()
    (library / "Meta.ini").write_text("[Miscellaneous]\nInternalName=Lib\nRequiredMod=Test\n")
    (library / "data.bin").write_bytes(b"!")
    # Synthetic RCF: a single hash record at 0x50, payload at 0x60.
    key = 0
    for c in b"art\\stock":
        key = (key * 31 + (c + 32 if c < 97 else c)) & 0xffffffff
    archive = bytearray(99)
    struct.pack_into("<I", archive, 0x24, 0x40)
    struct.pack_into("<I", archive, 0x40, 1)
    struct.pack_into("<III", archive, 0x50, key, 0x60, 3)
    archive[96:] = b"RCF"
    (root / "stock.rcf").write_bytes(archive)
    (mod / "Meta.ini").write_text(
        "[Miscellaneous]\nInternalName=Test\nMain=1\nRequiredHack=CustomFiles\n"
        "RequiredHack=LuaSupport\nRequiredHack=NoCheats\nRequiredMod=Lib\nRequiredMod=Missing\n"
        "[Setting]\nName=Count\nType=Number\nDefault=2\n")
    (root / "ModSettings.ini").write_text("[Test]\nCount=7\n")
    (mod / "CustomLimits.ini").write_text("[Cars]\nSkidMarkLimit=101\n")
    (mod / "CustomFiles.ini").write_text(
        "[PathRedirections]\nalias=art/a.p3d\noriginal=art/vanilla\n"
        "[Miscellaneous]\nOccludedPath=hide\n[AdditionalFiles]\nart/a.p3d=art/b\n"
        "[PathHandlers]\nscripts/*.mfk=generate.lua\n")
    (mod / "CustomFiles.lua").write_text("prefix = ReadFile('/GameData/art/a.p3d')")
    (mod / "generate.lua").write_text(
        "Output(prefix .. ':' .. GetSetting('Count') .. '\\0', "
        "ReadFile('/Mods/Lib/data.bin'), ReadFile('/GameData/art/stock'), GetGameLanguage())")
    subprocess.run([exe], cwd=root, check=True)
    assert (root / "ModSaves/Test").is_dir()
    report = (mods / "load.log").read_text()
    assert "bad.lmlm" in report and "missing RequiredMod=Missing" in report
    assert "dependency cycle" in report
