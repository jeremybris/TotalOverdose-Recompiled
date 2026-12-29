# Total Overdose - Recompiled

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

An unofficial PC port of the original Xbox version of *Total Overdose* (2005), made by static recompilation: the game's own code is translated to native code for your PC, and the port provides what the console did.

It was made with [Xbox XBE Recomp](https://github.com/TGP482/XboxXBE-Recomp) by TGP482, whose code is in `sdk/` with local changes.

> [!NOTE]
> This project holds no game code and no game files. You need your own copy of *Total Overdose (USA, Europe) (En,Fr,De,Es,It)* for the original Xbox. Other releases are not supported.

> [!IMPORTANT]
> This is an early version. Only the menus, the opening story and the start of the first mission have been tested. See [Status](#status).

## Install

Get the download for your system from [Releases](https://github.com/jeremybris/TotalOverdose-Recompiled/releases).

**Windows 10 or 11, 64-bit**

1. Extract the whole zip into a folder you can write to.
2. Put your disc image (`.iso`) in the `assets` folder.
3. Run `TotalOverdose.exe`.

**Linux, 64-bit x86** (glibc 2.35 or newer, such as Ubuntu 22.04, and Vulkan 1.3)

1. Download the `.AppImage` and make it executable: `chmod +x TotalOverdose-*.AppImage`
2. Put your disc image (`.iso`) in a folder named `assets` beside it.
3. Run it. Settings, saves, logs and the compiled code go into `~/.local/share/TotalOverdose` (or `$XDG_DATA_HOME/TotalOverdose`).

The `.tar.xz` holds the same files as a plain folder, for a system that cannot run AppImages or to keep everything in one place: extract it, put your disc image in its `assets` folder and run `./TotalOverdose`.

The first start translates and compiles the game's code from your copy. It happens once and takes a few minutes; the compiler is included.

To leave the disc image where it is, start the game with `--game "D:\Games\Total Overdose.iso"`. A folder with the disc's files, `default.xbe` among them, works too.

### With RecompLauncher

The downloads carry a `recomplauncher.json`, so [RecompLauncher](https://recomplauncher.com) can ask for your disc image, build the game's code without a window, show the settings on the game's page and back up your saves. The game then keeps everything it writes (settings, saves, logs, caches, texture packs and the compiled code) in `recompdata` inside its folder. To carry on with files from a copy you ran without the launcher, copy its `hdd` folder and `settings.toml` into `recompdata`.

## Settings

The port's settings are in the game: **OPTIONS > RECOMP** in the main menu, or Back, A, **OPTIONS > RECOMP** in a mission. F10 (Back + Start on a controller) opens the same settings anywhere; there the monitor, display mode, resolution and renderer wait for Apply. The settings are kept in `settings.toml`, the saves in `hdd` and the log in `logs`: beside the program, unless the AppImage or RecompLauncher keeps them elsewhere (see [Install](#install)).

- **Display:** display mode, resolution, the game's own 16:9 widescreen mode, V-Sync, HDR output, colour blind modes, and a frame rate limit from 30 to 144 (60 by default; the game's speed stays the same)
- **Graphics:** Direct3D 12, Direct3D 11 or Vulkan (Linux: Vulkan), render resolution, MSAA, anisotropic filtering
- **Soft focus:** the console's soft picture, off by default for a sharper one
- **Soft smoke:** fades smoke, dust and fire where they meet the ground or a wall; off by default
- **Gun vibration:** the controller vibrates with every shot that uses ammunition; on by default. Off, only the shotguns do, as on the console
- **Skip intro videos:** on by default
- **Textures:** dumping, and replacement with `.dds` or `.png` images

### Cheats

**OPTIONS > CHEATS** has the game's own cheat codes as switches, all off by default: all loco moves, all weapons, max rewinding and restore health. They can be switched during a mission. Off, a cheat takes back what it gave.

## Controls

An Xbox-style controller works as on the console. The keyboard is player 1's controller too:

| Key | Button | Key | Button |
|---|---|---|---|
| W A S D | Left stick | I J K L | Right stick |
| Arrows | D-pad | Enter, Space | A |
| Backspace, E | B | Q / R | X / Y |
| F / left Shift | Black / White | U / O | Left / right trigger |
| Esc, P | Start | Tab | Back |
| Z / X | Press left / right stick | F10 | Settings |

There is no mouse aiming.

## Status

Tested on Windows with scripted runs: the menus, the opening story and the start of the first mission (cable slide, tutorial, walking, shooting, rewinding, pausing), with sound, at 30, 60 and 144 frames a second, in 16:9 and 4:3, on all three renderers.

Not tested yet: finishing a mission, loading a save, later missions, driving, and saving with cheats on. The Linux version has only run with a software graphics driver, not on a real graphics card, desktop or Steam Deck.

If something goes wrong, please open an issue, say where in the game you were, and attach the `logs` folder.

## Building

**Windows:** needs Visual Studio with *Desktop development with C++* and the Clang and CMake tools (`build.bat` offers to add the last two), and Python.

1. Put your disc image in `assets/` and its `default.xbe` beside it: `python tools/xiso.py extract <image>.iso assets default.xbe`
2. Run `build.bat`, or `tools\build.bat` without prompts. The first build takes a while.
3. Run `out\build\release\TotalOverdose.exe`.

`release.bat v0.1.0` packs a release (needs [7-Zip](https://www.7-zip.org)).

**Linux:** needs CMake 3.25 or newer, which Ubuntu 22.04 does not have (`pip install cmake` does). On Ubuntu or Debian:

```sh
sudo apt install clang lld cmake ninja-build git python3 pkg-config libx11-dev libxext-dev libxrandr-dev \
  libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxkbcommon-dev libxtst-dev libwayland-dev \
  wayland-protocols libegl-dev libgl-dev libgles-dev libdrm-dev libgbm-dev libdecor-0-dev libasound2-dev \
  libpulse-dev libpipewire-0.3-dev libdbus-1-dev libudev-dev
TOD_ISO="<your image>.iso" tools/build.sh
out/build/linux-release/TotalOverdose --game "<your image>.iso"
```

`tools/package-linux.sh v0.1.0 --llvm /usr/lib/llvm-15` packs a release with that Clang and LLD in it (on Ubuntu 22.04: `clang-15` and `lld-15`). `tools/package-appimage.sh TotalOverdose-v0.1.0-Linux-x64.tar.xz` then makes the AppImage of it (needs `squashfs-tools`).

How the port works, how it is tested and what was changed in the SDK is in [docs/NOTES.md](https://github.com/jeremybris/TotalOverdose-Recompiled/blob/main/docs/NOTES.md).

## Credits and licence

[Xbox XBE Recomp](https://github.com/TGP482/XboxXBE-Recomp) is by TGP482, under the MIT licence. The other libraries are listed in `THIRD_PARTY.txt` (in the source: `sdk/THIRD_PARTY.txt`). The downloads include Clang and LLD of the LLVM project, whose licence is in the `compiler` folder. The port's own code is under the [MIT licence](LICENSE), which does not cover the game.

Not affiliated with or endorsed by the game's owners or Microsoft. *Total Overdose* belongs to its owners.
