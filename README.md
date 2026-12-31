<!-- Si cambia uno de los README (español, inglés, francés), hay que cambiar los tres en el mismo PR. El español es el principal. -->
# Delta integrale

**Español** · [English](README.en.md) · [Français](README.fr.md)

![Delta integrale](ion/src/simulator/3ds/assets/banner.png)

Calculadora gráfica con gráficas 3D estereoscópicas para Nintendo 3DS, pensada para New Nintendo 3DS. Es un fork de [Omega](https://github.com/Omega-Numworks/Omega), que a su vez parte de [Epsilon](https://github.com/numworks/epsilon), el sistema de las calculadoras NumWorks.

> [!IMPORTANT]
> **Fork no oficial, desarrollado con asistencia de inteligencia artificial.** El código añadido aquí se escribió con Claude, de Anthropic. Su propósito es ampliar y mejorar Epsilon en la consola. No está afiliado a NumWorks, al equipo de Omega ni a Nintendo, y ninguno de ellos lo respalda. Los fallos de esta versión se comunican en [este repositorio](https://github.com/ikaobv/Omega), no a los proyectos originales.

## Descargas

Versión actual: **0.19**. Los cambios de cada versión están en [CHANGELOG.md](CHANGELOG.md), y todas las versiones públicas, en [Releases](https://github.com/ikaobv/Omega/releases).

| Descarga | Cómo se usa | Estado |
| --- | --- | --- |
| **[delta-integrale.3dsx](https://github.com/ikaobv/Omega/raw/master/descargas/delta-integrale.3dsx)** | Cópialo en la carpeta `3ds` de la microSD y ábrelo desde el Homebrew Launcher. | Probado en emulador |
| **[delta-integrale.cia](https://github.com/ikaobv/Omega/raw/master/descargas/delta-integrale.cia)** | Instálalo con FBI u otro instalador. Aparece en el menú HOME y sustituye a la versión anterior. Necesita Luma3DS. | Probado en emulador |
| **[generador-qr.html](https://github.com/ikaobv/Omega/raw/master/herramientas/generador-qr.html)** | Guárdalo en el PC o el móvil y ábrelo con el navegador. Crea los QR para importar fórmulas y scripts, sin conexión. | Probado en Chromium |

El código de esta versión, incluida la lectura de QR con la cámara, se ha probado también en una New 3DS XL.

Desde la versión 0.23, los scripts de Python, las funciones, las tablas y los ajustes se guardan solos en la microSD, en la carpeta `3ds/delta-integrale`, y vuelven a aparecer al abrir la aplicación. El historial de Cálculo se pierde al cerrarla.

**[Manual de usuario](docs/3ds/manual.md)**: instalación, teclados, gráficas 3D, matrices, Laboratorio, Python e importación por QR.

## Novedades de este fork

![Menú principal, superficie 3D y sistema resuelto en Matrices](docs/3ds/delta-integrale.png)

- **Gráficas 3D estereoscópicas:** superficies `z=f(x,y)` y ecuaciones en `x`, `y`, `z`, con profundidad regulada por el control 3D de la consola.
- **Ecuaciones listas para usar:** 24 superficies 3D y 33 funciones 2D en la Caja de herramientas.
- **Regresión 3D:** ajuste de un plano o de una superficie cuadrática a una tabla de puntos.
- **Matrices:** suma, multiplicación, determinante, inversa, forma reducida y sistemas por Gauss-Jordan, con todos los pasos.
- **Laboratorio:** 20 herramientas interactivas de cálculo vectorial, sistemas dinámicos, topología y geometría diferencial.
- **Teclado QWERTY:** con todos los signos de Python en la pantalla táctil. Se abre solo en la aplicación Python, y en las demás desde la Caja de herramientas o con SELECT.
- **Importar por QR:** la cámara lee fórmulas de LaTeX y scripts de Python desde la Caja de herramientas. Los QR se crean con [generador-qr.html](herramientas/generador-qr.html).
- **Más estadística** (en la próxima versión): contrastes de hipótesis e intervalos de confianza, frecuencias acumuladas, valores atípicos, residuos, comparación de modelos de regresión, diagramas de telaraña y tablas de datos por QR.
- **Modo oscuro** (en la próxima versión): para todas las aplicaciones y los teclados de la pantalla táctil, desde Configuración.
- **Adaptación a la consola:** interfaz a los 400 píxeles de ancho de la pantalla superior y teclado táctil rediseñado en la inferior.

![Funciones y superficies 3D](docs/3ds/graficas-3d.png)

![Aplicación Matrices](docs/3ds/matrices.png)

### Laboratorio

![Seis herramientas de Laboratorio](docs/3ds/laboratorio.png)

- **Cálculo vectorial:** gradiente, rotacional, divergencia, integrales de línea, flujo de superficie y laplaciano.
- **Sistemas dinámicos:** líneas de flujo, retratos de fase, campos de pendientes con isoclinas, geodésicas, atractores extraños y secciones de Poincaré.
- **Topología y geometría:** homotopías, superficies no orientables, teoría de Morse, curvatura gaussiana y media, característica de Euler, mapeos conformes, transporte paralelo, y nudos y enlaces.

Cada herramienta tiene ejemplos y admite fórmulas propias, con los ángulos en radianes. En el gráfico, L y R cambian el ajuste elegido, X pasa al siguiente ajuste, A hace la acción de la herramienta e Y borra o reinicia. La cruceta mueve el cursor; el Circle Pad lo mueve en 2D y gira la escena en 3D.

## Controles

| Botón | Acción |
| --- | --- |
| Pantalla táctil | Teclado de la calculadora |
| Cruceta, A, B | Moverse, OK, volver |
| X, Y | Alpha, Shift |
| L, R | `-` y `+`; en una gráfica 3D, alejar y acercar |
| START | Menú principal |
| SELECT | Cambiar entre las teclas de la calculadora y el teclado QWERTY |
| Circle Pad, C-stick | Girar la gráfica 3D y cambiar el zoom (el C-stick, solo en New 3DS) |

## Créditos

- **[NumWorks](https://www.numworks.com)** creó [Epsilon](https://github.com/numworks/epsilon), la base de todo el proyecto.
- **[El equipo de Omega](https://github.com/Omega-Numworks)** y [sus colaboradores](https://github.com/Omega-Numworks/Omega/graphs/contributors) crearon Omega, las aplicaciones RPN y Atomic y la primera adaptación a 3DS.
- La lectura de códigos QR usa [quirc](https://github.com/dlbeer/quirc), de Daniel Beer (licencia ISC), y el generador, [qrcode-generator](https://github.com/kazuhikoarase/qrcode-generator), de Kazuhiko Arase (licencia MIT).
- Los cambios de este fork son de [ikaobv](https://github.com/ikaobv), con asistencia de IA.

## Licencia

Epsilon, Omega y este fork se distribuyen con la licencia [CC BY-NC-SA 4.0](LICENSE.md): se pueden compartir y modificar citando a sus autores, sin fines comerciales y con la misma licencia. NumWorks es una marca registrada de NumWorks SAS. Nintendo y Nintendo 3DS son marcas registradas de Nintendo.

---

<details>
<summary><b>README original de Omega (en inglés)</b>: compilación, instalación en calculadoras NumWorks y repositorios relacionados</summary>

<p align="center"><img src="https://user-images.githubusercontent.com/12123721/160276449-891ac0fe-0034-45b0-b43f-0fcc81826dc0.png" /></p>

<p align="center">
  <a href="https://creativecommons.org/licenses/by-nc-sa/4.0/"><img alt="cc by-nc-sa 4.0" src="https://img.shields.io/badge/License-CC%20BY--NC--SA%204.0-525252.svg?labelColor=292929&logo=creative%20commons&style=for-the-badge" /></a>
  <a href="https://github.com/Omega-Numworks/Omega/issues"><img alt="Issues" src="https://img.shields.io/github/issues/Omega-Numworks/Omega.svg?labelColor=292929&logo=git&style=for-the-badge" /></a>
  <br/>
  <a href="https://discord.gg/X2TWhh9"><img alt="Discord" src="https://img.shields.io/discord/663420259851567114?color=blue&labelColor=292929&label=chat%20-%20discord&logo=discord&style=for-the-badge" /></a>
</p>

> [!NOTE]
> Vous ne comprenez pas l'anglais ? vous êtes francophone ? Regardez le [*LISEZ-MOI* français](./README.fr.md) !

> [!WARNING]
> *Update 31-07-2026*: This is the **experimental** branch of Omega. Its goal is to contain various modifications made by the original contributors, mostly on low-level stuff like porting Omega to newer Numworks devices. If you want to add real features, please consider contributing to [Upsilon ⭐️](https://github.com/UpsilonNumworks/Upsilon/).
>
> Development of Omega is still on hold for an indefinite periode of time.

> [!WARNING]
> *Update 02-02-2024*: The source code of Omega is on hold until a new version of Phi is released. Meanwhile, contributions will not be accepted/reviewed, so the project is marked as read-only to avoid confusion.
>
> - Check the [Upsilon Project ⭐️](https://github.com/UpsilonNumworks/Upsilon/) for a maintained version of Omega;
> - Omega is and will remain available. You can still get official support on [Discord](https://discord.gg/JpmjSH3).
> - Our side projects are still up and maintained ([Omega Guide](https://github.com/Omega-Numworks/Omega-Guide), [Omega Website](https://getomega.dev), [Omega Community](https://discord.gg/JpmjSH3), etc)

## About

Omega is a fork of Numworks' Epsilon, the OS that runs on their calculator, which brings many features to it. Omega is for the people who want to add features to the calculator, but cannot because they have been rejected by Numworks (for reasons that are 100% understandable!). [Try it online](https://getomega.web.app/simulator).

### Some new features
- Adding symbolic calculation back into the calculator
- An app for RPN
- External apps
- A theme engine
- New python features (os module, open method...)
- A periodic table app + all of the molar masses for the elements in the toolbox
- *And much more to discover...* [Complete changelog](https://github.com/Omega-Numworks/Omega/wiki/Changelog) | [Main new features + screenshots](https://github.com/Omega-Numworks/Omega/wiki/Main-features).

## Installation

### Automatic

You can install Omega automatically on our website [here](https://getomega.web.app/) in the "install" page.

<a href="https://getomega.web.app"><p align="center"><img alt="Omega Banner Discord" src="https://user-images.githubusercontent.com/12123721/86352956-e9000480-bc66-11ea-82b7-79fd7e56fa27.png" /></p></a>

### Manual

First of all, follow **step 1** [here](https://www.numworks.com/resources/engineering/software/build/). Then:

<details>
  <summary><b>Model n0100</b></summary>

(note: you can change the `EPSILON_I18N=en` flag to `fr`, `nl`, `pt`, `it`, `de`, `es` or `hu`).

```bash
git clone --recursive https://github.com/Omega-Numworks/Omega.git
cd Omega
make MODEL=n0100 clean
make MODEL=n0100 EPSILON_I18N=en OMEGA_USERNAME="{Your name, max 15 characters}" -j4
make MODEL=n0100 epsilon_flash
```

Important: Don't forget the `--recursive` tag, because Omega relies on submodules.
Also, you can change the number of processes that run in parallel during the build by changing the value of the `-j` flag.
  
</details>

<details>
  <summary><b>Model n0110</b></summary>

```bash
git clone --recursive https://github.com/Omega-Numworks/Omega.git
cd Omega
make clean
make OMEGA_USERNAME="{Your name, max 15 characters}" -j4
make epsilon_flash
```

Important: Don't forget the `--recursive` tag, because Omega relies on submodules.
Also, you can change the number of processes that run in parallel during the build by changing the value of the `-j` flag.
  
</details>

<details>
  <summary><b>Bin files</b></summary>
  
These can be used to distribute Omega (so that it can be flashed by anyone with [Webdfu_Numworks](https://ti-planet.github.io/webdfu_numworks/)).

```bash
git clone --recursive https://github.com/Omega-Numworks/Omega.git
cd Omega
make clean
make MODEL=n0100 OMEGA_USERNAME="" -j8
make MODEL=n0100 OMEGA_USERNAME="" binpack -j8
make OMEGA_USERNAME="" -j8
make OMEGA_USERNAME="" binpack -j8
```

Important: Don't forget the `--recursive` tag, because Omega relies on submodules.
Also, you can change the number of processes that run in parallel during the build by changing the value of the `-j` flag.
  
</details>

<details>
  <summary><b>Web simulator</b></summary>
  
First, install emsdk :

```bash
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
./emsdk install latest-fastcomp
./emsdk activate latest-fastcomp
source emsdk_env.sh
```

Then, compile Omega :

```bash
git clone --recursive https://github.com/Omega-Numworks/Omega.git
cd Omega
make clean
make PLATFORM=simulator TARGET=web OMEGA_USERNAME="{Your name, max 15 characters}" -j4
```

The simulator is now in `output/release/simulator/web/simulator.zip`

Important: Don't forget the `--recursive` tag, because Omega relies on submodules.
Also, you can change the number of processes that run in parallel during the build by changing the value of the `-j` flag.

</details>

<details>
  <summary><b>3DS Simulator</b></summary>
  
You need devkitPro and devkitARM installed and in your path (instructions [here](https://devkitpro.org/wiki/Getting_Started))

```bash
git clone --recursive https://github.com/Omega-Numworks/Omega.git
cd Omega
git checkout --recursive omega-dev
make PLATFORM=simulator TARGET=3ds -j
```
You can then put epsilon.3dsx on a SD card to run it from the HBC or use 3dslink to launch it over the network:

```bash
3dslink output/release/simulator/3ds/epsilon.3dsx -a <3DS' IP ADDRESS>
```

To get a `.cia` that can be installed, see [docs/build/3ds-cia.md](docs/build/3ds-cia.md).

</details>

If you need help, you can join our Discord server here : https://discord.gg/X2TWhh9

<a href="https://discord.gg/X2TWhh9"><p align="center"><img alt="Omega Banner Discord" src="https://user-images.githubusercontent.com/12123721/86287349-54ef5800-bbe8-11ea-80c1-34eb1f93eebd.png" /></p></a>
---

## Contributing

To contribute, please refer to the [Wiki](https://github.com/Omega-Numworks/Omega/wiki/Contributing)

## Related repositories

* [Omega Themes](https://github.com/Omega-Numworks/Omega-Themes)
* [Omega Website](https://github.com/Omega-Numworks/Omega-Website)
* [Omega RPN `APP`](https://github.com/Omega-Numworks/Omega-RPN)
* [Omega Atomic `APP`](https://github.com/Omega-Numworks/Omega-Atomic)
* [Omega Design](https://github.com/Omega-Numworks/Omega-Design)
* [Omega Discord Bot](https://github.com/Omega-Numworks/Omega-Discord-Bot)
* [Omega App Template `BETA`](https://github.com/Omega-Numworks/Omega-App-Template)
* [External Apps](https://github.com/Omega-Numworks/External-Apps)

## About Epsilon

Omega is a fork of Epsilon, a high-performance graphing calculator operating system. It includes eight apps that cover the high school mathematics curriculum.

You can try Epsilon straight from your browser in the [online simulator](https://www.numworks.com/simulator/).

## License

NumWorks is a registered trademark of NumWorks SAS, 24 Rue Godot de Mauroy, 75009 Paris, France.
Nintendo and Nintendo 3DS are registered trademarks of Nintendo of America Inc, 4600 150th Ave NE, Redmond, WA 98052, USA.
NumWorks SAS and Nintendo of America Inc aren't associated in any shape or form with this project.

* NumWorks Epsilon is released under a [CC BY-NC-SA License](https://creativecommons.org/licenses/by-nc-sa/4.0/legalcode).
* Omega is released under a [CC BY-NC-SA License](https://creativecommons.org/licenses/by-nc-sa/4.0/legalcode).


</details>
