<p align="center">
  <img src="OnTourDX-logo.png" width="220" alt="Guitar Hero: On Tour DX">
</p>

<h1 align="center">Guitar Hero: On Tour DX</h1>

<p align="center">
  Play the Nintendo DS original on Windows with a guitar controller or keyboard.
</p>

<p align="center">
  <a href="https://github.com/Jayar-0/OnTourDX/releases/latest"><img src="https://img.shields.io/github/v/release/Jayar-0/OnTourDX?style=for-the-badge&amp;label=Windows%20x64&amp;color=ed4825&amp;logo=github" alt="Download the latest Windows x64 release"></a>
  <a href="https://recomplauncher.com/game/ontourdx"><img src="https://img.shields.io/badge/Get_on-RecompLauncher-29d9cc?style=for-the-badge" alt="Get On Tour DX on RecompLauncher"></a>
  <a href="https://discord.gg/5cqnUKzjxy"><img src="https://img.shields.io/badge/Join-Discord-5865f2?style=for-the-badge&amp;logo=discord&amp;logoColor=white" alt="Join the On Tour DX Discord"></a>
</p>

<p align="center">
  <a href="#quick-start">Setup</a> · <a href="#controls">Controls</a> · <a href="#multiplayer">Multiplayer</a> · <a href="#setup-help">Troubleshooting</a> · <a href="RELEASE.md">Release notes</a> · <a href="https://github.com/Jayar-0/OnTourDX/issues/new/choose">Report a bug</a>
</p>

On Tour DX is an unofficial static recompilation of *Guitar Hero: On Tour* (2008). The launcher builds a native Windows x64 game on your PC from your own Nintendo DS cartridge dump. You can play offline after setup.

> **Before you download**
> You need an unmodified US `.nds` file (game code **YGHE**, **128 MiB**) and at least **2 GB** of free space for setup. The download includes the launcher and build tools. You supply the game and its music.

## Quick start

| Choose your install | First launch |
| --- | --- |
| **[Windows x64 ZIP](https://github.com/Jayar-0/OnTourDX/releases/latest)** | Under **Assets**, download the file ending in `Windows-x64-Setup.zip`. Choose **Extract All**, open **OnTourDX.exe** and select your `.nds` file. [Windows instructions](#play-on-windows) |
| **[RecompLauncher](https://recomplauncher.com/game/ontourdx)** | Install **On Tour DX** and select your game in **Easy Setup**. To map a guitar or start multiplayer, [open the launcher menu](#play-with-recomplauncher) first. |

The first build can take several minutes. Keep the setup window open. Later launches reuse the build.

**Your first song** · Hold the matching fret and strum when the note reaches the hit line. On keyboard, use <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd> <kbd>F</kbd> for green through blue and <kbd>↑</kbd> or <kbd>↓</kbd> to strum. On guitar, [map the buttons and calibrate whammy](#guitar-setup).

## Gameplay

| Star Power at 8× | Sustained notes |
| --- | --- |
| ![Blue Star Power highway and an 8× multiplier](art/OnTourDX-04-Star-Power.png) | ![Holding a blue note while yellow notes approach](art/OnTourDX-01-Sustain.png) |
| **Building a streak** | **Star Power phrase** |
| ![A 4× multiplier after a streak of hits](art/OnTourDX-02-Multiplier.png) | ![Pairs of star notes on the highway](art/OnTourDX-03-Star-Notes.png) |

Captured with automated play in the v1.4.1 test build at 2160 × 1440.

## PC features

- **[Video](#video-and-gameplay)** · Choose Vulkan or OpenGL, a 3D stage up to 1440p and a wide 16:9 layout. Set a frame limit up to 240 FPS or leave it uncapped.
- **[Practice](#practice-and-mods)** · Slow a song down to 50%, turn on No Fail or press **F9** to see the estimated hit window. Assists use a separate career save.
- **[Multiplayer](#multiplayer)** · Play with a friend through Steam Friends or Direct IP. Online play is experimental.
- **[Audio](#audio-and-timing)** · Calibrate timing and adjust the guitar and backing track separately.
- **[Profiles](#profiles-records-and-backups)** · Keep three local players, track song scores and back up saves. Choose what to share through [Discord Rich Presence](#discord-rich-presence).

## Play with RecompLauncher

Use **v1.4.1 or later**. Install [On Tour DX](https://recomplauncher.com/game/ontourdx) and select your own US Guitar Hero: On Tour cartridge dump (YGHE, 128 MiB) in Easy Setup. Use an unmodified `.nds` file or a ZIP containing that one game. Leave room for a local copy and at least 2 GB for the build. Setup works offline after installation.

- **Play** opens the game directly. For guitar setup or multiplayer, change **Game → On Play** to **Open menu for multiplayer or guitar setup** before pressing Play.
- RecompLauncher handles updates. Setup keeps a verified copy in the game's data folder for future builds. Keep your original backup.
- **Open Saves** and **Open Build Logs** take you to the managed folders. Standalone saves stay separate. To move progress, back up both folders, close the game and copy the contents of `%LOCALAPPDATA%\OnTourPC\Saves` into the managed Saves folder. Check for matching profile names before replacing anything.

## Play on Windows

You need **2 GB of free space** on your Windows drive and an unmodified US copy of Guitar Hero: On Tour (`.nds`, game code `YGHE`, 128 MiB). Setup works offline and includes Python and the compiler.

1. Open [the latest Windows release](https://github.com/Jayar-0/OnTourDX/releases/latest) and choose the **Windows-x64-Setup.zip** asset for the latest release. Right-click it and choose **Extract All**.
2. Open **OnTourDX.exe** beside the `kit`, `packages` and `runtime` folders. Keep all three folders together.
3. Select your extracted `.nds` file. Leave the setup window open while it builds the game. This can take several minutes the first time.
4. Choose a player in **Profiles**. If you use a guitar, [map the controls and calibrate whammy](#guitar-setup).
5. Click **Launch game**. Use the mouse for the touchscreen menus. For your first song, hold the matching fret and strum when the note reaches the hit line.

**Keyboard quick start** · Hold **A S D F** for green, red, yellow and blue. Strum with **↑** or **↓**. Hold **Space** to whammy a sustained note. Press **G** or **Backspace** when Star Power is ready.

Open the same EXE next time to reuse the local build. Hold **Shift** while opening it to select another game file and rebuild.

<details>
<summary>Verify the v1.4.2 Windows ZIP</summary>

In the download folder, run this command in PowerShell and compare the result with the matching line in the release checksum file.

```powershell
Get-FileHash .\OnTourDX-v1.4.2-Windows-x64-Setup.zip -Algorithm SHA256
```

</details>

## Updating

**RecompLauncher** manages its own updates. For standalone installs from v1.4.1 onward, choose **Home → Check for updates**. To update manually, follow these steps.

1. Choose **Profiles → Back up saves**, then close the game and launcher.
2. Get the Windows setup ZIP from [the latest release](https://github.com/Jayar-0/OnTourDX/releases/latest) and extract it into a new folder.
3. Run the new **OnTourDX.exe** and let setup rebuild once. Point any Steam shortcut at the new EXE. Your saves and settings stay in `%LOCALAPPDATA%\OnTourPC`.

Use the manual steps for v1.4.0 because its updater looks for the old repository.

## Multiplayer

**Experimental.** Both players need the same version and their own game files. Open **Multiplayer** in the launcher before starting the game.

| Connection | How to connect |
| --- | --- |
| Steam Friends | Sign in to Steam on both PCs and add each other as friends. Choose **Steam friends → Load friends** and select each other. One player clicks **Steam Host**, the other **Steam Join**. |
| Direct IP | Use the same LAN or a private VPN with a trusted friend. The host enters a fresh 8–30 character room code and selects **Direct Host**. Share the host’s LAN or VPN IPv4 address and code privately. The other player enters both and selects **Direct Join**. |

Once both launchers say **Connected**, click **Launch game** on both PCs. In the game’s **Multiplayer** menu, the host chooses **Host** first. The other player chooses **Join** and selects the host. Both players press **Ready**.

Steam Friends uses a test app and may appear as **Spacewar**. Live Steam play is experimental. Direct IP uses UDP 27222 and reveals your IP address to the other player. A room code alone cannot connect two separate networks. See **MULTIPLAYER.txt** in the Windows ZIP for troubleshooting.

## Video and gameplay

| Setting | What you can change |
| --- | --- |
| Display | Windowed or borderless fullscreen, window size, sharp pixels or smooth scaling, and an FPS counter |
| Layout | Dual screens, highway only or wide 16:9. Move the touchscreen to either side. |
| Rendering | Vulkan, OpenGL or software rendering. Choose native, 540p, 720p, 1080p or 1440p for the 3D stage. |
| Frame limit | Original, 120, 144, 165, 240 FPS or unlimited with Vulkan or OpenGL |
| Presets | Select **Performance** or **1440p / 240 Hz** before launching. |
| Notes | Keep original movement or enable **Enhanced** on Vulkan or OpenGL to adjust note speed from 0.75× to 2×. |
| Highway | Original, Midnight blue, Purple or Fret colors |
| Stage | Original 3D, a dark stage or your own portrait 24-bit BMP through **Mods → Choose stage BMP** |
| HUD | Show or hide the score and streak overlay. |

**Note speed** changes how fast notes travel down the highway. **Practice speed** slows the song itself and lowers its pitch. A higher frame limit changes how often the game draws the screen. The game logic still runs at about 60 updates per second, so some frames can repeat.

## Practice and mods

Choose your assists under **Mods** before launching. The sidebar shows which save is active.

| Option | What it does |
| --- | --- |
| Unlock All | Opens the setlist without awarding career stars. |
| No Fail | Lets you keep playing through missed notes. |
| Auto-strum | Strums when you hold the matching frets. |
| Bot | Handles frets and strumming for you. |
| Auto Star Power | Activates Star Power automatically. |
| Practice speed | Play at 50%, 60%, 75%, 80%, 90% or full speed. |
| Reverse frets | Reverses the four fret inputs. |

**Your normal career stays separate.** Unlock All, No Fail, Auto-strum, Bot, Auto Star Power and reduced practice speed use a Mods save. The first Mods career starts from your normal progress. Choose **Disable assists** before launching to return to your normal save.

## Controls

### Guitar setup

1. Connect the guitar in PC controller mode. On Tour DX supports XInput and Windows joystick devices.
2. Open **Guitar → Next device** until the correct frets light up.
3. Select **Map guitar** and follow the prompts. Release each control before the next prompt.
4. Let the whammy bar rest, select **Calibrate whammy**, press it all the way down and release. Check that the meter travels from 0% to 100%.
5. Press **Back / Select** and look for **Back detected**. If needed, choose **Bind Back / Select** and press the button again. Choose **Save settings**.

| Action | Guitar | Default keyboard |
| --- | --- | --- |
| Green, red, yellow, blue | Matching fret buttons | A, S, D, F |
| Strum | Strum bar | ↑ or ↓ |
| Start or pause | Start | Enter |
| Star Power | Orange or Back / Select | G or Backspace |
| Whammy | Whammy bar | Space |

Use whammy on sustained Star Power notes to earn extra charge. In **Keyboard**, select an action and press a new key. Reusing a key swaps the two bindings. **Reset keyboard** restores the defaults.

**In the launcher**, strum to move, press green to select, blue to change tabs, red to focus the launch button and Start to launch or resume.

**In game menus**, green selects, red goes back, yellow and blue scroll, and Start confirms. Orange toggles free pointer control. Strum moves the pointer vertically, and yellow and blue move it horizontally. Some screens still need a mouse.

### Shortcuts

| Key | Action |
| --- | --- |
| F1 | Open Video |
| F2 | Switch to the next controller |
| F3 | Open Guitar |
| F5 | Restore original notes, note speed, highway and frame limit |
| F6 | Open Mods |
| F7 | Show the top 10 attempts |
| F8 | Open Audio |
| F9 | Cycle the estimated hit window guide through Off, Glow and Outline |
| F11 | Toggle borderless fullscreen |
| Tab | Move focus in the launcher. Hold during solo gameplay to fast-forward with sound muted. |
| Esc | Cancel a mapping or close the game during play |

## Audio and timing

On Tour DX outputs **48 kHz stereo**. Adjust master volume, guitar, backing track and other sounds separately. The individual game channel levels are approximate.

1. Start with **Balanced (40 ms)**. Try **Low (20 ms)** for less delay or **Safe (75 ms)** if you hear skips.
2. Select **Test stereo**. You should hear the left side first, then the right.
3. Select **Tap to calibrate**. Listen to the first two pulses, then strum or tap Space with each pulse.
4. Accept the estimate and save. Use **Game calibration** to fine-tune audio or video delay.

If the sound breaks up, check the output device and buffer underrun count on the Audio page. Try **Safe** and the **Performance** video preset. After switching headphones, press **F8** and select **Apply and resume** to restart audio on the current device.

## Profiles, records and backups

- **Three local players** each have a normal career and a Mods career.
- **Three settings presets** store video, audio, mods and keyboard bindings independently of player progress.
- **Game records** shows the best attempt per song, ranked by score with streaks. The top 10 includes all difficulties and unfinished runs.
- **Profiles → Open saves** opens your save folder. **Back up saves** creates a dated copy of careers and records.

Standalone settings and saves live under `%LOCALAPPDATA%\OnTourPC`. Let the game finish saving before you quit. To restore a career, close the game, make a copy of the current `Saves` folder, then copy the matching `.sav` and `.bak` files from your dated backup. See **PLAY.txt** in the Windows ZIP for file names and recovery details.

## Discord Rich Presence

Open Discord desktop and sign in. On Tour DX connects automatically and can show when you’re in the launcher, changing settings, browsing menus or playing a song. No developer account, application ID entry or bot token is needed.

**Game activity is on by default for new installs. Song titles are off by default.** Open the launcher’s **Discord** tab to check the connection, reconnect or change what you share. Select **Save settings** to keep your choices. Discord’s Activity Privacy settings control who can see your status. You can play with Discord closed.

## Setup help

**Crashes or sudden lag (v1.4.2 and later)** — Choose **Open Build Logs** in RecompLauncher or paste `%LOCALAPPDATA%\OnTourPC\Logs` into File Explorer for standalone installs. Check `runtime.log` for the most recent launch or `runtime-1.log` if you reopened the game once. The launcher keeps three previous sessions. These local logs include GPU, timing, audio underruns, memory use and the game process exit code when available. Review the log before sharing. Include the song or menu, time played and whether multiplayer was on.

- If setup cannot find the tools, extract the complete ZIP to a short path. Keep `runtime`, `packages` and `kit` beside the launcher.
- If the game file is rejected, check that you selected the extracted US YGHE revision. The launcher verifies the entire file before translation.
- If a build fails, close any running copy of the game and check `%LOCALAPPDATA%\OnTourPC\LocalBuild\build.log`. Remove personal paths from error messages before sharing them.
- To clear the build cache, close the game and delete only `%LOCALAPPDATA%\OnTourPC\LocalBuild`. Keep your `Saves` folder. The next launch will rebuild the game.

## Known limits and support

- The game uses the original setlist. Custom songs are unsupported.
- Windows builds are unsigned. Lighting, audio and menu detection can differ from the original hardware.
- Highway-only view requires strum controls. If OpenGL fails, try **Video → Renderer → Software**.

[Join the Discord server](https://discord.gg/5cqnUKzjxy) for setup help or [open a GitHub issue](https://github.com/Jayar-0/OnTourDX/issues/new) to report a bug. Include the game version, steps to reproduce, controller, renderer and any active mods. For timing issues, include the song, difficulty and audio buffer. Leave out game files, saves, personal paths and account details.

On Tour DX is an unofficial community project. It is independent of the original developers, publishers and platform holders. See **NOTICES.txt** in the Windows ZIP for credits and third-party notices.

## Building from source

Use the Windows setup ZIP to play. The source archive contains the project files for developers and requires a separate build.

<details>
<summary>Build manually from the source code</summary>

Build on **Linux x86-64** with Python 3.12, `venv` and GCC. Run these commands from the folder containing `build.py`. Replace the example path with the path to your game file.

```bash
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements.txt
python test.py
python build.py --rom "/path/to/your/game.nds" --verify
```

Copy the entire `dist/private/` folder to your Windows PC. Keep the same game file available when you launch. The [build guide](DEVELOPING.md) covers verification and the optional local logo. Keep your game file, translated code and private builds out of public uploads.

</details>

## Credits

Developed by **Jayar**. Thanks to **toro** and **ForeverAssassin** for testing On Tour DX.

See [NOTICES.txt](NOTICES.txt) for third-party credits and licenses.
