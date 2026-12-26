# Installable package for Nintendo 3DS (.cia)

A `.cia` is installed once and then appears in the HOME menu, unlike a `.3dsx`, which is opened from the Homebrew Launcher. Installing it requires custom firmware (Luma3DS).

## Build

Besides devkitARM, libctru and 3dstools, you need [makerom](https://github.com/3DSGuy/Project_CTR) in the `PATH`. devkitPro doesn't distribute it. To build it, run `make deps program` in its `makerom` directory.

```
git submodule update --init
make PLATFORM=simulator TARGET=3ds epsilon.cia
```

The result is `output/release/simulator/3ds/epsilon.cia`. Its version comes from `N3DS_TEST_VERSION`, in `build/targets.simulator.3ds.mak`.

## What the package contains

- `ion/src/simulator/3ds/assets/app.rsf`: title ID, permissions, memory and New 3DS settings.
  - The title ID is `000400000E3D5A00`, different from the one of the original Omega. Keep it: with another one the console would install a second application instead of replacing the previous version.
  - Services have to be listed there. A `.3dsx` can use every service, but an installed title only gets the ones in the list. `ptm:sysm`, for instance, sets the CPU speed.
  - On New 3DS it runs at 804 MHz with the L2 cache and 124 MB of memory. Other models ignore those settings.
- The icon and the name are generated from `logo.png`.
- `banner.bnr` is the banner of the HOME menu.

## Check it

`ctrtool epsilon.cia` lists the settings. The Azahar emulator installs the package with `azahar -i epsilon.cia`. It doesn't include the HOME menu, so check the banner and the HOME button on a console.
