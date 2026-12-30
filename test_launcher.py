"""Offline managed setup checks, with synthetic input and a fake compiler."""
from pathlib import Path
from unittest.mock import patch
import json, os, subprocess, sys, tempfile, zipfile
import prepare as p

def check(rom):
    if rom.read_bytes() != b'valid':
        raise SystemExit('wrong cartridge')

def compile_stub(rom, local, progress):
    out = local / 'output'
    out.mkdir()
    (out / 'OnTourDX.exe').write_bytes(b'MZ' + bytes(1000000))

with tempfile.TemporaryDirectory() as folder:
    data = Path(folder) / 'two words'
    os.environ.update(RECOMPLAUNCHER='1',RECOMPLAUNCHER_DATA=str(data))
    subprocess.run([sys.executable,'update.py'],check=True,timeout=10)
    cache = data / 'cache/LocalBuild'
    stage = cache / 'staging'
    stage.mkdir(parents=True)
    (stage / 'leftover').touch()
    bad = data/'wrong.nds'
    bad.write_bytes(b'wrong')
    run = subprocess.run([sys.executable,'prepare.py','--prepare','--game='+str(bad)],capture_output=True)
    assert run.returncode == 2 and b'wrong-input game ' in run.stdout and not stage.exists()
    game = data/'game/YGHE.nds'
    game.write_bytes(b'valid')
    events = []
    with patch.object(p.build,'validate',check), patch.object(p.network,'install'), patch.object(p,'unpack'), patch.object(p.build,'build_app',compile_stub), patch.object(p,'fingerprint',return_value='first') as fingerprint:
        assert p.easy_setup(data,'',events.append)==0
        assert p.easy_setup(data,'',events.append)==0 and events[-1]=='progress 1 Already built'
        fingerprint.return_value='second'
        with patch.object(p.build,'build_app',side_effect=OSError('fail')):
            assert p.easy_setup(data,'',events.append)!=0
            assert not (cache/'build.json').exists()
        assert p.easy_setup(data,'',events.append)==0 and p.cached(cache,'second')
        assert game.read_bytes()==b'valid'
    archive=data/'bad.zip'
    with zipfile.ZipFile(archive,'w') as z:
        z.writestr('../wrong.nds',b'empty')
    assert p.easy_setup(data,str(archive),events.append)==2 and game.read_bytes()==b'valid'
    print('PASS managed setup, invalid input, cancelled staging, cache hit, rebuild, recovery and updater guard')
