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
written to `dist/OnTourDX-v1.4.2-Windows-x64-Setup.zip`. Upload that ZIP as
a GitHub release asset. Never upload dist/private, LocalBuild or a game dump.

Test on Windows before publishing. Extract to a fresh directory, turn off
network access and select a valid dump. Confirm the game launches, play a song,
verify stereo output and reopen a saved career. Launch again to check cache
reuse and hold Shift during launch to test a rebuild. The launcher is unsigned.
The developer logo option applies only to a manual private build.

The bundled launcher logo uses zlib-compressed BGRA pixels in art/launcher.zlib.
The optional --logo also replaces the title overlay for private builds.

Test Vulkan on Linux with a driver supporting VK_EXT_headless_surface.
Run `gcc -O2 -ffunction-sections -fdata-sections source/qa_vulkan.c -Wl,--gc-sections -lm -ldl -o /tmp/dxvk && /tmp/dxvk`.
For the missing-driver test run `VK_DRIVER_FILES=/nonexistent /tmp/dxvk missing`.
On Windows verify windowed and borderless display, dual screens, solo view,
filtering and transitions between native and HD stage resolutions.

Vulkan uses a compute shader for the two capture passes and LCD composition.
After editing source/stage.comp run `python shader.py` with glslangValidator
on PATH. Commit the generated source/stage_spv.h for offline builds.

## Direct networking

The package builder downloads the pinned GameNetworkingSockets.redist NuGet package during packaging. Only the four allowlisted x64 release DLLs go into kit/network. The offline setup verifies them before copying to LocalBuild/network. For a standalone developer build, run network.collect with an existing downloads directory and the network subdirectory beside the game EXE. Keep the license files with the DLLs.

For a loopback test compile source/qa_direct.c with gcc and -ldl on Linux and expose libGameNetworkingSockets.so on the library path. Run one process with argument host, the other with join. Both should send and receive 100 messages. Pass different test codes as the second arguments to check rejection. The same test builds with zig cc on Windows using the packaged network folder. Run with two fresh profiles and verify lobby, Ready, score updates, song end and reconnect manually before promoting this beta.

## Private Steam test

The test connection uses SteamNetworkingMessages on a dedicated channel with a selected Steam friend. It loads the pinned Valve API DLL only when Load friends is selected. The test App ID is confined to the game process. For a public Steam build replace the test configuration in source/steam_peer.h with your assigned App ID and use the authorized runtime for that build. Do not publish this private test as a Steam product. Steam client invites are not handled. Run test.py for simulated peer checks. Verify live pairing, disconnect, gameplay and score synchronization on two different Windows PCs before release.

## Publishing compatible updates

Use a stable vMAJOR.MINOR.PATCH tag, mark the release Latest and attach
OnTourDX-vMAJOR.MINOR.PATCH-Windows-x64-Setup.zip with the OnTourDX root.
Keep update.py VERSION, the version resource, UI and package name in sync.
The updater requires the uploaded asset's GitHub SHA-256 digest.
Run python test.py before packaging. Use a full setup for runtime changes.

## RecompLauncher

Keep the format 1 profile beside OnTourDX.exe in the portable folder. Validate it against [the upstream schema](https://github.com/elripalda/RecompLauncher/blob/main/docs/recomplauncher.schema.json) and test the extracted ZIP in RecompLauncher before publishing. The only shipped target is Windows x64. The managed process inherits RECOMPLAUNCHER=1 and an absolute RECOMPLAUNCHER_DATA directory.

1. Run OnTourDX.exe with `--prepare "--game=<absolute path>"`. Expect UTF-8 progress lines, exit 0 and every file in `prepare.done`. A wrong cartridge must produce `wrong-input game` and exit 2. The US release has ID YGHE, size 134217728 and CRC32 ef72ced6. The builder checks the full SHA-256.
2. Repeat with just `--prepare`. The saved game/YGHE.nds lets a new kit rebuild offline. An unchanged kit should report Already built. Cancel a build and retry to check staging cleanup. Logs rotate under logs/ and the private output stays under cache/LocalBuild/.
3. Test `--play` for direct launch and `--play --menu` for multiplayer setup. Confirm a changed setting persists in OnTourPC/display.ini, profile progress under OnTourPC/Saves survives an update and the standalone updater is hidden.
4. Clear the launcher environment and run OnTourDX.exe with no arguments. Verify the standalone picker, menu, update command and original profile folder. Never publish the data directory.

The Windows CI smoke test uses a synthetic invalid file. Successful game builds require a private cartridge dump.
