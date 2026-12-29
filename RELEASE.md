# On Tour DX v1.2.1

This is the first public update since v1.0.0 for Windows x64.

## Updating from v1.0.0

1. In the old launcher, choose **Profiles → Back up saves**. Close the game and launcher.
2. Download **OnTourDX-v1.2.1-Update.zip**. Extract it into the folder that already contains **OnTourDX.exe**, **kit**, **packages** and **runtime**. Replace matching files.
3. Open **OnTourDX.exe** and let setup rebuild once. Existing saves, mappings and settings stay in `%LOCALAPPDATA%\OnTourPC`.

The update also works with the v1.0.1 through v1.2.0 preview builds. If you only have the update ZIP, use the full setup below.

## First install

Download **OnTourDX-v1.2.1-Windows-x64-Setup.zip** under Assets. Select **Extract All**, open **OnTourDX.exe** and choose your own unmodified US Guitar Hero On Tour game file (YGHE, 128 MiB, .nds). Allow 2 GB of free space. The offline setup includes the compiler. No ROM, soundtrack or pretranslated game is included.

## Changes since v1.0.0

- Hold a long note and use your calibrated whammy bar or **Space** for the original animation and sound. Star Power sustains grant extra charge.
- Select **Video → Renderer → Vulkan** for GPU stage rendering. OpenGL remains the default. Both offer Original, 120, 144, 165, 240 FPS and Unlimited.
- Enable **Notes → Enhanced** for note speeds from 0.75× to 2× and three alternate highway colors. The 1440p preset keeps Vulkan selected.
- The launcher includes the On Tour DX logo and matching Windows icon.
- If a save write fails, the game retries the latest verified progress. A manual backup warns you if it cannot include the latest save.
- Vulkan skips optional repeat frames when the GPU is busy or the audio buffer is running low.

## Known limits

Higher frame limits repeat completed frames. Gameplay still updates about 60 times per second. Actual FPS depends on the driver, hardware and display. If Vulkan is unavailable, the game switches to Software for that session. The Windows launcher is unsigned. Audio and lighting are approximate. Custom songs and online multiplayer are unavailable.

[Join the Discord server](https://discord.gg/5cqnUKzjxy) · [Report an issue](https://github.com/Jrobot-0/OnTourDX/issues/new)
