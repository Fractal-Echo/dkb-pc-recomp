DKB Recomp 0.7.2: a static recompilation of *Donkey Kong Bananza* (Switch 2) to a native Windows exe with a Vulkan renderer. It is still experimental (0.x). This is a patch release on top of 0.7.1, about the launcher: updates that recompile only what changed, a launcher that asks before each update, a Settings page before the game starts, the DLC folder in the setup window, and the settings menu in Italian.

**The packages hold no game data, and no release ever will.** You build the game on your own PC from your own dump of **1.0.0 or the 3.2.0 update**, given as a `.nup` or `.nx` file or as ExeFS and RomFS folders. Other updates are not supported.

## What is new since 0.7.1

### Updates in about a minute instead of ten
- **An update recompiles only what changed.** Until now every update relifted the game and recompiled all 431 objects: on a Ryzen 7 5700X (6 jobs, the default) going from 0.7.1 to the next version took 682 s, 487 of them compiling. The setup now keeps its work folder (`.dkb-setup`, about 1.2 GB) beside the install folder instead of inside each new release folder, keeps the generated C and objects after the install, and compiles from a copy of the runtime that changes only where the files do. On the same PC an update with one runtime file changed took **58 s** (0.8 s of compiling), one with no code change **52 s**. This works the same through RecompLauncher.
- **The update to 0.7.2 itself still builds everything once**, because the work folder moves. The updates after it are the quick ones.
- The finish screen's *Delete build files* and `--clean` still free the 1.2 GB if you need the space; the next update then builds everything again.

### The launcher (`DKB-Launcher.exe`)
- **It asks about each new release (thanks @belezuera, #778)**: it checks when it opens, again every 6 hours while it stays open, and every 15 minutes when it is offline, then asks: *Update now*, *Later* or *Skip this version*. A skipped version stays skipped; a newer one asks again.
- **Settings before the game starts (#778)**: a Settings page on the home screen for the window mode, output and 3D scene resolution, upscaler, picture shape, frame rate limit, volume, vibration and trigger threshold. It writes the same `dkb.ini` the in-game F1 menu uses, only the rows you change, and *Open dkb.ini* opens the file for everything else.
- **The DLC folder in the setup window**: the setup form has an optional *DLC folder* row for an extracted add-on content folder (before, only the command line's `--dlc` and RecompLauncher took it).

### Menu and logs
- **The settings menu and the overlay speak Italian (thanks alewe).**
- **Sound that stopped until a restart (#762, thanks @icaromiguelxbox-art)**: some outputs (an HDMI screen, for one) stop asking the game for audio after a while, and the game stayed silent from then on. It now closes the output and opens it again after 3 seconds, and keeps trying at longer intervals. This worked with a simulated stop here; whether it wakes every such output needs reports. The log says when that happens, and when the output moves to another device (a DualSense on USB that reconnects can become Windows' default output, and the sound goes to the controller).
- **AMD GPU resets (#776, thanks @gagawawa)**: when AMD's Windows driver resets a hung GPU it returns `VK_ERROR_UNKNOWN`, and the log now gets the same report as a lost device: the GPU breadcrumbs that say which submission hung, and the video memory in use.
- **`DKB_GS_EMULATE=1`** runs the macOS geometry fallback on a GPU that has a geometry stage, so it can be tested on Windows.

## Issues fixed or answered

#762, #776 (logging), #778. Still waiting on players: #450, #769, #775, #776 (`fmz = 0`).

## Thanks

belezuera (#778), alewe (the Italian menu), icaromiguelxbox-art (#762), gagawawa (#776), and everyone who sent logs, saves and recordings. Thank you.

## Download

| Package | For | Status |
|---|---|---|
| `DKB-Launcher.exe` | Windows 10/11 x64 | The simplest way. Put it in a folder of its own and start it. It downloads the tools zip below, checks its SHA-256, builds the game from your dump, has a Settings page, and asks before each later release (docs/installer.md, "Launcher and updates"). |
| `DKB-Setup-<version>-windows.zip` | Windows 10/11 x64 | Supported. Carries its own tools and the installer window: unpack, run `DKB-Setup.exe`, pick your dump. |
| `dkb-release.txt` | the launcher | The version, file names, sizes and SHA-256 the launcher checks. |
| `DKB-Setup-<version>-linux-x86_64.tar.gz` | Linux x86-64, kernel 6.7 or later | Preview. Source package with `setup.sh`. You install the system packages it lists (`./setup.sh --check`), then it runs the command-line installer. |
| `DKB-Setup-<version>-x86_64.AppImage` | Linux x86-64 (SteamOS, any distribution with glibc 2.31 or later) | Preview. Self-contained: bundles Python, LLVM and a sysroot, so no system packages are needed. Make it executable and run it. |
| `DKB-Setup-<version>-macos-arm64.zip` | macOS 14.4 or later, Apple silicon | Preview. Same idea with `setup.command`; the game runs on MoltenVK. The native Metal back end (`DKB_GPU=metal`) needs macOS 26 and a build with the macOS 26 SDK (Xcode 26); otherwise the game stays on MoltenVK and says why. |

## Requirements (Windows)

- NVIDIA GPU with a recent driver (tested on an RTX 5060 Ti and an RTX 3070 Ti Laptop). AMD and Intel are experimental (#3); RADV performance on Linux is tracked in #668, Intel Iris Xe in #666.
- 16 GB of RAM plus a large page file; 32 GB is comfortable. Cards with 4 GB of video memory should use `preset = 1` or `2` (docs/requirements.md).
- A controller is recommended. Switch 2 controllers on USB work without Steam (`pad_libusb`, docs/controls.md).
- Handhelds: the device profiles are starting points (Steam Deck, ROG Ally, Legion Go, MSI Claw); tester numbers are welcome in #671 and the tester guide.

## Known issues

- Crashes without a reproduction here yet: #126 (Lagoon to Hilltop tunnel), #642 and #573 (game objects freed while in use), #707. A save or an input recording (F1) helps most.
- Stray particles (sparks, orange droplets) in some places on AMD's Windows driver (#524, #571), and a dark orange haze in one frozen-layer room on one laptop (#450).
- On CPUs with 4 to 6 threads, heavy scenes such as the Hilltop Layer stay around 50 to 56 fps on 4 threads, limited by the game's own code (#141). `draw_distance = 50` draws about 45 % fewer objects.
- macOS runs well below full speed: Metal has no geometry stage and no 64-bit floats, so both are emulated (#769, #151).
- DLSS with `scene_res = full` runs as DLAA at the full output size, which costs a lot of GPU time at 4K (#709); `scene_res = auto` is the fast setting.

## Reporting a bug

Open an issue with the log (`logs/dkb.log`), the build line at its top (`dkb 0.7.2+<commit>`), your GPU and driver, and what you did before it failed. F1 > Menu > Save bug report packs the logs, `dkb.ini` and the last input recording into one zip. **Never share generated files, keys or screenshots that show game content.** Questions and chat: the [Discord server](https://discord.gg/kCkDsqu37y) (#help, #bugs, and #brasil in Portuguese).

## Support the project

Tips go to [ko-fi.com/lucasblippng](https://ko-fi.com/lucasblippng) or [GitHub Sponsors](https://github.com/sponsors/Lucas-blip-png), once or monthly. A tip pays for time on the project; it buys no game files, builds or early access, and everything stays open source. The current goal is US$20 a month for the Claude Pro plan used to work on the project. Starring the repository and sharing it with people who know GPUs, ARM64 or the Switch helps too.

Roadmap: #10.

**Full Changelog**: https://github.com/Lucas-blip-png/dkb-pc-recomp/compare/v0.7.1...v0.7.2
