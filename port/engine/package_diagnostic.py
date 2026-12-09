"""Package the already-built native diagnostic; run with Termux Python, not from PS4."""
from pathlib import Path
import hashlib
import os
import shutil
import struct
import subprocess
import sys

VERSION = "00.16"
# Match the working native prototype: supports PSVR (bit 14), requires PSVR (bit 26).
PSVR_ATTRIBUTE = 0x04004000
CONTENT_ID = "IV0000-GDOT00001_00-GODOTPS4GPU00001"
RUNTIME_MODULES = ("libSceFios2.prx", "libc.prx")


def stage_runtime(sdk: Path, output: Path) -> None:
    # Native startup needs both open SDK shims, just like the SDK samples.
    (output / "sce_module").mkdir(parents=True, exist_ok=True)
    for name in RUNTIME_MODULES:
        shutil.copyfile(sdk / "src/modules" / name, output / "sce_module" / name)


def check_icon(path: Path, dimensions: tuple[int, int]) -> None:
    data = path.read_bytes()
    if len(data) < 33 or data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR":
        raise ValueError(f"Invalid PNG header: {path}")
    if struct.unpack(">II", data[16:24]) != dimensions:
        raise ValueError(f"Expected {dimensions} PNG: {path}")


def main() -> None:
    home = Path.home()
    engine = Path(__file__).resolve().parent
    research = home / "ps4-godot-port-research"
    output = research / "native-output" / f"gpu-diagnostic-{VERSION}"
    sdk = home / "ps4-tools/OpenOrbis/PS4Toolchain"
    dotnet = str(Path(sys.executable).parent / "dotnet")
    pkgtool = str(home / "ps4-tools/pkgtool/PkgTool.Core.dll")
    elf = research / "godot-4.3/bin/godot.ps4.template_debug.x86_64.elf"
    if b"Open Saber bundled game (OSAB00001)" in elf.read_bytes():
        raise ValueError("Rebuild ps4_app=loader before packaging GDOT00001; current ELF is standalone Open Saber")
    for executable in (elf, research / "native-output/godot.oelf"):
        subprocess.run([sys.executable, str(engine.parent / "tests/check_ps4_elf.py"), str(executable)], check=True)
    subprocess.run([sys.executable, str(engine.parent / "tests/check_ps4_loader_layout.py"), str(research / "godot-4.3/bin/godot.ps4.template_debug.x86_64.elf"), str(research / "native-output/godot.oelf"), str(research / "native-output/eboot.bin")], check=True)
    # Export the canonical demo here so scene changes cannot ship in a stale PCK.
    shutil.copytree(engine.parent / "demo-3d", research / "demo-3d", dirs_exist_ok=True, ignore=shutil.ignore_patterns(".godot"))
    subprocess.run(["proot-distro", "login", "debian", "--bind", str(research) + ":/work", "--", "/work/godot-host/Godot_v4.3-stable_linux.arm64", "--headless", "--path", "/work/demo-3d", "--export-pack", "Resource pack", "/work/export/GPU-Diagnostic.pck"], check=True)
    check_icon(engine / "assets/icon0.png", (512, 512))
    check_icon(engine / "assets/save_data.png", (228, 128))
    for name in ("sce_sys", "licenses"):
        (output / name).mkdir(parents=True, exist_ok=True)
    stage_runtime(sdk, output)
    shutil.copyfile(research / "native-output/eboot.bin", output / "eboot.bin")
    shutil.copyfile(research / "export/GPU-Diagnostic.pck", output / "eboot.pck")
    for name in ("icon0.png", "save_data.png"):
        shutil.copyfile(engine / "assets" / name, output / "sce_sys" / name)
    notices = {
        research / "godot-4.3/LICENSE.txt": "Godot-LICENSE.txt",
        research / "godot-4.3/COPYRIGHT.txt": "Godot-COPYRIGHT.txt",
        research / "orbis-compat/LICENSE": "Orbis-Compat-LICENSE.txt",
        research / "orbis-compat/LICENSING.md": "Orbis-Compat-LICENSING.md",
        research / "mesa-ps4/docs/license.rst": "Mesa-license.rst",
        engine / "licenses/OpenOrbis-GPL-3.0.txt": "OpenOrbis-GPL-3.0.txt",
        engine / "ps4/psvr/LICENSE.txt": "Native-PSVR-MIT.txt",
    }
    for source, name in notices.items():
        shutil.copyfile(source, output / "licenses" / name)
    def tool(*args: str) -> None:
        subprocess.run([dotnet, pkgtool, *args], cwd=output, check=True)
    tool("sfo_new", "sce_sys/param.sfo")
    integers = {"APP_TYPE": 1, "ATTRIBUTE": PSVR_ATTRIBUTE, "DOWNLOAD_DATA_SIZE": 0, "SYSTEM_VER": 0}
    for name, value in integers.items():
        tool("sfo_setentry", "sce_sys/param.sfo", name, "--type", "Integer", "--maxsize", "4", "--value", str(value))
    strings = {"APP_VER": (8, VERSION), "CATEGORY": (4, "gd"), "CONTENT_ID": (48, CONTENT_ID), "TITLE": (128, "Godot PS4 PCK Loader"), "TITLE_ID": (12, "GDOT00001"), "VERSION": (8, VERSION)}
    for name, (size, value) in strings.items():
        tool("sfo_setentry", "sce_sys/param.sfo", name, "--type", "Utf8", "--maxsize", str(size), "--value", value)
    files = ["eboot.bin", "eboot.pck"] + sorted(str(p.relative_to(output)) for folder in ("sce_sys", "sce_module", "licenses") for p in (output / folder).rglob("*") if p.is_file())
    assert all("sce_module/" + name in files for name in RUNTIME_MODULES), "Missing SDK runtime in package manifest"
    assert all(not any(c.isspace() for c in name) for name in files), "GP4 helper does not support whitespace in these file paths"
    subprocess.run([str(sdk / "bin/linux/create-gp4"), "-out", "pkg.gp4", "--content-id=" + CONTENT_ID, "--files", " ".join(files)], cwd=output, env={**os.environ, "OO_PS4_TOOLCHAIN": str(sdk)}, check=True)
    tool("pkg_build", "pkg.gp4", ".")
    package = output / (CONTENT_ID + ".pkg")
    tool("pkg_validate", str(package))
    entries = subprocess.check_output([dotnet, pkgtool, "pkg_listentries", str(package)], text=True)
    assert all(name in entries for name in ("ICON0_PNG", "SAVE_DATA_PNG", "PARAM_SFO")), "Missing application shell metadata"
    with package.open("rb") as file:
        digest = hashlib.file_digest(file, "sha256").hexdigest()
    (output / "SHA256SUMS.txt").write_text(f"{digest}  {package.name}\n")
    # Keep builds beside the project when the shared project directory is moved.
    delivery = engine.parents[1] / "builds" / VERSION
    delivery.mkdir(parents=True, exist_ok=True)
    shared_package = delivery / f"Godot-GPU-Diagnostic-{VERSION}.pkg"
    shutil.copyfile(package, shared_package)
    with shared_package.open("rb") as file:
        assert hashlib.file_digest(file, "sha256").hexdigest() == digest, "Shared-storage copy hash mismatch"
    (delivery / "SHA256SUMS.txt").write_text(f"{digest}  {shared_package.name}\n")
    print(f"Diagnostic {VERSION}: {package}\nShared copy: {shared_package}\nSHA256: {digest}")


if __name__ == "__main__":
    if len(sys.argv) != 1:
        raise SystemExit("Usage: python3 package_diagnostic.py (no options)")
    main()
