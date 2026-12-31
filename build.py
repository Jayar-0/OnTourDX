"""Build On Tour DX 1.4.2 locally with a US YGHE input."""
from pathlib import Path
import argparse
import hashlib
import shutil
import subprocess
import sys
import zlib

ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "source"
TOOLS = ROOT / "tools"
ZIG = [sys.executable, "-m", "ziglang"]
CC = ZIG + ["cc", "-target", "x86_64-windows-gnu"]
LIBS = ["-lshell32", "-lcomdlg32", "-lgdi32", "-luser32", "-lwinmm",
        "-lxinput1_4", "-lopengl32", "-lole32", "-lm"]
TRANSLATORS = ["boot", "arena", "peer", "ipc", "initgen", "path16", "maingen", "aot"]
GENERATED = ["boot.h", "arena.h", "peer.h", "ipc.h", "init.h", "main.h",
             "service.h", "engine.s"]


# The GUI launcher has no console. Its standard handles may be invalid for
# child processes even when Python's own log writes work.
BUILD_LOG = None


def run(args, cwd):
    print(">", " ".join(map(str, args)), flush=True)
    options = {}
    if BUILD_LOG is not None:
        options.update(stdin=subprocess.DEVNULL, stdout=BUILD_LOG, stderr=subprocess.STDOUT)
        if sys.platform == "win32":
            options["creationflags"] = subprocess.CREATE_NO_WINDOW
    subprocess.run(list(map(str, args)), cwd=cwd, check=True, **options)


def rom_digest(rom):
    with rom.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def validate(rom):
    if not __debug__:
        raise SystemExit("Use Python without -O. Translation requires runtime checks.")
    if rom.stat().st_size != 134217728 or rom_digest(rom) != (
        "95059da144290fa05abffd49f5ec8e24128943fbf63ab884fc26f1cd48bece20"
    ):
        raise SystemExit("This build requires an unmodified US YGHE input.")

def translate(rom, build, progress=None):
    validate(rom)
    for index, script in enumerate(TRANSLATORS):
        if progress:
            progress([12, 14, 16, 18, 20, 25, 49, 55][index], "Translating game code")
        args = [sys.executable, "-B", "-X", "utf8"]
        if progress:
            # The isolated Windows runtime has no automatic script path.
            args += [ROOT / "worker.py"]
        args += [TOOLS / (script + ".py")]
        if script != "maingen":
            args.append(rom)
        run(args, build)
    if not all((build / name).is_file() for name in GENERATED):
        raise SystemExit("Local translation incomplete.")


def build_app(rom, logo=None, verify=False, *, local=None, progress=None):
    flavor = "private"
    output = ROOT / "dist" / flavor
    build = ROOT / "build" / flavor
    if local is not None:
        output = local / "output"
        build = local / "work"
    build.mkdir(parents=True, exist_ok=True)
    output.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(ROOT / "art" / "version.rc", build / "version.rc")
    obj = ["sound.obj", "version.res"]
    flags = []
    if not logo:
        data = zlib.decompress((ROOT / "art/launcher.zlib").read_bytes())
        if len(data) != 1024*988*4:
            raise ValueError("Unexpected DX logo dimensions")
        (build / "dx.bgra").write_bytes(data)
        flags.append("-DDX_LAUNCHER_LOGO")
        shutil.copyfile(ROOT / "art/mark.ico", build / "mark.ico")
        with (build / "version.rc").open("a") as rc:
            rc.write('\n1 ICON "mark.ico"\n')
    if logo:
        if logo.stat().st_size != 1024*988*4:
            raise SystemExit("A private logo requires --rom and a 1024 x 988 raw BGRA file.")
        shutil.copyfile(logo, build / "dx.bgra")
        flags.append("-DDX_PRIVATE_LOGO")
        converter = shutil.which("magick") or shutil.which("convert")
        if converter:
            run([converter, "-size", "1024x988", "-depth", "8", "bgra:dx.bgra",
                 "-gravity", "center", "-background", "none", "-extent", "1024x1024",
                 "-define", "icon:auto-resize=256,128,64,48,32,24,16", "mark.ico"], build)
            with (build / "version.rc").open("a") as rc:
                rc.write('\n1 ICON "mark.ico"\n')
    translate(rom, build, progress)
    if progress: progress(63, 'Assembling translated code')
    run(CC + ["-c", "engine.s", "-o", "engine.obj"], build)
    # Preprocess the local translation without path-bearing line markers.
    # Keep the compiler's runtime checks and use a project-local filename.
    run(CC + ["-O0", "-I.", "-I", SOURCE, "-E", "-P", SOURCE / "startup.c",
              "-o", "boot-flat.c"], build)
    run(CC + ["-O0", "-g0", "-Wno-ignored-attributes", "-Wno-missing-declarations",
              "-c", "boot-flat.c", "-o", "boot.obj"], build)
    obj += ["engine.obj", "boot.obj"]
    if progress: progress(74, 'Compiling audio')
    run(ZIG + ["rc", "/fo", "version.res", "version.rc"], build)
    run(CC + ["-O2", "-c", SOURCE / "sound.c", "-o", "sound.obj"], build)
    if progress: progress(92, 'Linking On Tour DX')
    exe = output / "OnTourDX.exe"
    run(CC + ["-O2", "-s", "-municode", "-Wl,--subsystem,windows", *flags,
              SOURCE / "runtime.c", *obj, *LIBS, "-o", exe], build)
    for name in ["PLAY.txt", "NOTICES.txt"]:
        shutil.copyfile(ROOT / name, output / name)
    print("Built", exe, flush=True)
    if verify:
        run(["gcc", "-O0", "-I.", "-I", SOURCE, "-c", SOURCE / "startup.c", "-o", "boot.o"], build)
        run(["gcc", "-c", "engine.s", "-o", "engine.o"], build)
        run(["gcc", "-O2", *flags, SOURCE / "runtime.c", "boot.o", "engine.o", "-o", "regression", "-lm"], build)
        run([build / "regression", rom], build)
        for row in (SOURCE / "expected.sha256").read_text().splitlines():
            digest, name = row.split()
            if name == "frame2200.raw" and not logo:
                continue  # The private DX title overlay is optional.
            if hashlib.sha256((build / name).read_bytes()).hexdigest() != digest:
                raise SystemExit("Frame mismatch: " + name)
            print("PASS", name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", type=Path, required=True, help="Build a private local version using a US YGHE cartridge dump.")
    parser.add_argument("--logo", type=Path, help="Optional private BGRA title overlay.")
    parser.add_argument("--verify", action="store_true", help="Run the original-game Linux x64 regression test.")
    options = parser.parse_args()
    build_app(options.rom.resolve(),
              options.logo.resolve() if options.logo else None, options.verify)
