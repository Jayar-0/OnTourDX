"""Linux test suite. No game file, Windows desktop, or sound card required."""
from pathlib import Path
import subprocess
import sys
import tempfile
ROOT = Path(__file__).resolve().parent
tests = sorted((ROOT / "source").glob("test_*.c"))
if not tests:
    sys.exit("Missing tests")
with tempfile.TemporaryDirectory() as tmp:
    for test in tests:
        binary = Path(tmp) / test.stem
        src = [test]
        if test.stem == "test_sound":
            src += [ROOT / "source" / "sound.c"]
        print(test.stem, flush=True)
        subprocess.run(["gcc", "-std=gnu11", "-O2", "-DDX_AUDIO_QA", "-ffunction-sections", "-fdata-sections",
                        *src, "-Wl,--gc-sections", "-o", binary, "-lpthread", "-lm", "-ldl"],
                       check=True, cwd=ROOT)
        subprocess.run([binary], check=True, cwd=ROOT)

subprocess.run([sys.executable, "test_update.py"], cwd=ROOT, check=True)
subprocess.run([sys.executable, "test_launcher.py"], cwd=ROOT, check=True)
