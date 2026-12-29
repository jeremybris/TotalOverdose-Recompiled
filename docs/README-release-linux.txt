TOTAL OVERDOSE (XBOX) - RECOMPILED, LINUX BUILD
An unofficial native Linux port of the original Xbox version of Total Overdose.
https://github.com/jeremybris/TotalOverdose-Recompiled

This download contains NO game code and NO game data. You need your own copy of the game: a disc
image (.iso) of Total Overdose (USA, Europe) for the original Xbox, made from your own disc.
Not affiliated with or endorsed by the game's owners or Microsoft.


HOW TO START

The AppImage: make it executable, put your disc image (.iso) into a folder named "assets" beside it,
and start it. A disc image somewhere else:  ./TotalOverdose-*.AppImage --game "/path/Total Overdose.iso"

The archive (.tar.xz):
1. Extract the whole archive into a folder you can write to:  tar -xf TotalOverdose-*-Linux-x64.tar.xz
2. Copy your disc image (.iso) into the "assets" folder.
3. Start TotalOverdose (from a terminal: ./TotalOverdose).

The FIRST start translates the game's code from your disc image for your PC. A progress window
shows while it works; it takes a few minutes and happens only once.

To use a disc image where it is, without copying it:  ./TotalOverdose --game "/path/Total Overdose.iso"


REQUIREMENTS

A 64-bit x86 Linux with glibc 2.35 or newer (Ubuntu 22.04, Debian 12, Fedora 36, SteamOS 3 and
later). A graphics card and driver with Vulkan 1.3. X11 or Wayland.

If the archive has no "compiler/llvm" folder, the first start needs Clang and LLD from your system:
  Ubuntu / Debian:  sudo apt install clang lld
  Fedora:           sudo dnf install clang lld
  Arch:             sudo pacman -S clang lld


SETTINGS AND CONTROLS

OPTIONS > RECOMP in the main menu, or Back, A, OPTIONS > RECOMP in a mission. OPTIONS > CHEATS has
the game's cheat codes as switches, all off by default. F10 opens the settings anywhere.
The keyboard controls are listed on the project's page.


WHERE THINGS ARE

Beside the program; for the AppImage in ~/.local/share/TotalOverdose (or $XDG_DATA_HOME/TotalOverdose):

  hdd/ .................. your save games, the same files as the Windows build's
  settings.toml ......... your settings
  logs/ ................. the log of the last run
  TotalOverdose.so ...... the game's code, translated on your PC at the first start; the AppImage's is in build/

Keep TotalOverdose, libdxcompiler.so and the compiler and assets folders together.


KNOWN ISSUES

This is an early version: only the start of the game has been tested. The Linux build has only run
on a software Vulkan driver under X11. A real graphics card, a real controller, Wayland, HDR and
heard sound are untested.


CREDITS AND LICENCES

This program is under the MIT licence (LICENSE.txt). That does not cover the game.

Built on Xbox XBE Recomp by TGP482: https://github.com/TGP482/XboxXBE-Recomp (compiler/LICENSE).
The libraries built into the program are listed in compiler/THIRD_PARTY.txt. When the compiler
folder holds Clang and LLD, they are from the LLVM project (compiler/llvm/LLVM-LICENSE.txt), and the
notices of the libraries they need are in compiler/llvm/licenses.
libdxcompiler.so is Microsoft's DirectX Shader Compiler. The AppImage starts with the AppImage project's
runtime, whose licences are listed there: https://github.com/AppImage/type2-runtime The game belongs to its owners.
