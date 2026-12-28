# Local build and checks

Use Linux x86-64 with Python 3.12, venv and GCC. Extract the source into a new directory. Run these commands from the project root.

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements.txt
python test.py
python build.py --rom "/path/to/your/game.nds" --verify
```

The build checks the input hash before translating. It writes generated files under build/private and the Windows app under dist/private. Copy the dist/private folder to Windows. Select the same game file at launch.

The optional --logo flag accepts a private 1024 × 988 BGRA file for the launcher and title screen. Install ImageMagick to also generate the Windows icon. Without a logo, the launcher uses plain text. The title frame check assumes the original DX logo.

CI runs unit tests and compiles the Windows runtime objects without a game file. For a release, also test device selection, stereo output, tap timing, saving and reopening a career on Windows.

Before pushing, run python check_source.py in the Git checkout and review git diff --cached. Keep personal files and local build output outside version control.

## Package the public Windows launcher

From the source root with the dependencies installed, run `python package.py`.
This step uses no game input. It fetches pinned CPython, Zig, Capstone and Unicorn
packages into `build/downloads`, verifies the file digests, compiles the native
setup window and assembles the allowlisted project files. The offline ZIP is
written to `dist/OnTourDX-v1.0.0-Windows-x64-Setup.zip`. Upload that ZIP as
a GitHub release asset. Never upload dist/private, LocalBuild or a game dump.

Test on Windows before publishing. Extract to a fresh directory, turn off
network access and select a valid dump. Confirm the game launches, play a song,
verify stereo output and reopen a saved career. Launch again to check cache
reuse and hold Shift during launch to test a rebuild. The launcher is unsigned.
The developer logo option applies only to a manual private build.
