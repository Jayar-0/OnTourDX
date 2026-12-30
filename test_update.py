"""Offline checks for release selection, package validation and rollback."""
import hashlib
import io
from pathlib import Path
import tempfile
from unittest.mock import patch
import zipfile

import update as u

def rejects(fn):
    try:
        fn()
    except (ValueError, OSError):
        return
    raise AssertionError("Expected rejection")

def release(tag):
    name = 'OnTourDX-' + tag + '-Windows-x64-Setup.zip'
    url = f'https://github.com/{u.REPO}/releases/download/{tag}/{name}'
    return dict(draft=False, prerelease=False, tag_name=tag, assets=[
        dict(name=name, size=5, digest='sha256:' + '1'*64,
             browser_download_url=url, state='uploaded')])

assert u.choose(release('v1.2.1')) is None
assert u.choose(release('v'+u.VERSION)) is None
assert u.choose(release('v1.10.0'))[0] == 'v1.10.0'
for flag in ('draft', 'prerelease'):
    rejects(lambda: u.choose(dict(release('v1.10.0'), **{flag:True})))
for key, val in [('digest',None), ('browser_download_url','https://example.org/x'),('state','new')]:
    bad = release('v1.10.0')
    bad['assets'][0][key] = val
    rejects(lambda: u.choose(bad))
rejects(lambda: u.trusted('https://github.com.evil.example'))
rejects(lambda: u.trusted('http://github.com'))
with tempfile.TemporaryDirectory() as folder:
    base = Path(folder)
    for i,(size,sha) in enumerate([(4,'0'*64),(6,'0'*64),(5,'1'*64)]):
        with patch.object(u,'fetch',return_value=io.BytesIO(b'hello')):
            rejects(lambda:u.download('url', size, sha, base/str(i)))
    files = ['kit/build.py','kit/prepare.py','kit/update.py','runtime/python.exe','OnTourDX.exe','packages/test.whl']
    for i,extra in enumerate(['kit/../other','kit/x:y','kit/TEST.sav','kit/a\\b','KIT/BUILD.PY','kit/con.txt','kit/BUILD.PY',None]):
        archive = base/'setup.zip'
        with zipfile.ZipFile(archive,'w') as z:
            for name in files + ([extra] if extra else []):
                z.writestr('OnTourDX/'+name, b'new')
        stage = base/f'stage{i}'
        if extra:
            rejects(lambda:u.unpack(archive,stage))
    u.unpack(archive,stage)
    home = base/'home'
    for name in files:
        p = home/name
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(b'new' if name.startswith('runtime') else b'old')
    (home/'test.sav').write_bytes(b'save')
    snapshot = lambda:{f:f.read_bytes() for f in home.rglob('*') if f.is_file()}
    old = snapshot()
    replace = Path.replace
    count = 0
    def fail(self,dest):
        global count
        if self.is_relative_to(stage):
            count += 1
            if count == 3:
                raise PermissionError('locked file')
        return replace(self,dest)
    with patch.object(Path,'replace',fail):
        rejects(lambda:u.install(stage,home,base/'backup'))
    assert count==3 and snapshot()==old
    u.unpack(archive,base/'retry')
    u.install(base/'retry',home,base/'backup2')
    assert all((home/name).read_bytes()==b'new' for name in files)
    assert (home/'test.sav').read_bytes()==b'save'
print('PASS updater checks and rollback')
