<!-- Si cambia uno de los README (español, inglés, francés), hay que cambiar los tres en el mismo PR. El español es el principal. -->
# Delta integrale

[Español](README.md) · **English** · [Français](README.fr.md)

![Delta integrale](ion/src/simulator/3ds/assets/banner.png)

A graphing calculator with stereoscopic 3D graphs for the Nintendo 3DS, designed for the New Nintendo 3DS. It is a fork of [Omega](https://github.com/Omega-Numworks/Omega), which is itself based on [Epsilon](https://github.com/numworks/epsilon), the operating system of NumWorks calculators.

> [!IMPORTANT]
> **Unofficial fork, developed with the assistance of artificial intelligence.** The code added here was written with Claude, by Anthropic. Its purpose is to extend and improve Epsilon on the console. It is not affiliated with or endorsed by NumWorks, the Omega team or Nintendo. Please report bugs in this version in [this repository](https://github.com/ikaobv/Omega), not to the original projects.

## Downloads

Current version: **0.19**. The changes in each version are listed in [CHANGELOG.md](CHANGELOG.md) (in Spanish), and all public versions are in [Releases](https://github.com/ikaobv/Omega/releases).

| Download | How to use it | Status |
| --- | --- | --- |
| **[delta-integrale.3dsx](https://github.com/ikaobv/Omega/raw/master/descargas/delta-integrale.3dsx)** | Copy it to the `3ds` folder on the microSD card and open it from the Homebrew Launcher. | Tested in an emulator |
| **[delta-integrale.cia](https://github.com/ikaobv/Omega/raw/master/descargas/delta-integrale.cia)** | Install it with FBI or another installer. It appears on the HOME Menu and replaces the previous version. Requires Luma3DS. | Tested in an emulator |
| **[generador-qr.html](https://github.com/ikaobv/Omega/raw/master/herramientas/generador-qr.html)** | Save it on your computer or phone and open it with your browser. It creates the QR codes for importing formulas and scripts, offline. The page is in Spanish; the manual translates its controls. | Tested in Chromium |

The code in this version, including reading QR codes with the camera, has also been tested on a New 3DS XL.

Since version 0.23, Python scripts, functions, tables and settings are saved automatically to the microSD card, in the `3ds/delta-integrale` folder, and come back when you open the application. The Calculation history is lost when you close it.

**[User manual](docs/3ds/manual.en.md)**: installation, keyboards, 3D graphs, matrices, Lab, Python and QR import.

## What this fork adds

- **Stereoscopic 3D graphs:** `z=f(x,y)` surfaces and equations in `x`, `y` and `z`, with depth controlled by the console's 3D slider.
- **Ready-made equations:** 24 3D surfaces and 33 2D functions in the Toolbox.
- **3D regression:** fits a plane or a quadratic surface to a table of points.
- **Matrices:** sum, multiplication, determinant, inverse, reduced row form and systems by Gauss-Jordan, with every step.
- **Lab:** 20 interactive tools for vector calculus, dynamical systems, topology and differential geometry.
- **QWERTY keyboard** on the touch screen, with every symbol Python uses. It opens by itself in the Python application, and from the Toolbox or with SELECT in the others.
- **Import from QR:** the camera reads LaTeX formulas and Python scripts from the Toolbox. The QR codes are created with [generador-qr.html](herramientas/generador-qr.html).
- **More statistics** (in the next version): hypothesis tests and confidence intervals, cumulative frequencies, outliers, residuals, comparison of regression models, cobweb diagrams and data tables from QR.
- **Dark mode** (in the next version): for every application and the touch screen keyboards, from Settings.
- **Adapted to the console:** the interface uses the full 400-pixel width of the top screen, with a redesigned touch keyboard on the bottom one.

![3D equations in the Toolbox and a saddle](docs/3ds/manual/en/graphs-3d.png)

![Matrices application](docs/3ds/manual/en/matrices.png)

### Lab

![Settings and graph of the phase portrait](docs/3ds/manual/en/lab.png)

- **Vector calculus:** gradient, curl, divergence, line integrals, flux through a surface and Laplacian.
- **Dynamical systems:** streamlines, phase portraits, slope fields with isoclines, geodesics, strange attractors and Poincaré sections.
- **Topology and geometry:** homotopies, non-orientable surfaces, Morse theory, Gaussian and mean curvature, Euler characteristic, conformal maps, parallel transport, and knots and links.

Every tool has examples and accepts your own formulas, with angles in radians. On the graph, L and R change the selected setting, X goes to the next setting, A performs the tool's action and Y erases or restarts. The D-pad moves the cursor; the Circle Pad moves it in 2D and rotates the scene in 3D.

## Controls

| Button | Action |
| --- | --- |
| Touch screen | Calculator keyboard |
| D-pad, A, B | Move, OK, back |
| X, Y | Alpha, Shift |
| L, R | `-` and `+`; on a 3D graph, zoom out and in |
| START | Main menu |
| SELECT | Switch between the calculator keys and the QWERTY keyboard |
| Circle Pad, C-stick | Rotate the 3D graph and zoom (C-stick on New 3DS only) |

## Credits

- **[NumWorks](https://www.numworks.com)** created [Epsilon](https://github.com/numworks/epsilon), the foundation of the whole project.
- **[The Omega team](https://github.com/Omega-Numworks)** and [its contributors](https://github.com/Omega-Numworks/Omega/graphs/contributors) created Omega, the RPN and Atomic applications and the first 3DS port.
- QR codes are read with [quirc](https://github.com/dlbeer/quirc), by Daniel Beer (ISC license), and generated with [qrcode-generator](https://github.com/kazuhikoarase/qrcode-generator), by Kazuhiko Arase (MIT license).
- The changes in this fork are by [ikaobv](https://github.com/ikaobv), with AI assistance.

## License

Epsilon, Omega and this fork are distributed under the [CC BY-NC-SA 4.0](LICENSE.md) license: you may share and modify them if you credit their authors, for non-commercial purposes and under the same license. NumWorks is a registered trademark of NumWorks SAS. Nintendo and Nintendo 3DS are registered trademarks of Nintendo.

---

Omega's original README, in English, is at the end of [README.md](README.md). It covers building, installing on NumWorks calculators and related repositories.
