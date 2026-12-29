"""Catch accidentally tracked private inputs and build products before publishing."""
from pathlib import Path, PurePosixPath
import subprocess
import sys

root = Path(__file__).resolve().parent
files = subprocess.check_output(["git", "ls-files", "-z"], cwd=root).decode().split("\0")
deny = set(".nds .sav .bak .plays .lock .bin .dat .ini .raw .obj .o .pdb .exe .dll .res .zip .7z .tmp .log .mp4 .wav .ogg .flac .mp3 .mid .midi .chart .s .bgra .pyc".split())
generated = set("boot.h arena.h init.h ipc.h peer.h main.h service.h flow14.json flow16.json".split())
assets = {"art/version.rc", "art/mark.ico", "art/launcher.zlib"}
private = []
for file in filter(None, files):
    path = PurePosixPath(file.lower())
    if file in assets:
        continue
    if (path.suffix in deny or path.name in generated or path.parts[0] in
        {"songs", "saves", "build", "dist", "upload", "backups"}):
        private.append(file)
if private:
    print("Review and untrack these files before publishing:")
    print(*private, sep="\n")
    sys.exit(1)
if assets.difference(files):
    sys.exit("Missing Windows version resource.")
print("PASS tracked file names. Review git diff --cached for private content as well.")
