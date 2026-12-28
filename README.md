# On Tour DX

**v1.0.0 · Windows x64 · Unofficial PC recompilation of Guitar Hero: On Tour**

[**Join the On Tour DX Discord**](https://discord.gg/5cqnUKzjxy) · [Build guide](DEVELOPING.md) · [Release notes](RELEASE.md) · [Report a bug](https://github.com/Jrobot-0/OnTourDX/issues/new)

Play the original four-fret setlist on PC with a guitar controller or keyboard. Keep the dual-screen layout, switch to a wide highway, or slow down a tough song and practice it without risking your main career.

## Play on Windows

1. Open [Releases](https://github.com/Jrobot-0/OnTourDX/releases) and look under **Assets** for **OnTourDX-v1.0.0-Windows-x64-Setup.zip**. The automatic Source code downloads are for developers.
2. Right-click the launcher ZIP, select **Extract All**, and keep the whole folder together.
3. Open **OnTourDX.exe** at the top of the extracted folder. Select your own unmodified US copy of Guitar Hero: On Tour (`YGHE`, 128 MiB, `.nds`).
4. Wait for the first build. Pick a player under **Profiles**. If you’re using a guitar, open **Guitar** and press a fret to check the input.
5. Click **Launch game**. Use the mouse to tap the touchscreen on the right.

The launcher includes the build tools and works offline. No separate Python or compiler installation is needed. Allow at least 2 GB of free space on your Windows drive. First setup may take several minutes. The package includes no game file, soundtrack, private logo or translated game executable.

**Next time**, open the same EXE. It checks the game file and reuses your local build. Hold **Shift** while opening it to pick a different file and rebuild. You can also drag your `.nds` onto the EXE.

For your first song, hold the matching fret and strum as the note reaches the hit line. On the keyboard, use **A S D F** for the four colors and **↑** or **↓** to strum.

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

## Video and gameplay

| Setting | What you can change |
| --- | --- |
| Display | Windowed or borderless fullscreen, window size, sharp pixels or smooth scaling, and an FPS counter |
| Layout | Dual screens, highway only or wide 16:9. Move the touchscreen to either side. |
| Rendering | OpenGL or software rendering. Choose native, 540p, 720p, 1080p or 1440p for the 3D stage. |
| Frame limit | Original, 120, 144, 165, 240 FPS or unlimited with OpenGL |
| Presets | Select **Performance** or **1440p / 240 Hz** before launching. |
| Notes | Keep original movement or enable **Enhanced** on OpenGL to adjust note speed from 0.75× to 2×. |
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
5. Choose **Save settings**.

| Action | Guitar | Default keyboard |
| --- | --- | --- |
| Green, red, yellow, blue | Matching fret buttons | A, S, D, F |
| Strum | Strum bar | ↑ or ↓ |
| Start or pause | Start | Enter |
| Star Power | Orange or Back | G or Backspace |
| Whammy | Whammy bar | Space |

Whammy bends the lead audio without adding points. In **Keyboard**, select an action and press a new key. Reusing a key swaps the two bindings. **Reset keyboard** restores the defaults.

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
| F11 | Toggle borderless fullscreen |
| Tab | Move focus in the launcher. Hold during gameplay to fast-forward with sound muted. |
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

Settings and saves live under `%LOCALAPPDATA%\OnTourPC`. Let the game finish saving before you quit. To restore a career, close the game, make a copy of the current `Saves` folder, then copy the matching `.sav` and `.bak` files from your dated backup. See [PLAY.txt](PLAY.txt) for file names and recovery details.

## Discord Rich Presence

Open Discord desktop and sign in. On Tour DX connects automatically and can show when you’re in the launcher, changing settings, browsing menus or playing a song. No developer account, application ID entry or bot token is needed.

**Game activity is on by default for new installs. Song titles are off by default.** Open the launcher’s **Discord** tab to check the connection, reconnect or change what you share. Select **Save settings** to keep your choices. Discord’s Activity Privacy settings control who can see your status. You can play with Discord closed.

## Setup help

- If setup cannot find the tools, extract the complete ZIP to a short path. Keep `runtime`, `packages` and `kit` beside the launcher.
- If the game file is rejected, check that you selected the extracted US YGHE revision. The launcher verifies the entire file before translation.
- If a build fails, close any running copy of the game and check `%LOCALAPPDATA%\OnTourPC\LocalBuild\build.log`. Remove personal paths from error messages before sharing them.
- To clear the build cache, close the game and delete only `%LOCALAPPDATA%\OnTourPC\LocalBuild`. Keep your `Saves` folder. The next launch will rebuild the game.

## Known limits and support

- Version 1.0.0 uses the original setlist. Custom songs and online multiplayer are unsupported.
- Windows builds are unsigned. Lighting, audio and menu detection can differ from the original hardware.
- Highway-only view requires strum controls. If OpenGL fails, try **Video → Renderer → Software**.

[Join the Discord server](https://discord.gg/5cqnUKzjxy) for setup help or [open a GitHub issue](https://github.com/Jrobot-0/OnTourDX/issues/new) to report a bug. Include the game version, steps to reproduce, controller, renderer and any active mods. For timing issues, include the song, difficulty and audio buffer. Leave out game files, saves, personal paths and account details.

On Tour DX is an unofficial community project. It is independent of the original developers, publishers and platform holders. See [NOTICES.txt](NOTICES.txt) for credits and third-party notices.
