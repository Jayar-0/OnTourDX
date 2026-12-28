"""Offline first-run builder. The native launcher owns the UI and launches the game."""
from pathlib import Path
from contextlib import redirect_stdout, redirect_stderr
import hashlib
import json
import os
import shutil
import sys
import traceback
import zipfile

KIT = Path(__file__).resolve().parent
sys.path.insert(0, str(KIT))
import build

WHEELS = {
    'ziglang-0.13.0-py3-none-win_amd64.whl': 'b64b2aa936ebbfeecfbb2611df331a5474edebe1246b98c2f56d6ae4d58b71fc',
    'capstone-5.0.6-py3-none-win_amd64.whl': '761c3deae00b22ac697081cdae1383bb90659dd0d79387a09cf5bdbb22b17064',
    'unicorn-2.1.4-cp37-abi3-win_amd64.whl': 'd7107500c64ce5c168fbff6bef9485b5db1350050036f4cea568650cf8bdbdf5',
}


def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def fingerprint(kit):
    h = hashlib.sha256()
    for p in sorted(kit.rglob('*')):
        if p.is_file() and '__pycache__' not in p.parts:
            h.update(p.relative_to(kit).as_posix().encode('utf-8') + b'\0')
            h.update(digest(p).encode('ascii'))
    return h.hexdigest()


def cached(cache, key):
    try:
        info = json.loads((cache / 'build.json').read_text('ascii'))
        return info['kit'] == key and info['exe'] == digest(cache / 'OnTourDX.exe')
    except (OSError, ValueError, KeyError, TypeError):
        return False


def unpack(folder, dest, progress):
    for idx, (name, sha) in enumerate(WHEELS.items()):
        progress(4 + idx * 2, 'Checking ' + name)
        wheel = folder / name
        if digest(wheel) != sha:
            raise ValueError('Damaged tool package: ' + name)
        with zipfile.ZipFile(wheel) as z:
            z.extractall(dest)


def prepare(rom, cache, progress, force=False):
    progress(1, 'Checking game file')
    try:
        if rom.suffix.lower() != '.nds':
            return 2
        build.validate(rom)
    except (SystemExit, OSError):
        return 2
    key = fingerprint(KIT)
    if not force and cached(cache, key):
        progress(100, 'Starting cached build')
        return 0
    if shutil.disk_usage(cache).free < 2 * 1024**3:
        return 3
    # Only this app's staging tree is disposable. Saves are in a separate folder.
    stage = cache / 'staging'
    if stage.exists():
        shutil.rmtree(stage)
    stage.mkdir()
    try:
        if os.name == 'nt':
            try:
                unpack(KIT.parent / 'packages', stage / 'packages', progress)
            except (FileNotFoundError, ValueError, zipfile.BadZipFile):
                traceback.print_exc()
                return 4
            zig = str(stage / 'packages' / 'ziglang' / 'zig.exe')
            build.ZIG[:] = [zig]
            build.CC[:] = [zig, 'cc', '-target', 'x86_64-windows-gnu']
            os.environ['ZIG_GLOBAL_CACHE_DIR'] = str(stage / 'zcache')
            os.environ['ZIG_LOCAL_CACHE_DIR'] = str(stage / 'local')
        build.build_app(rom, local=stage, progress=progress)
        exe = stage / 'output' / 'OnTourDX.exe'
        with exe.open('rb') as f:
            if f.read(2) != b'MZ' or exe.stat().st_size < 1000000:
                raise ValueError('Incomplete build')
        progress(98, 'Saving build')
        stamp = stage / 'stamp'
        stamp.write_text(json.dumps({'kit': key, 'exe': digest(exe)}), encoding='ascii')
        os.replace(exe, cache / 'OnTourDX.exe')
        os.replace(stamp, cache / 'build.json')
        return 0
    finally:
        shutil.rmtree(stage, ignore_errors=True)


def main():
    rom, cache = map(Path, sys.argv[1:3])
    # The original output stream is the native progress pipe. Leave its
    # descriptor alone. All translator and compiler output uses a real file.
    channel = sys.stdout.buffer
    with (cache / 'build.log').open('w', encoding='utf-8', buffering=1) as log:
        def progress(value, label):
            channel.write(bytes([value]))
            channel.flush()
            print(label, flush=True)
        with redirect_stdout(log), redirect_stderr(log):
            build.BUILD_LOG = log
            try:
                return prepare(rom, cache, progress, '--rebuild' in sys.argv[3:])
            except Exception as exc:
                traceback.print_exc()
                print(f"Setup stopped. {type(exc).__name__} {exc}", flush=True)
                return 5
            finally:
                build.BUILD_LOG = None


if __name__ == '__main__':
    sys.exit(main())
