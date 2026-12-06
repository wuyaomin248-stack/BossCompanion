"""Build the standalone plugin with the existing installed MinGW toolchain."""
from pathlib import Path
import ctypes
import hashlib
import json
import re
import shutil
import subprocess
import pefile

ROOT = Path(__file__).resolve().parent
OUT = ROOT / "out/BossCompanion"
SDK = ROOT.parent / "Cabbird-1.2.0/include"


def build():
    compiler = shutil.which("gcc")
    if not compiler:
        raise SystemExit("Installed MinGW gcc was not found")
    OUT.mkdir(parents=True, exist_ok=True)
    subprocess.run([
        compiler, "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-shared",
        "-nostartfiles", "-Wl,--entry,0,--no-insert-timestamp,--image-base,0x1b0000000",
        "-static-libgcc", "-I", str(SDK), str(ROOT / "plugin.c"),
        "-o", str(OUT / "plugin.dll"), "-lkernel32", "-lmsvcrt", "-lbcrypt",
    ], check=True)
    shutil.copy2(ROOT / "manifest.json", OUT / "manifest.json")
    shutil.copytree(ROOT / "locales", OUT / "locales", dirs_exist_ok=True)
    manifest = json.loads((OUT / "manifest.json").read_text(encoding="utf-8"))
    assert manifest["id"] == "local.boss-companion"
    assert {s["id"] for s in manifest["services"]} >= {
        "cabbird.unity.il2cpp", "cabbird.game-lifecycle", "cabbird.localization"
    }
    with pefile.PE(str(OUT / "plugin.dll")) as pe:
        assert pe.FILE_HEADER.Machine == 0x8664
        assert pe.OPTIONAL_HEADER.AddressOfEntryPoint == 0
        assert pe.OPTIONAL_HEADER.DATA_DIRECTORY[9].VirtualAddress == 0, "Static TLS"
        assert [s.name for s in pe.DIRECTORY_ENTRY_EXPORT.symbols] == [b"CabbirdPluginEntryV1"]
        for dependency in pe.DIRECTORY_ENTRY_IMPORT:
            name = dependency.dll.decode()
            assert name.lower() in {"kernel32.dll", "msvcrt.dll", "bcrypt.dll"} or name.lower().startswith("api-ms-win-crt-")
            dll = ctypes.WinDLL(name, winmode=0x800)
            for entry in dependency.imports:
                assert entry.name
                getattr(dll, entry.name.decode())
    source = (ROOT / "plugin.c").read_text(encoding="utf-8")
    assert f'd->version=sv("{manifest["version"]}")' in source, "Descriptor/manifest version mismatch"
    assert not re.search(r"[\u4e00-\u9fff]", source), "Chinese string literal in native source"
    locale = json.loads((OUT / "locales/zh-CN.json").read_text(encoding="utf-8"))["messages"]
    for key, value in locale.items():
        assert value and "。" not in value and re.fullmatch(r"[a-z0-9_.-]+", key)
    used = dict(re.findall(r'"([a-z]+\.[a-z.]+)","([^"\n]+)"', source))
    used = {k: v for k, v in used.items() if k.split(".")[0] in {"window", "action", "pool", "error", "state", "summon"}}
    assert used.keys() <= locale.keys(), used.keys() - locale.keys()
    for key, fallback in used.items():
        assert set(re.findall(r"\{[0-7]\}", fallback)) == set(re.findall(r"\{[0-7]\}", locale[key])), key
    result = {
        "package": str(OUT), "version": manifest["version"],
        "sha256": hashlib.sha256((OUT / "plugin.dll").read_bytes()).hexdigest(),
        "bytes": (OUT / "plugin.dll").stat().st_size,
        "strict_compile": "passed", "pe_and_imports": "passed", "localization": "passed",
        "live_combat": "not_verified", "boss_level_scope": "highest_existing_boss_growth_level_at_or_below_world_ceiling",
    }
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return result


if __name__ == "__main__":
    build()
