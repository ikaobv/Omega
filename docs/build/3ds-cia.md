# Installable package for Nintendo 3DS (.cia)

A `.cia` is installed once and then appears in the HOME menu, unlike a `.3dsx`, which is opened from the Homebrew Launcher. Installing it requires custom firmware (Luma3DS).

## Build

Besides devkitARM, libctru and 3dstools, you need [makerom](https://github.com/3DSGuy/Project_CTR) in the `PATH`. devkitPro doesn't distribute it. To build it, run `make deps program` in its `makerom` directory.

```
make PLATFORM=simulator TARGET=3ds epsilon.cia
```

Add `N3DS_RELEASE=1` for the files that are published: it replaces the "pruebas versión" description with the public one.

The result is `output/release/simulator/3ds/epsilon.cia`. Its version comes from `N3DS_TEST_VERSION`, in `build/targets.simulator.3ds.mak`.

## What the package contains

- `ion/src/simulator/3ds/assets/app.rsf`: title ID, permissions, memory and New 3DS settings.
  - The title ID is `000400000E3D5A00`, different from the one of the original Omega. Keep it: with another one the console would install a second application instead of replacing the previous version.
  - Services have to be listed there. An installed title only gets the ones in the list, and a `.3dsx` the ones Luma3DS gives to the Homebrew Launcher. `ptm:sysm`, for instance, sets the CPU speed, `gsp::Lcd` the brightness, and `mcu::HWC` reads the battery percentage. A `.3dsx` doesn't get the last one, so it only shows a range.
  - On New 3DS it runs at 804 MHz with the L2 cache and 124 MB of memory. Other models ignore those settings.
- The icon comes from `logo.png`. The name, the author and the description come from the `N3DS_APP_*` variables in `build/targets.simulator.3ds.mak`.
- `banner.bnr` is the banner of the HOME menu: an animated 3D model of the logo, with the surface z = cos(r) and the title. `banner.py` generates it, keeping the sound of the current file. It needs [pycgfx](https://github.com/skyfloogle/pycgfx) (MIT) and the font [Righteous](https://github.com/google/fonts/tree/main/ofl/righteous) (OFL):

  ```
  pip install numpy pillow fonttools mapbox_earcut gltflib
  python3 ion/src/simulator/3ds/assets/banner.py path/to/pycgfx path/to/Righteous-Regular.ttf
  ```

  The console doesn't accept models over 512 KiB, and the script stops if this one is. `banner.png` is the flat version, for web pages.

## Check it

`ctrtool epsilon.cia` lists the settings. The Azahar emulator installs the package with `azahar -i epsilon.cia`. It doesn't include the HOME menu, so check the banner and the HOME button on a console.
