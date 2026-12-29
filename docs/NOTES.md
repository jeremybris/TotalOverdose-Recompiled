# Total Overdose: technical notes

For playing and building, see the [README](../README.md).

An unofficial PC port of the original Xbox version of *Total Overdose* (2005), made by static recompilation: the game's
own code is translated to C++ ahead of time, and the console's kernel, Direct3D and DirectSound are provided by
[Xbox XBE Recomp](https://github.com/TGP482/XboxXBE-Recomp) (`sdk/`, with the local changes of earlier ports merged).

It holds no game files. You need your own copy of the disc: *Total Overdose (USA, Europe) (En,Fr,De,Es,It)*.

## Settings and hooks

`config/game.toml` was completed by hand after the first scan (see the "by hand" notes in it): do not regenerate it.

The three videos before the title screen are skipped. To see them, turn off SKIP INTRO VIDEOS in the settings, or
set `skip_intro = false` in `settings.toml`; START then skips each one, as on the console.

MAX FRAME RATE (DISPLAY on the RECOMP page, or `fps_cap` in `settings.toml`) goes from 30, the console's, to 144; it
starts at 60. The game moves by measured time, so its speed stays the same; what counts frames instead, the clock in slow
motion and the sound fades, is corrected in `src/game/hooks.cpp`. Loose clothing still moves at about 30 a second.

The game waits for an idle graphics chip at the start of each frame. The port waits only until its render thread has read
the game's memory (`Backend::Idle`), not for the PC's graphics card: that made uneven frames at high rates. A normal log
(`logs/totaloverdose.log`) has a "stutter" line for each gap in the pictures from 25 ms up (50 ms with a cap below 60).

SOFT FOCUS (GRAPHICS on the RECOMP page, or `soft_focus` in `settings.toml`) is off by default. The game draws its
picture at 720x960 and shrinks it to 720x480 with the console's soft quincunx filter, which blurs a high resolution
picture. Off, the shrink keeps the detail; on, the picture is about as soft as on the console. Without it edges are
harder: MSAA smooths them.

SOFT SMOKE (GRAPHICS on the RECOMP page, or `soft_smoke = true` in `settings.toml`) fades smoke, dust and fire out
where they meet the ground or a wall, in place of the hard line the console draws there. It is off by default.

GUN VIBRATION (GENERAL on the RECOMP page, or `gun_vibration` in `settings.toml`) makes the controller vibrate whenever
the ammunition of the player's weapon goes down, and for shots that cost none, with the request the game sends for its
shotguns. The game's own vibration setting must be on too. It is on by default; off, only the shotguns vibrate, as on the
console. The log names each controller and says when one refuses to vibrate.

CHEATS, a row of its own in the game's Options menu (in a mission: Back, A, OPTIONS), has the game's four cheat codes as
switches, all off by default; F10 has them too. The code that turns on cheat mode is not needed. On, a cheat keeps its
effect: loco moves and rewinds stay at their most, every weapon stays there and an empty one gets a magazine, and damage is
healed at once (a single hit that kills still does). Off, it takes back what it gave, but not
weapons the player found meanwhile; one in hand goes when the player changes to another. The switches are kept in `settings.toml` as `cheat_loco`, `cheat_weapons`, `cheat_rewinds` and
`cheat_health`.

The settings are on F10 (Back + Start on the controller) and in the game's own menu, both the main menu's and a
mission's: OPTIONS, RECOMP (`src/game/recomp_menu.cpp`). Left and right on PAGE go through the sections; a change applies
and is saved at once, and Y restores all of them but the cheats, which have their own page and their own Y. The controllers of players 1 to 4 are only on F10.

## Test

`SLOT=0 bash tools/test.sh <name> <seconds,..> "" tools/scripts/<script>.txt` plays a scripted run in its own copy
(`out/sweep/<slot>`) and saves pictures and the log to `analysis/` (make that folder first). It takes the
disc image from `out/build/release/assets/TotalOverdose.iso`; the pictures need Python with Pillow. The older
scripts press START through the intro videos: run them with `SETTINGS=skip_intro=false`. `NOBUILD=1` skips the build, `RENDERER=`,
`SIZE=1280x720` and `SETTINGS=a=1,b=2` change the settings. Scripts are described in `src/common/pad_input.cpp`.

`tools/fn.py` prints a game function from `generated/`, `tools/who.py` its callers, `tools/field.py` the uses of a script field and
`tools/pace.py` the frame pacing in a log.

## State (28 December 2026)

Checked with scripted runs on Windows: the logo videos, title, menus, opening story and the start of the first mission
(cable slide, tutorial messages, walking, shooting, pause) run at 30, 60 and up to 144 frames a second with sound, in 16:9
and 4:3, on Direct3D 12, Direct3D 11 and Vulkan. The game writes its save files (`hdd/E/UDATA/53430010`).

Vibration: the game itself asks for it only for the player's two shotguns, damage, death, hard landings, explosions and
vehicles. With GUN VIBRATION on, each bullet the player's submachine gun loses in the first mission sets the left motor to
40%, until 0.3 s after the last one; other characters' shots do not, and off, none do. The motors stop when the game is
closed or loses the focus. One Bluetooth controller accepted vibration sent to it directly. Not fired: the other
guns; the special move's shots were set off by a test alone.

Cheats: in the first mission each was switched on and off, from the main menu, in play and from the start; off brought back
the weapons, rounds, loco moves and rewinds of before, also after a rewind. Not tried: later missions, scenes that take the
weapons away, a save made with cheats on.

Not checked: finishing a mission, loading a save, later missions, driving, a real controller and its vibration, how the
sound compares with the console, Linux.

Changes to the SDK made for this game, marked "local change (Total Overdose port)":

- `xdk/dsound.cpp`: `IDirectSoundBuffer_SetNotificationPositions`, which the streamed music waits on.
- `xdk/d3d8.cpp`: immediate mode vertices that are already on the screen (`D3DFVF_XYZRHW`).
- `app/main.cpp` (`ByLauncher`), `app/game_code.cpp`, `app/game_code_linux.cpp`, `app/game_files.cpp`, `cpu/dispatch.cpp`: under RecompLauncher (`RECOMPLAUNCHER=1`) a finished build starts the game without a press, a missing copy ends with exit code 2 and no box, and `missed.txt` goes into the data folder.
- `gpu/render_thread.cpp`: `Idle`, which waits for the render thread only.
- `app/game_files.cpp`: a lone `default.xbe` beside a disc image does not count as the extracted game.
- `app/panel.h`, `app/panel.cpp`: `RestoreSettings` and `MenuRow::fixed`, for the RECOMP page in the game's menu.
- `gpu/shaders.cpp`: a texture stage can read the specular colour while `D3DRS_SPECULARENABLE` is off; the world's
  light is in it.
- `gpu/shaders.*`, `gpu/backend_common.*`, `gpu/target.h`, `gpu/d3d11.cpp`, `gpu/d3d12.cpp`, `gpu/vulkan.cpp`: `SoftDraw` and
  `BindSoftDepth`, the SOFT SMOKE setting.
- `gpu/backend_common.h` (`ScreenSized`): MSAA also takes a scene of twice the screen's lines, as this game draws it.
- `gpu/backend_common.cpp` (`TapBox`), `gpu/shaders.h`: the SOFT FOCUS setting.
- `app/panel.cpp`, `app/window_linux.cpp` (`HidesCursor`, `MouseMessage`): the panel tells controller and mouse apart on Linux too, where it did not compile.
- `app/game_info.h`, `app/settings.cpp`: `top_fps_cap`, the highest MAX FRAME RATE offered.
- `kernel/files.cpp`: the save drive has a console's size; the game reads 8 GiB free as none.
