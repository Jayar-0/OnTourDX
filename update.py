"""User-initiated updates for the portable Windows launcher."""
import ctypes
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import urllib.parse
import urllib.request
import zipfile

VERSION = '1.4.1'
REPO = 'Jayar-0/OnTourDX'
API = 'https://api.github.com/repos/' + REPO + '/releases/latest'
HOME = Path(__file__).resolve().parents[1]
LIMIT = 512 * 1024**2
ROOT_FILES = {'recomplauncher.json', 'OnTourDX.exe', 'NOTICES.txt', 'START-HERE.txt', 'PLAY.txt', 'MULTIPLAYER.txt'}
DIRS = {'kit', 'licenses', 'runtime', 'packages'}


def trusted(url):
    u = urllib.parse.urlsplit(url)
    if u.scheme != 'https' or u.netloc not in {
        'api.github.com', 'github.com', 'release-assets.githubusercontent.com',
        'objects.githubusercontent.com', 'github-releases.githubusercontent.com'
    }:
        raise ValueError('Unexpected download location.')


class Redirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        trusted(newurl)
        return super().redirect_request(req, fp, code, msg, headers, newurl)


def fetch(url):
    trusted(url)
    req = urllib.request.Request(url, headers={'User-Agent': 'OnTourDX/' + VERSION})
    return urllib.request.build_opener(Redirect).open(req, timeout=30)


def choose(info):
    tag = info['tag_name']
    if info['draft'] or info['prerelease'] or not re.fullmatch(r'v[0-9]+\.[0-9]+\.[0-9]+', tag):
        raise ValueError('Expected a stable GitHub release.')
    if tuple(map(int, tag[1:].split('.'))) <= tuple(map(int, VERSION.split('.'))):
        return None
    name = f'OnTourDX-{tag}-Windows-x64-Setup.zip'
    url = f'https://github.com/{REPO}/releases/download/{tag}/{name}'
    for a in info['assets']:
        if a['name'] == name and a['browser_download_url'] == url and a['state'] == 'uploaded':
            if 0 < a['size'] <= LIMIT and re.fullmatch('sha256:[0-9a-f]{64}', a.get('digest') or ''):
                return tag, url, a['size'], a['digest'][7:]
    raise ValueError('No complete Windows setup with a GitHub checksum was found.')


def download(url, size, digest, path):
    h = hashlib.sha256()
    count = 0
    with fetch(url) as stream, path.open('xb') as out:
        while data := stream.read(512 * 1024):
            count += len(data)
            if count > size:
                raise ValueError('Unexpected download size.')
            h.update(data)
            out.write(data)
            print(f'\rDownloading   {100 * count // size}%', end='', flush=True)
    if count != size or h.hexdigest() != digest:
        raise ValueError('Download failed verification. Try again.')


def unpack(archive, stage):
    seen = set()
    with zipfile.ZipFile(archive) as z:
        if len(z.infolist()) > 5000 or sum(m.file_size for m in z.infolist()) > 3 * LIMIT:
            raise ValueError('Unexpected archive size.')
        for m in z.infolist():
            if m.is_dir():
                continue
            root, *parts = m.filename.split('/')
            if (root != 'OnTourDX' or not parts or
                    (parts[0] not in DIRS and '/'.join(parts) not in ROOT_FILES) or
                    any(not p or p in ('.', '..') or p.endswith((' ', '.')) or
                        re.search(r'[\\:<>|?*"\x00-\x1f]', p) or
                        re.fullmatch(r'(?i)(con|prn|aux|nul|com[0-9]|lpt[0-9])', p.split('.')[0])
                        for p in parts) or (m.external_attr >> 28) == 10):
                raise ValueError('Invalid setup path.')
            key = '/'.join(parts).casefold()
            if key in seen or key.endswith(('.sav', '.nds', '.plays')):
                raise ValueError('Unsafe or duplicate file.')
            seen.add(key)
            target = stage.joinpath(*parts)
            target.parent.mkdir(parents=True, exist_ok=True)
            with z.open(m) as src, target.open('xb') as out:
                shutil.copyfileobj(src, out)
    required = ['OnTourDX.exe', 'kit/update.py', 'kit/prepare.py', 'runtime/python.exe', 'kit/build.py']
    if not all((stage / n).is_file() for n in required) or not list((stage / 'packages').glob('*.whl')):
        raise ValueError('Incomplete setup.')


def install(stage, home, backup):
    changes = []
    for file in stage.rglob('*'):
        if not file.is_file():
            continue
        rel = file.relative_to(stage)
        dest = home / rel
        if any(p.is_symlink() or getattr(p, 'is_junction', lambda: False)()
               for p in (dest, *dest.parents) if p.is_relative_to(home)):
            raise ValueError('Linked installation path.')
        if dest.exists() and dest.stat().st_size == file.stat().st_size:
            with dest.open('rb') as a, file.open('rb') as b:
                if hashlib.file_digest(a, 'sha256').digest() == hashlib.file_digest(b, 'sha256').digest():
                    continue
        if rel.parts[0] == 'runtime':
            raise ValueError('The Python runtime changed. Extract the full setup in a new folder.')
        changes.append((file, dest, backup / rel))
    moved = []
    try:
        for file, dest, old in changes:
            dest.parent.mkdir(parents=True, exist_ok=True)
            old.parent.mkdir(parents=True, exist_ok=True)
            if dest.exists():
                if not dest.is_file():
                    raise ValueError('A directory blocks the update.')
                dest.replace(old)
            moved.append((dest, old))
            file.replace(dest)
    except Exception:
        for dest, old in reversed(moved):
            if old.exists():
                old.replace(dest)
            else:
                dest.unlink(missing_ok=True)
        raise


def prompt(text, ask=False):
    return ctypes.windll.user32.MessageBoxW(None, text, 'On Tour DX updates',
                                          0x10000 | (0x124 if ask else 0x40)) == 6


def check():
    print('Checking GitHub for On Tour DX updates...', flush=True)
    with fetch(API) as response:
        offer = choose(json.loads(response.read(2**20)))
    if not offer:
        prompt(f'On Tour DX {VERSION} is up to date.')
        return
    tag, url, size, digest = offer
    if not prompt(f'Install On Tour DX {tag} from GitHub?\n\nCurrent version   {VERSION}\nDownload   {size / 2**20:.0f} MB\n\nThe launcher will rebuild once. Saves and settings stay in place.', True):
        return
    tmp = Path(tempfile.mkdtemp(prefix='.dx-update-', dir=HOME))
    try:
        download(url, size, digest, tmp / 'setup.zip')
        print('\nChecking setup and installing...', flush=True)
        unpack(tmp / 'setup.zip', tmp / 'stage')
        install(tmp / 'stage', HOME, tmp / 'backup')
    except Exception:
        if (tmp / 'backup').exists() and any(p.is_file() for p in (tmp / 'backup').rglob('*')):
            raise RuntimeError(f'Recovery files retained in {tmp}. Close the game and restore the backup.') from None
        shutil.rmtree(tmp, ignore_errors=True)
        raise
    shutil.rmtree(tmp, ignore_errors=True)
    prompt(f'Installed {tag}. Allow setup to finish when the launcher reopens.')


if __name__ == '__main__':
    if os.environ.get('RECOMPLAUNCHER') == '1':
        raise SystemExit(0)
    import time
    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    kernel.CreateMutexW.restype = ctypes.c_void_p
    kernel.CloseHandle.argtypes = [ctypes.c_void_p]
    for _ in range(50):
        lock = kernel.CreateMutexW(None, False, 'Local\\OnTourDXSetup100')
        if not lock:
            raise SystemExit('Cannot lock setup.')
        if ctypes.get_last_error() != 183:
            break
        kernel.CloseHandle(lock)
        time.sleep(.1)
    else:
        prompt('Close the other launcher before updating.')
        raise SystemExit(1)
    try:
        check()
    except RuntimeError as e:
        prompt(str(e))
        raise SystemExit(1)
    except Exception as e:
        prompt(f'Update could not finish.\n\n{e}\n\nTry again later or download the full setup from GitHub.')
    finally:
        kernel.CloseHandle(lock)
    subprocess.Popen([str(HOME / 'OnTourDX.exe')], cwd=HOME, close_fds=True)
