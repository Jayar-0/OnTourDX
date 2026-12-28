# On Tour DX • 1.0.0

An unofficial Windows x64 project for the US YGHE release. The launcher opens the recompiled game and its original setlist. It supports guitar controllers, keyboard remapping, video settings, audio calibration and separate saves for assisted play.

## Play

Open OnTourDX.exe, choose your original 128 MiB US YGHE .nds file, then click **Launch game**. Use A, S, D and F for the frets and Up or Down to strum. See [PLAY.txt](PLAY.txt) for guitar setup, mods, audio and backups. Existing settings and saves live in %LOCALAPPDATA%\OnTourPC.

## Build locally

This repository contains source and build tools. Supply your own unmodified cartridge dump. See [DEVELOPING.md](DEVELOPING.md) for build and test steps. Keep your dump, generated translations and Windows executable private.

The Windows build is unsigned. Audio, lighting and menu detection are approximate. See [NOTICES.txt](NOTICES.txt) for credits.

## Discord Rich Presence

Start Discord desktop and open On Tour DX. The game uses one shared public application ID. No player setup, bot, or account token is required. Open the **Discord** tab to check the connection, reconnect, or turn sharing off. Use **Save settings** to keep changes.

Activity sharing starts on for new installs. Discord can show launcher, menu, settings and gameplay activity. Song titles are off by default. The game runs without Discord.

See [release notes](RELEASE.md) for v1.0.0 and [PLAY.txt](PLAY.txt) for setup and controls.
