"""Produce a public Windows launcher ZIP without opening a game file."""
from pathlib import Path
import json
import shutil
import subprocess
import sys
import tempfile
import urllib.request
import zipfile
from prepare import WHEELS, digest

ROOT = Path(__file__).resolve().parent
DIST = ROOT / "dist"
ZIG = [sys.executable, "-m", "ziglang"]
PYTHON = "python-3.12.10-embed-amd64.zip"
UC_SRC = "unicorn-2.1.4.tar.gz"
LOCK = {
    PYTHON: "4acbed6dd1c744b0376e3b1cf57ce906f9dc9e95e68824584c8099a63025a3c3",
    UC_SRC: "00567a70e323f749b419cd86bee4f9115beab7ebba32194581c090cbb7c59cff",
    **WHEELS,
}
# Deliberately exclude translated objects, generated headers and private resources.
FILES = """update.py build.py prepare.py worker.py PLAY.txt NOTICES.txt art/version.rc vendor/miniaudio.h
tools/aot.py tools/arena.py tools/boot.py tools/checks.txt tools/compare.py tools/eeprom.py
tools/initgen.py tools/inspect14.py tools/ipc.py tools/maingen.py tools/mainprobe.py
tools/path14.py tools/path16.py tools/peer.py tools/probe.py tools/service.py
tools/translate.py tools/video.py source/runtime.c source/startup.c source/sound.c""".split()
FILES += """source/diagnostics.h source/app_id.h source/armops.h source/bridge.h source/calibration.h
source/card.h source/catalog.h source/desktop.h source/devices.h
source/discord.h source/display.h source/dx.h source/eeprom.h
source/extra.h source/fork.h source/geometry.h source/gpu.h
source/headless.h source/input.h source/latency.h source/launcher.h
source/lcd.h source/manage.h source/mapping.h source/mixer.h
source/mods.h source/motion.h source/navigation.h source/pages.h
source/profiles.h source/queue.h source/records.h source/registers.h
source/save.h source/scheduler.h source/screen.h source/sound.h
source/windowgl.h source/winpaint.h network.py source/direct.h source/steam_peer.h source/steam_io.h source/wm.h source/radio_bridge.h source/netdialog.h source/hitguide.h source/windowvk.h source/vkstage.h source/vkmotion.h source/vkcompute.h source/stage_spv.h source/stage.comp art/launcher.zlib art/mark.ico""".split()
FILES += [p.relative_to(ROOT).as_posix() for p in sorted((ROOT / "vendor/vulkan").rglob("*"))
          if p.suffix == ".h" or p.name == "LICENSE.txt"]


def obtain(directory, name):
    path = directory / name
    if not path.exists():
        if name == PYTHON:
            url = "https://www.python.org/ftp/python/3.12.10/" + name
        else:
            pkg, version = name.split("-")[:2]
            with urllib.request.urlopen(f"https://pypi.org/pypi/{pkg}/{version.removesuffix('.tar.gz')}/json", timeout=60) as stream:
                url = next(entry["url"] for entry in json.load(stream)["urls"] if entry["filename"] == name)
        if not url.startswith(("https://www.python.org/", "https://files.pythonhosted.org/")):
            raise ValueError("Unexpected download origin")
        part = path.with_suffix(".part")
        with urllib.request.urlopen(url, timeout=120) as stream, part.open("wb") as out:
            shutil.copyfileobj(stream, out)
        if digest(part) != LOCK[name]:
            raise ValueError("Unexpected download: " + name)
        part.replace(path)
    if digest(path) != LOCK[name]:
        raise ValueError("Wrong package: " + name)
    return path


def assemble():
    if len(FILES) != len(set(FILES)):
        raise ValueError("Duplicate kit filename in package list")
    import network
    DIST.mkdir(exist_ok=True)
    inputs = ROOT / "build" / "downloads"
    inputs.mkdir(exist_ok=True, parents=True)
    tools = {name: obtain(inputs, name) for name in LOCK}
    with tempfile.TemporaryDirectory(dir=DIST) as tmp:
        base = Path(tmp)
        app = base / "OnTourDX"
        app.mkdir()
        network.collect(inputs, app / "kit" / "network")
        shutil.copytree(ROOT / "licenses", app / "licenses" / "network")
        for rel in FILES:
            src, dst = ROOT / rel, app / "kit" / rel
            if not src.is_file() or src.is_symlink():
                raise ValueError(rel)
            dst.parent.mkdir(exist_ok=True, parents=True)
            shutil.copyfile(src, dst)
        for name in ("PLAY.txt", "NOTICES.txt", "START-HERE.txt", "MULTIPLAYER.txt", "recomplauncher.json"):
            shutil.copyfile(ROOT / name, app / name)
        with zipfile.ZipFile(tools[PYTHON]) as z:
            z.extractall(app / "runtime")
        (app / "packages").mkdir()
        for name in WHEELS:
            shutil.copyfile(tools[name], app / "packages" / name)
        licenses = app / "licenses"
        licenses.mkdir(exist_ok=True)
        shutil.copyfile(tools[UC_SRC], licenses / UC_SRC)
        for name, inner, dest in [
            ("ziglang", "ziglang/LICENSE", "Zig.txt"),
            ("capstone", "capstone-5.0.6.dist-info/LICENSE.TXT", "Capstone.txt"),
            ("ziglang", "ziglang/lib/libc/mingw/COPYING", "MinGW.txt"),
        ]:
            with zipfile.ZipFile(next(f for n,f in tools.items() if n.startswith(name))) as z:
                (licenses / dest).write_bytes(z.read(inner))
        import tarfile
        with tarfile.open(tools[UC_SRC]) as tar:
            for name in ("COPYING", "COPYING.LIB", "LICENSE"):
                (licenses / ("Unicorn-" + name + ".txt")).write_bytes(
                    tar.extractfile("unicorn-2.1.4/src/qemu/" + name).read())
        shutil.copyfile(ROOT / "art/version.rc", base / "version.rc")
        shutil.copyfile(ROOT / "art/mark.ico", base / "mark.ico")
        with (base / "version.rc").open("a") as rc:
            rc.write('\n1 ICON "mark.ico"\n')
        subprocess.run(ZIG + ["rc", "/fo", "launcher.res", "version.rc"], cwd=base, check=True)
        subprocess.run(ZIG + ["cc", "-target", "x86_64-windows-gnu", "-O2", "-s", "-municode",
                       "-Wl,--subsystem,windows", str(ROOT / "launcher/start.c"), "launcher.res",
                       "-lgdi32", "-lcomdlg32", "-lshell32", "-luser32", "-o", str(app / "OnTourDX.exe")],
                       cwd=base, check=True)
        out = DIST / "OnTourDX-v1.4.2-Windows-x64-Setup.zip"
        write_release(app, out)


def write_release(app, out):
    if not (app / 'recomplauncher.json').is_file():
        raise FileNotFoundError('Missing RecompLauncher profile')
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for p in sorted(app.rglob("*")):
            if p.is_file():
                z.write(p, p.relative_to(app.parent), compress_type=zipfile.ZIP_STORED
                        if p.suffix in (".whl", ".gz", ".zip") else zipfile.ZIP_DEFLATED)
    print(out, digest(out))


if __name__ == "__main__":
    assemble()
