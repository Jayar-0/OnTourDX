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
