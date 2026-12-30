"""Exercise a packaged Windows Python and compiler without any game input."""
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

app = Path(sys.executable).parent.parent
sys.path.insert(0, str(app / "kit"))
import prepare

with tempfile.TemporaryDirectory() as name:
    root = Path(name)
    tools = root / "packages"
    prepare.unpack(app / "packages", tools, print)
    # Windows keeps loaded DLLs locked until the importing process exits.
    subprocess.run([sys.executable, "-I", "-B", "-c", """
import sys
sys.path.insert(0, sys.argv[1])
import capstone
import unicorn
assert capstone.cs_version()[:2] == (5, 0)
assert unicorn.uc_version()[0] == 2
""", tools], check=True, timeout=60)
    # Simulate a GUI parent with no standard input. The launcher must
    # supply fresh handles to the Python translator and the compiler.
    probe = root / "check_handles.py"
    probe.write_text("""import ctypes, sys
from pathlib import Path
sys.path.insert(0,sys.argv[1])
import build
ctypes.windll.kernel32.SetStdHandle(-10, None)
with Path("child.log").open("w", encoding="utf8") as log:
    build.BUILD_LOG = log
    build.run([sys.executable,"-c","import sys; assert not sys.stdin.read(); print('stdout-ok'); print('stderr-ok',file=sys.stderr)"], Path.cwd())
    build.run([sys.argv[2], "version"], Path.cwd())
""",encoding="utf8")
    subprocess.run([sys.executable,"-I","-B",probe,app/"kit",tools/"ziglang/zig.exe"],
                   cwd=root,stdin=subprocess.DEVNULL,capture_output=True,
                   creationflags=subprocess.CREATE_NO_WINDOW,check=True)
    log=(root/"child.log").read_text(encoding="utf8")
    assert all(x in log.splitlines() for x in ("stdout-ok","stderr-ok","0.13.0"))
    zig = tools / "ziglang/zig.exe"
    src = app / "kit/source"
    for f in ("runtime.c", "sound.c"):
        subprocess.run([zig, "cc", "-target", "x86_64-windows-gnu", "-O2", "-c", src / f,
                        "-o", root / (f + ".obj")], check=True, cwd=root)
    fake = root / "bad input.nds"
    fake.write_bytes(b"invalid")
    run = subprocess.run([sys.executable, "-I", "-B", "-X", "utf8", app / "kit/prepare.py",
                          fake, root], capture_output=True)
    assert run.returncode == 2 and run.stdout == bytes([1]), (run.returncode, run.stderr)
    manifest = json.loads((app / "recomplauncher.json").read_text(encoding="utf8"))
    env = dict(os.environ, RECOMPLAUNCHER="1", RECOMPLAUNCHER_DATA=str(root / "managed data"))
    for phase, code in (("prepare", 2), ("start", 20)):
        entry = manifest[phase]
        args = [a.replace("{input:game}", str(fake)) for a in entry["args"]]
        run = subprocess.run([app / entry["program"][0], *args], env=env,
                             capture_output=True, timeout=30)
        assert run.returncode == code, (run.returncode, run.stdout, run.stderr)
        if phase == "prepare":
            assert b"wrong-input game " in run.stdout
    print("Windows toolchain, standalone input and RecompLauncher checks passed")
