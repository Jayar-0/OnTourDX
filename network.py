"""Collect the optional Valve networking runtime from the pinned NuGet redist."""
import hashlib
from pathlib import Path
import urllib.request
import zipfile
import shutil

NAME = 'gamenetworkingsockets.redist.1.6.0.nupkg'
URL = 'https://api.nuget.org/v3-flatcontainer/gamenetworkingsockets.redist/1.6.0/' + NAME
PIN = 'c53dda1b2dce2e1ff4592ce7317833e51a5f7c9a6ca3daeee9089b622f6f42b5'
STEAM_URL = ('https://raw.githubusercontent.com/rlabrecque/Steamworks.NET/'
             'ea51b029a5dbcb47a99d3c1fac930b811672ed32/com.rlabrecque.steamworks.net/Plugins/steam_api64.dll')
FILES = {
    'steam_api64.dll': 'e6d9bafb9a41e42fba7b21553db49f8719027af3f0deb23ff86cfc44d60e776d',
    'GameNetworkingSockets.dll': '18172797478fb2a6883b1239e4eba34b68ce4a772da6a5c85dba7e535d32d0d9',
    'libprotobuf.dll': '4371417f84ebc91787fa5070c198c905c9282aadc0ab9b667d7a641d0922f6c4',
    'libcrypto-3-x64.dll': 'd6a41672f2e9e3ad9c3f869d89a3d54afd188b0f804f93e1b25887a569b16e86',
    'abseil_dll.dll': '86a624249b03fcb014892d70654e489502cfa48803e41137dfb423366520ead0',
}

def digest(p):
    with p.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()

def collect(downloads, dest):
    path = downloads / NAME
    if not path.exists():
        with urllib.request.urlopen(URL, timeout=120) as src, path.open('wb') as out:
            shutil.copyfileobj(src, out)
    if digest(path) != PIN:
        raise ValueError('Invalid network runtime package')
    dest.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(path) as archive:
        for name in FILES:
            if name == 'steam_api64.dll':
                dll = downloads / name
                if not dll.exists():
                    with urllib.request.urlopen(STEAM_URL, timeout=60) as stream:
                        dll.write_bytes(stream.read())
                if digest(dll) != FILES[name]:
                    raise ValueError('Steam runtime hash mismatch')
                shutil.copyfile(dll, dest / name)
                continue
            (dest / name).write_bytes(archive.read('build/native/bin/x64/Release/' + name))
    if not valid(dest):
        raise ValueError('Incomplete network runtime')

def valid(folder):
    return all((folder / n).is_file() and digest(folder / n) == h for n,h in FILES.items())

def install(src, dest):
    if not valid(src):
        raise ValueError('Invalid network runtime')
    dest.mkdir(parents=True, exist_ok=True)
    for name, expected in FILES.items():
        target = dest / name
        if target.exists() and digest(target) == expected:
            continue
        temp = target.with_suffix('.new')
        shutil.copyfile(src / name, temp)
        temp.replace(target)
