# CTDC-nx

A native Nintendo Switch port of **Crazy Taxi** for the Sega Dreamcast, made by static
recompilation with [dream-recomp](https://github.com/phobos665/dream-recomp). This is the
Dreamcast version, original soundtrack included, not the mobile one. Crazy Taxi 2 comes next.

The game's own code is translated from the Dreamcast's SH-4 to native code ahead of time, and
runs on a recreation of the Dreamcast's hardware: graphics through Vulkan, sound through a
recreated sound chip, and the memory card as a file on the SD card.

## Status

Version 0.5.0. Crazy Taxi plays from start to finish on the Switch: Arcade and Original, every
work time, Crazy Box, options, saving and loading, and records.

- Full speed at 1224 MHz, the smallest CPU step above the system clock. A fresh install starts
  there. At the system's own clock (1020 MHz) the game runs at about 90% speed in the busiest
  scenes.
- 60 frames a second, every frame shown.
- Your saves live in `sdmc:/switch/crazytaxi/save/vmu_A1.bin`, a memory card image.

## Known issues

- At the system clock (1020 MHz) busy scenes slow down to about 0.8x to 0.9x. The default of
  1224 MHz avoids this. If you use sys-clk or Horizon OC, a profile there can override the
  port's own setting.
- No vibration: the Jump Pack is not emulated yet. The option can be switched on in the game, it
  just does nothing.
- The Rally Wheel is not supported. Play with the Switch's controllers.
- The port still uses dream-recomp's development interpreter for two tiny pieces of the game's
  code that run once per session. This works, and will be replaced by translated code in a later
  release.

## You need

- A Switch running custom firmware (Atmosphere) with the homebrew menu.
- Your own dump of the **USA** disc, as a CHD (one file) or a GDI (a .gdi file and its tracks).
  No game data is included in this project or its releases.

| Game | Product | Track 3 SHA-1 (raw 2352-byte sectors) |
|---|---|---|
| Crazy Taxi (USA) | MK-51035 V1.004 | 082c341f140904b9a63b984c2dce1ea276f7afdb |

## Install

1. Download `CTDC-nx-0.5.0.zip` from the Releases page.
2. Extract it to the root of your SD card. It creates `sdmc:/switch/crazytaxi/`.
3. Copy your disc dump into `sdmc:/switch/crazytaxi/disc/`: the .chd file, or the .gdi file
   with all of its track files. Any file name works, as long as it is the only dump there.
4. Start the homebrew menu through **title takeover**: hold R while starting any game. The
   Album applet does not give homebrew enough memory.
5. Pick Crazy Taxi. The first start takes the game's main program off your disc and saves it
   next to the NRO, so later starts are quicker.

## Playing

- **Minus** opens the port menu. Use **Screen** to switch between **4:3** and **Stretch**.
  Stretch fills the display horizontally and keeps the same camera view. New Switch
  installations start with Stretch. Saved screen settings are preserved.
- **Easy Controls** is on for new Switch installations. If you already have saved options
  or bindings, turn it on in the port menu. Use the game's default Dreamcast controller type.
  - **A** starts the game and confirms selections. **B** goes back. **Plus** pauses.
  - **ZR** selects Drive and accelerates. **ZL** brakes and selects Reverse. Keep holding
    it through the stop to back up. Hold both triggers to stay stopped at a pickup.
- Turn **Easy Controls** off for manual shifting and your full custom layout. While it is
  on, it takes over A, B, Plus, ZL and ZR. Your saved bindings stay on disk.
- The port menu also has the frame counter, volume, translucency, in-game resolution,
  CPU, GPU and memory clocks, and the option to quit.

## Reporting problems

Open an issue and attach the files from `sdmc:/switch/crazytaxi/`:

- `crazytaxi.log` and `crazytaxi.err.log` (this run) and `crazytaxi.prev.log` and
  `crazytaxi.prev.err.log` (the one before),
- any `crash_*.txt`.

Say what you were doing when it happened, and which CPU clock the port menu showed.

## Build

The Switch build runs on Linux, in devkitPro's toolchain image with NVK:

```
git submodule update --init --recursive
RELEASE=1 ./switch/docker_build.sh
```

It needs `games/crazytaxi/extracted/fs/1ST_READ.BIN` from your own disc, and writes
`out/sd/switch/crazytaxi/`. dream-recomp stays on its pinned commit; this project's changes to it
are the patches in `patches/dream-recomp/`, applied by the build. `CLAUDE.md` and
`docs/progress-log.md` have the details and the history.

Run `bash switch/tests/run.sh` on Linux with a C++20 compiler and the submodule
initialized to test the controls and both menu layouts. The tests apply the patches
in a temporary directory and need no disc or Switch SDK.

## Credits and licence

- dream-recomp by phobos665 (GPL-2.0): the recompiler, runtime and renderer.
- SA-nx: the patch set and Switch layer this builds on.
- Flycast, KallistiOS and dreamcast.wiki for hardware documentation, by way of dream-recomp.
- NVK (Mesa) for Vulkan on the Switch, from ghcr.io/danfromtico/switch-dev-legacy-vulkan (MIT).
- devkitPro and libnx.
- sp00nznet/crazytaxi for showing where a recompiled Crazy Taxi first stalls.

GPL-2.0, see `COPYING`. Crazy Taxi is a Sega game; this project is not affiliated with or
endorsed by Sega.
