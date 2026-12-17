DKB Recomp 0.7.1: a static recompilation of *Donkey Kong Bananza* (Switch 2) to a native Windows exe with a Vulkan renderer. It is still experimental (0.x). This is a patch release on top of 0.7.0: a HUD that hides itself and comes back when a number changes, a trigger threshold, the add-on content as a folder, Italian in setup, and fixes for RecompLauncher, the Groove Layer, AMD on Linux, ultrawide ambient occlusion, macOS and the Steam Deck.

**The packages hold no game data, and no release ever will.** You build the game on your own PC from your own dump of **1.0.0 or the 3.2.0 update**, given as a `.nup` or `.nx` file or as ExeFS and RomFS folders. Other updates are not supported.

## What is new since 0.7.0

### HUD and controls
- **Dynamic HUD (#704, thanks @SixelAlexiS90)**: F1 > Display sets the counters, the objective and the hearts each to shown, hidden or dynamic. Dynamic hides an element and brings it back for a few seconds when its number changes.
- **Trigger threshold (#743)**: `trigger_threshold` (F1 > Controls, 5 to 95 %, 50 as before) sets how far an analog trigger travels before it counts as ZL or ZR.
- **The vibration sliders reach RenHDrum too (#747)**: strength and curve now scale the DualSense's HD haptics. The defaults leave them as they were.
- **Keyboard prompts follow your key bindings (#739, thanks @donnerzeus).**

### Picture
- **Groove Layer flicker (#744, thanks @lawliet013)**: pre-tonemap DLSS takes the largest depth-tested scene target, so it no longer switches on and off at some render resolutions.
- **Ambient occlusion on ultrawide (#759, thanks @cirnoice9)**: it takes the projection's scales from the camera's view-projection, so the wardrobe no longer shows ghost silhouettes at 21:9.
- **Stray colours on RADV (#524 follow-up, thanks @roverdrubber)**: colour components a fragment shader never stores are not written, where RADV filled them with leftovers. Metal gets the same mask.
- **`decoration_margin`** (#751): how far past the view's edges decoration is placed, a test setting for grass that pops in on fast turns.

### Setup and RecompLauncher
- **RecompLauncher: Play starts the game again (#756)**: the Windows package now carries `DKB-Recomp.exe`, the program RecompLauncher prepares and plays with. Before, some installs started a build tool that closed at once with code 1.
- **Add-on content as an extracted folder**: setup's `--dlc` and RecompLauncher's DLC row take a folder as well as a file.
- **Italian in the setup window and the launcher (thanks alewe).**
- **Steam Deck and SteamOS**: when only uv and the .NET 10 SDK are missing, the Linux package's `setup.sh` downloads them into its own folder, checks their published SHA-256 and goes on. No system packages are touched (`./setup.sh --check` still downloads nothing). The release workflow now tests this on a clean PATH.
- **macOS**: the geometry fallback's batching is off by default on MoltenVK, where it crashed right after the first breakable terrain (#708, #769, thanks @HomeStarRunnerTron and @andot). The package also carries `vk_mem_alloc.h`, so setup downloads nothing for it.
- **Bug reports**: the F1 bug report zip holds the current `dkb.log` again, launcher logs keep the crash details when they are cut (#741), and performance reports show the display settings and the frame limit (#740), thanks @donnerzeus.

## Issues fixed or answered

#524 (RADV), #704, #708, #743, #744, #747, #751 (the test setting), #756, #759. The players who reported them are asked to check 0.7.1 before the issues close.

## Thanks

SixelAlexiS90 (#704, #743, #747, #751), donnerzeus (#739, #740, #741), roverdrubber (#745), lawliet013 (#744), cirnoice9 (#759, #757), HomeStarRunnerTron and andot (#708, #769), puppeteer666-cmyk (#756), alewe (the Italian setup), and everyone who sent logs, saves and recordings. Thank you.

## Download

| Package | For | Status |
|---|---|---|
| `DKB-Launcher.exe` | Windows 10/11 x64 | The simplest way. Put it in a folder of its own and start it. It downloads the tools zip below, checks its SHA-256, builds the game from your dump and offers each later release with one click (docs/installer.md, "Launcher and updates"). |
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

Open an issue with the log (`logs/dkb.log`), the build line at its top (`dkb 0.7.1+<commit>`), your GPU and driver, and what you did before it failed. F1 > Menu > Save bug report packs the logs, `dkb.ini` and the last input recording into one zip. **Never share generated files, keys or screenshots that show game content.** Questions and chat: the [Discord server](https://discord.gg/kCkDsqu37y) (#help, #bugs, and #brasil in Portuguese).

## Support the project

Tips go to [ko-fi.com/lucasblippng](https://ko-fi.com/lucasblippng) or [GitHub Sponsors](https://github.com/sponsors/Lucas-blip-png), once or monthly. A tip pays for time on the project; it buys no game files, builds or early access, and everything stays open source. The current goal is US$20 a month for the Claude Pro plan used to work on the project. Starring the repository and sharing it with people who know GPUs, ARM64 or the Switch helps too.

Roadmap: #10.

**Full Changelog**: https://github.com/Lucas-blip-png/dkb-pc-recomp/compare/v0.7.0...v0.7.1
