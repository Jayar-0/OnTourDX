# On Tour DX v1.0.0

First public source release for Windows x64. Build locally with your own unmodified US YGHE cartridge dump using the [build guide](DEVELOPING.md). The repository excludes the game file, soundtrack, personal logo and compiled translations.

## Included

- Native launcher for the recompiled game and original setlist
- Guitar controller setup, whammy calibration and keyboard remapping
- Audio buffer presets, stereo test and tap calibration
- OpenGL and software rendering, display presets and highway options
- Practice speed, assists, separate career saves and local backups
- Automatic Discord Rich Presence with a connection indicator, reconnect button and optional song titles

## Upgrading from a preview

Close the old build before starting this one. Existing saves and settings stay in `%LOCALAPPDATA%\OnTourPC`. Use **Profiles → Back up saves** before switching builds. The release version resets to 1.0.0 even if a preview displayed a higher patch number.

## Known limits

Windows builds are unsigned. Audio and 3D lighting are approximate. Online multiplayer is unavailable. Discord status depends on the desktop client and your sharing settings. The automated Discord test simulates the desktop connection.
