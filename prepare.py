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
import network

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
    network.install(KIT / "network", cache / "network")
    if not force and cached(cache, key):
        progress(100, 'Starting cached build')
        return 0
    if shutil.disk_usage(cache).free < 2 * 1024**3:
        return 3
    (cache / 'build.json').unlink(missing_ok=True)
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
        if sys.argv[1:2] == ['--prepare']:
            progress(100, 'Ready')
        return 0
    finally:
        shutil.rmtree(stage, ignore_errors=True)


def keep_copy(source, folder):
    """Store exactly one verified cartridge, never arbitrary archive paths."""
    folder.mkdir(parents=True, exist_ok=True)
    dest, tmp = folder / 'YGHE.nds', folder / 'import.tmp'
    tmp.unlink(missing_ok=True)
    if not source or Path(source).resolve() == dest.resolve():
        build.validate(dest)
        return dest
    path = Path(source)
    try:
        if path.suffix.lower() == '.zip':
            with zipfile.ZipFile(path) as z:
                games = [m for m in z.infolist() if m.filename.lower().endswith('.nds')]
                if len(games) != 1 or games[0].file_size != 134217728 or games[0].flag_bits & 1:
                    raise ValueError('Choose a ZIP with one unencrypted US .nds file.')
                with z.open(games[0]) as src, tmp.open('xb') as out:
                    shutil.copyfileobj(src, out)
        elif path.suffix.lower() == '.nds' and path.stat().st_size == 134217728:
            shutil.copyfile(path, tmp)
        else:
            raise ValueError('Choose a 128 MiB US YGHE .nds or a ZIP containing one.')
        build.validate(tmp)
        os.replace(tmp, dest)
    finally:
        tmp.unlink(missing_ok=True)
    return dest


def easy_setup(data, source, report):
    cache = data / 'cache' / 'LocalBuild'
    cache.mkdir(parents=True, exist_ok=True)
    logs = data / 'logs'
    logs.mkdir(exist_ok=True)
    for n in (2, 1, 0):
        prev = logs / ('build.log' if not n else f'build-{n}.log')
        if prev.exists():
            prev.replace(logs / f'build-{n+1}.log')
    # Cancel can kill Python before a finally block runs.
    stage = cache / 'staging'
    if stage.exists():
        shutil.rmtree(stage)
    with (logs / 'build.log').open('w', encoding='utf-8', buffering=1) as log:
        def progress(value, label):
            if value == 100:
                report('progress 1 Already built' if label == 'Starting cached build' else 'progress 1 Ready')
            else:
                report(f'progress {value / 100:g} {label}')
            print(label, file=log)
        with redirect_stdout(log), redirect_stderr(log):
            build.BUILD_LOG = log
            try:
                progress(1, 'Checking US YGHE copy')
                try:
                    rom = keep_copy(source, data / 'game')
                except (SystemExit, ValueError, FileNotFoundError, IsADirectoryError,
                        zipfile.BadZipFile, NotImplementedError):
                    report('wrong-input game Select the original US YGHE .nds (128 MiB), or a ZIP with just that game.')
                    return 2
                code = prepare(rom, cache, progress)
                if code:
                    report({2: 'wrong-input game Select the original US YGHE .nds.',
                            3: 'Free at least 2 GB on the game drive and retry.',
                            4: 'Missing or damaged build tools. Reinstall the Windows ZIP.'}.get(code, 'Check logs/build.log.'))
                return code
            except (Exception, SystemExit) as exc:
                traceback.print_exc()
                report(f'Build failed ({type(exc).__name__}). Check logs/build.log and try setup again.')
                return 21
            finally:
                build.BUILD_LOG = None


def managed_main():
    channel = sys.stdout
    def report(line):
        if channel:
            print(line, file=channel, flush=True)
    root = os.environ.get('RECOMPLAUNCHER_DATA')
    if not root:
        report('Missing RECOMPLAUNCHER_DATA. Launch setup from RecompLauncher.')
        return 21
    arg = next((a[7:] for a in sys.argv[2:] if a.startswith('--game=')), '')
    try:
        return easy_setup(Path(root), arg, report)
    except OSError:
        report('Cannot write setup files. Check free space and folder permissions.')
        return 21


def main():
    if sys.argv[1:2] == ['--prepare']:
        return managed_main()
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
