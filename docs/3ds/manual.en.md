# Delta integrale user manual

[Español](manual.md) · **English**

Version 0.19 · Nintendo 3DS

Delta integrale turns the console into a graphing calculator. This manual explains how to install it, how to type on it and how to use what this fork adds to Omega and Epsilon: 3D graphs, matrices with steps, Lab, the QWERTY keyboard and QR import.

> [!WARNING]
> **Your data is saved automatically since version 0.23**, on the microSD card: scripts, functions, tables and settings. [What is kept and where it is](#what-is-saved-when-you-close). In 0.19 and earlier, everything is lost when you close the application.

## Contents

1. [Install and open](#install-and-open)
2. [First steps](#first-steps)
3. [Buttons and keyboards](#buttons-and-keyboards)
4. [2D graphs](#2d-graphs)
5. [3D graphs](#3d-graphs)
6. [3D regression](#3d-regression)
7. [Matrices](#matrices)
8. [Lab](#lab)
9. [Python](#python)
10. [Import from QR](#import-from-qr)
11. [Statistics, Regression, Sequences and Probability](#statistics-regression-sequences-and-probability)
12. [The other applications](#the-other-applications)
13. [Troubleshooting](#troubleshooting)

## Install and open

You need a console that can run homebrew. The application is designed for New Nintendo 3DS and is tested on a New 3DS XL. Download **one** of the two files from the [main page](../../README.en.md#downloads):

| File | Installation | How to open it |
| --- | --- | --- |
| `delta-integrale.cia` | Install it with FBI or another installer. Requires Luma3DS. | From its icon on the HOME Menu |
| `delta-integrale.3dsx` | Copy it to the `3ds` folder on the microSD card. | From the Homebrew Launcher |

**To update**, install the new `.cia`, which replaces the old one, or overwrite the `.3dsx`.

**To quit**, tap ⏻ in the top left corner of the calculator keyboard. If you see the QWERTY keyboard, press SELECT first.

## First steps

![Main menu and calculator keyboard](manual/en/home.png)

The top screen shows the application and the bottom one is the keyboard. Move with the D-pad, open with **A** and go back with **B**. **START** always takes you to the main menu.

**Choose your language.** The application starts in English. To change it, open **Settings**, the last application in the menu, and go to **Language**. This manual uses the names of the English interface.

**Choose degrees or radians.** The calculator starts in degrees. To work in radians, go to **Settings > Math options > Angle measure**. The top left corner shows the current unit: `deg` for degrees and `rad` for radians.

> [!IMPORTANT]
> Integrals, derivatives and graphs with sines or cosines are usually meant to be in radians. If a result looks absurd, check the unit first.

**Do a calculation.** Open **Calculation**, type the operation and press **A** or tap EXE. Press up on the D-pad to reuse earlier calculations.

**Switch tabs.** In applications with tabs, press **B** until a tab is highlighted, choose another with left or right and open it with **A**.

### What is saved when you close

Since version 0.23, the application saves your data to the microSD card by itself, a couple of seconds after each change and when you quit. It is all there again when you open it.

| Saved | Not saved |
| --- | --- |
| [Python scripts](#where-scripts-are-saved) | Calculation history and RPN stack |
| Functions, surfaces, sequences and equations, with their color and range | Framing and rotation of graphs |
| Variables and matrices stored with `sto→` | Probability parameters, including the tests |
| Data in Statistics, Regression (3D too), Matrices and Lab | Results and steps in Matrices: compute them again |
| Settings: angles, formats, language, font, dark mode, time difference with the console | Brightness |

Everything is in the `3ds/delta-integrale` folder on the microSD card: scripts in `scripts`, and the rest in `session.txt`. To keep a backup, copy that folder to your computer with the application closed.

## Buttons and keyboards

| Button | Action |
| --- | --- |
| D-pad | Move; rotate 3D graphs |
| A | OK |
| B | Back |
| X | `alpha`: the next key types its gray letter |
| Y | `shift`: the next key uses its red function |
| L and R | Type `-` and `+`; zoom out and in on 3D graphs |
| START | Main menu |
| SELECT | Switch between the two touch keyboards |
| Circle Pad | Rotate 3D graphs |
| C-stick | Zoom on 3D graphs, New 3DS only |
| 3D slider | Depth of 3D graphs |

In **Lab** and on the **Import from QR** screen, X and Y do something else, which is shown on the screen itself.

![Calculator keyboard and QWERTY keyboard](manual/teclados.png)

### Calculator keyboard

Each key has up to three uses: the large one, the red one (after `shift`) and the gray one (after `alpha`).

| To type | Press |
| --- | --- |
| `x` | `x,n,t` |
| `y` | `alpha`, then `3` |
| `z` | `alpha`, then `+` |
| `=` | `shift`, then `π` |
| A capital letter | `shift`, `alpha` and the letter |
| Several letters in a row | `alpha` twice, to lock it |

- **⌫** deletes one character; `shift` and ⌫ (`clear`) deletes everything.
- **The briefcase** opens the Toolbox, with functions, units and constants.
- **`var`** lists the variables and functions you have defined. To store a value, type for example `5`, `sto→` (`shift` and `xʸ`) and the name of the variable.
- **Parentheses close themselves** in `sin`, `cos` and similar functions. Leave them by pressing right on the D-pad; typing another `)` may give "Syntax error".

### QWERTY keyboard

It has every symbol Python uses. It opens by itself in the **Python** application. Anywhere else, press **SELECT** or choose **QWERTY keyboard** in the Toolbox (0.19 calls it "WASD keyboard").

- Tap the ⬆ arrow once for a capital letter or a red symbol, and twice to lock it.
- Hold ⌫ to keep deleting.
- ⬆ and the briefcase open `var`.
- The calculator icon in the bottom left corner returns to the other keyboard.

## 2D graphs

1. Open **Functions** and choose **Add function**.
2. Type the formula using `x`, for example `x^2-4`, and press **A**.
3. Move down to **Graph 2D** and press **A**. **Table** shows the values.

To use a ready-made function, open the Toolbox while editing and go to **2D functions**: there are 33, including polar and parametric curves.

To change a function, select its name, for example `f(x)`, and press **A**. There you will find the curve type, the plot range, the name and the switch that shows or hides it. **To delete it**, choose **Delete function**, at the end of those options. You can also select it in the list and tap ⌫ twice: the first tap deletes the formula and the second one, the function.

## 3D graphs

![3D equations in the Toolbox and a saddle](manual/en/graphs-3d.png)

1. Open **Functions** and choose **Add function**.
2. Type the equation **including its equals sign**, for example `z=x^2-y^2` or `x^2+y^2+z^2=4`, and press **A**. The equals sign is what makes it a surface.
3. Move down to the buttons, choose **Graph 3D** and press **A**.

There are also 24 ready-made surfaces: open the Toolbox while editing and go to **3D equations**.

| On the graph | Action |
| --- | --- |
| D-pad or Circle Pad | Rotate |
| R and L | Halve and double the range of the axes |
| C-stick | Move the image closer or farther without changing the axes |
| 3D slider | Adjust the depth |
| A | Return to the initial view |

**What cannot be shown.** Equations whose two sides touch without crossing, such as `(x+y)^2=0`, do not appear. Type the equivalent form instead, `x+y=0`.

## 3D regression

![Table of points and fitted plane](manual/en/regression-3d.png)

Fits a surface to a table of up to 100 points.

1. Open **Regression** and go to the **3D** tab.
2. Type the data in the X, Y and Z columns. **A** moves down to the next row, so filling in one column at a time is faster.
3. Under **Regression**, at the top, choose **Plane** (`z=a·x+b·y+c`) or **Quadratic** (`z=a·x²+b·y²+c·x·y+d·x+e·y+f`).
4. Choose **Graph 3D**. The coefficients and `r2` appear below the graph; the closer `r2` is to 1, the better the fit.

⌫ deletes the selected point. Press **A** on a column title to clear that column; clearing X deletes every point. If you see "Data not suitable", there are too few points or they are aligned: a plane needs at least 3 and a quadratic at least 6.

## Matrices

![Data, operations, result and steps of a system](manual/en/matrices.png)

Works with matrices up to 6×6 and shows every step. It uses exact fractions whenever it can.

1. Open **Matrices**. In the top row, the first button chooses the **operation** and **Size** changes the dimensions with left and right.
2. Type each number and press **A**: the cursor moves along the row and then down to the next one. You can type fractions such as `2/3`.
3. After the last number, **Compute** is selected. Press **A** again.
4. The **Result** tab shows the solution and **Steps** shows each operation. Whatever changes in a step is colored. If a matrix does not fit, scroll it with left and right.

| Operation | What it does |
| --- | --- |
| Gauss-Jordan | Solves the system `A·x = b` and tells you whether it has one solution, infinitely many or none |
| Reduced row form | Applies Gauss-Jordan to the matrix and gives its rank |
| Determinant | `det(A)` by Gaussian elimination |
| Inverse | Applies Gauss-Jordan to `[A\|I]` |
| Sum | `A + B` |
| Multiplication | `A·B` |

In **Sum** and **Multiplication**, a **Go to B** button appears for typing the second matrix; you also move to it when you finish the first one.

**Example.** To solve `2x+y−z=8`, `−3x−y+2z=−11`, `−2x+y+2z=−3`, choose Gauss-Jordan and type, row by row, `2 1 −1 8`, `−3 −1 2 −11` and `−2 1 2 −3`. The result is `x1 = 2`, `x2 = 3`, `x3 = −1`.

## Lab

![Settings and graph of the phase portrait](manual/en/lab.png)

Lab has 20 interactive tools in three sections. Choose one to see its settings:

- **Show the graph** opens it.
- **Example** goes through the prepared cases with left and right. It is the best way to start.
- **Formulas** can be changed by selecting them and typing. Angles are **always in radians**, whatever your settings say.
- **Settings that count things**, such as levels or subdivisions, are rounded to a whole number if you type a decimal.

On the graph:

| Button | Action |
| --- | --- |
| L and R | Lower and raise the selected setting |
| X | Go to the next setting |
| A | The tool's action |
| Y | Erase or restart, if the tool allows it |
| D-pad | Move the cursor; if there is none, rotate the scene |
| Circle Pad | Move the cursor in 2D; rotate in 3D |
| C-stick | Zoom in 3D |

The first line at the bottom gives the result and the second one reminds you of the buttons available at that moment.

### Vector calculus

| Tool | What it shows | A button |
| --- | --- | --- |
| Gradient | Level curves and the direction of steepest ascent | Climb from the cursor to a maximum |
| Curl | How much a field rotates at each point, in 2D or 3D | Play or pause |
| Divergence | Sources and sinks | Play or pause |
| Line integral | Work done by a field along a curve | Start or finish a hand-drawn curve |
| Flux through a surface | How much of the field goes in and out of a surface | — |
| Laplacian | Difference between a point and its surroundings | — |

### Dynamical systems

| Tool | What it shows | A button |
| --- | --- | --- |
| Streamlines | Movement of particles in a field | Drop particles |
| Phase portrait | Trajectories, equilibria and their type | Go to another equilibrium |
| Slope field | Tangents and isoclines of `y'=f(x,y)` | Draw the solution through the cursor |
| Geodesics | Shortest path between A and B on a surface | Switch the point you are moving |
| Strange attractors | Lorenz, Rössler, Chen, Halvorsen, Thomas and Aizawa | Play or pause |
| Poincaré section | Where an orbit crosses a plane | Play or pause |

### Topology and geometry

| Tool | What it shows | A button |
| --- | --- | --- |
| Homotopies | One shape deforming into another | Play or pause |
| Non-orientable surfaces | A normal that comes back reversed on Möbius and Klein surfaces | Play or pause |
| Morse theory | Critical points and level curves by height | Play or pause |
| Curvature | Gaussian or mean curvature at each point | — |
| Euler characteristic | The count `V−E+F` on a triangulation | Play or pause |
| Conformal maps | How `w=f(z)` transforms a grid | Play or pause |
| Parallel transport | Rotation of a vector carried around a loop. On a `z(x,y)` surface, the loop is a circle and you adjust its radius | Play or pause |
| Knots and links | Crossings, writhe and linking number | Deform or pause |

**Your own formulas.** Use the variables shown in each row: for example, `f(x,y)` accepts `x` and `y`. You can use the four operations, powers, `√`, `abs`, `ln`, `ℯ`, the trigonometric functions and their inverses, and `sinh`, `cosh` and `tanh`. Other functions give "This formula can't be used here".

## Python

> In 0.24 and earlier there is no **Add script from QR** button, **A** edits the script and you run it from the `···` menu.

The **Python** application opens the list of scripts, with four examples.

- **Create:** move down to **Add a script**, press **A** and type the name.
- **Add from a QR:** move down to the buttons, choose **Add script from QR** and press **A**. Point at the code, check the script and press **A** to save it: it is then selected in the list, ready to run. [How to create the QR](#import-from-qr).
- **Run:** select the script and press **A**. **B** returns to the list.
- **Edit:** select the three dots `···` to the right of the name, press **A** and choose **Edit script**. **B** returns to the list, and **A** then runs it. You can also rename, duplicate and delete it from that menu.
- **Try single commands:** choose **Python shell**.
- **Stop a script:** press **B**.

The Toolbox has loops, conditions and the modules `math`, `cmath`, `matplotlib.pyplot`, `turtle`, `random`, `kandinsky`, `ion`, `os` and `time`. The shell only imports the scripts that have **Auto import in shell** turned on.

### Where scripts are saved

Since version 0.23, scripts are saved automatically to the microSD card, even while you edit them: each change is written a couple of seconds after you stop typing, and when you quit. You don't have to press anything. When you open the application, they are back in the list, in the same order.

They are in the `3ds/delta-integrale/scripts` folder on the microSD card, one per `.py` file. With the application closed, you can:

- **Copy them to your computer** to keep a backup or edit them there.
- **Add scripts:** copy the `.py` file into that folder. The name can only contain unaccented letters, numbers and `_`.

Deleting a script on the calculator also deletes its file. Examples you delete do not come back; to recover them, delete `index.txt` from that folder. Scripts share 32 KB with functions: if you copy more than fits, the extra ones are not loaded, but their files are left untouched.

## Import from QR

Brings LaTeX formulas, Python scripts and data tables from your computer or phone to the console, using its rear camera.

### 1. Create the code

Open [generador-qr.html](../../herramientas/generador-qr.html) on GitHub, press the *Download raw file* button and open the downloaded file in your browser. It works offline and sends nothing to the internet.

![The QR generator page](manual/generador-qr.png)

The page is only in Spanish. These are the controls you need:

| On the page | Meaning |
| --- | --- |
| Abrir archivo | Open file |
| Ver un ejemplo | Show an example |
| Nombre del script | Script name |
| Decimales | Decimal separator: *Automático* (automatic), point or comma |
| Datos por QR | Data per QR: *Automático* (automatic), *Pocos* (little, for phones), *Normal* (for computers) and *Muchos* (a lot, large QR) |
| Cambio de QR | How often the QR changes |
| Pausar | Pause |
| Pantalla completa | Full screen |

1. Choose **LaTeX**, **Python** or **Datos** (data).
2. Paste the text or use **Abrir archivo**. If it is a script, give it a name.
3. Leave the code on the screen. Long texts are split into several QR codes that change by themselves.

QR codes made with other pages or applications also work, as long as they contain the text itself. In that case, the type is guessed from the content.

### 2. Scan it with the console

![Scanning a two-part QR and preview of a formula](manual/en/import-qr.png)

1. Go to the place where you want to insert the text: a calculation, a function, the Python editor or the shell.
2. Open the **Toolbox** and choose **Import from QR**.
3. Point the rear camera and move the console closer or farther until the QR code fills the yellow frame. The frame turns green when it detects a code. If there are several parts, hold the console still: they are read in any order, and the colored squares are the ones it already has.
4. Check the preview and choose:

| Button | Action |
| --- | --- |
| A | Insert. If the script cannot be inserted there, it is saved as a new one |
| X | Create a new script, when inserting is also possible |
| Y | Scan another QR |
| B | Close |
| Up and down | Scroll through a long script |

If a script with that name already exists, the new one gets a number, for example `roots2.py`. Only one-line scripts can be inserted in the shell.

You don't need the Toolbox to add a new script: in the script list of **Python**, use the **Add script from QR** button. Only scripts can be imported from there, not formulas.

### Which LaTeX can be imported

| Type | Examples |
| --- | --- |
| Fractions, roots and powers | `\frac{a}{b}`, `\sqrt{x}`, `\sqrt[3]{x}`, `x^{2}` |
| Functions | `\sin`, `\cos`, `\tan`, `\arcsin`, `\sinh`, `\ln`, `\log_{2}`, `\exp` |
| Integrals, sums and products **with limits** | `\int_{0}^{1} x \, dx`, `\sum_{n=1}^{10} n^2`, `\prod_{k=1}^{5} k` |
| Derivatives | `\frac{d}{dx}`, `\frac{d^2}{dx^2}` |
| Matrices and determinants | `pmatrix`, `bmatrix`, `vmatrix` |
| Combinations | `\binom{n}{k}` |

- From `f(x)=x^2`, only the right side is imported, `x^2`.
- Anything without an equivalent, such as `\pm` or `\lim`, shows a warning and inserts nothing.
- In Python, the formula is written in Python syntax (`x**2`, `sqrt(x)`). Integrals, derivatives and `\prod` products are not converted there.
- Before calculating formulas with sines or cosines, check whether you need [radians](#first-steps).

### Data tables

This comes with the next version.

1. On the page, choose **Datos** and paste one or two columns of numbers, copied from a spreadsheet or typed with `;`, commas or spaces between them. You can also open `.csv` files. The first line can have titles.
2. Below the QR code, check how many rows (*filas*) and columns (*columnas*) it found. If they are not what you expected, choose under **Decimales** whether you use a point or a comma.
3. On the console, open **Statistics** or **Regression**, press **A** on a column title and choose **Import from QR**. The imported data replaces the data in that series.

In Statistics, the second column is the frequencies; if there is only one column, they are all 1. Regression needs two columns, X and Y. There is room for 100 rows.

### Limits

A script can have up to 24 KB and 999 lines, and must fit in the calculator's memory: 32 KB shared by all scripts and functions. Importing is blocked in exam mode.

## Statistics, Regression, Sequences and Probability

These applications come from Epsilon and Omega. Here are the tools this fork adds in the next version.

![Cumulative frequencies, residuals, cobweb and hypothesis test](manual/en/statistics.png)

### Statistics

- **Cumulative** is a new tab. The graph shows what share of the data is not above each value; left and right move from one value to the next. **Table**, at the top, shows the frequencies and their sums.
- **Stats** adds the sample variance and the mode, with its frequency. If there are several modes, all of them appear; if every value has the same frequency, there is no mode.
- **Box** separates the outliers and draws them as dots: they are more than 1.5 times the interquartile range away from the box. The whiskers end at the last value that is not an outlier.

### Regression

In **Graph**, press **A** to open the options of the curve:

- **Residual plot:** the difference between each point and the curve. If the residuals have a clear shape, another model may be better.
- **Add to Functions:** adds the equation to the Functions application, where you can differentiate it, integrate it or find its zeros.
- **Compare models:** sorts all the models by their R². **A** uses the selected one. A model with more coefficients almost always has a higher R², which doesn't make it better.

### Sequences

In **Graph**, press **A** to open the options of the sequence:

- **Cobweb diagram:** for first-order recurrences that don't depend on n, such as `u(n+1)=0.5·u(n)+1`. Right moves one step forward and **A**, ten.
- **Limit and type:** tells whether it is arithmetic, geometric or other, whether it increases or decreases, and its limit. It is calculated from the first terms: it is an estimate, not a proof.

### Probability

- **Hypergeometric:** successes when drawing `n` items, without replacement, from a population of `N` that has `K` successes.
- **Negative binomial:** number of trials needed to get `r` successes. It counts all the trials, not only the failures.
- **Tests and intervals**, at the end of the list:

| Test | When to use it |
| --- | --- |
| Mean, known or unknown σ | Compare a mean with a value |
| Two means, known or unknown σ | Compare two independent samples. With unknown σ it uses Welch's method |
| Proportion and two proportions | Compare percentages of successes |
| Goodness of fit | See whether some frequencies follow the expected ones |
| Independence | See whether the rows and columns of a table are related |

Fill in the data, choose the alternative hypothesis **H1** and the significance level, and press **Compute**. The result gives the test statistic, the p-value and the decision, and for means and proportions also the confidence interval. For means, press **A** on **Data** to take it from a series in Statistics. If you see the warning about counts below 5, don't trust the result: you need more data.

## The other applications

These come from Epsilon and Omega and work the same way as there.

| Application | What it is for |
| --- | --- |
| Calculation | Operations, fractions, units, complex numbers and symbolic calculation |
| RPN | Reverse Polish notation calculator |
| Statistics | Histogram, box plot, [cumulative frequencies](#statistics) and measures of a data set |
| Probability | Binomial, normal, Poisson, Student and other distributions, and [hypothesis tests](#probability) |
| Equations | Equations and systems |
| Atomic | Periodic table |
| Sequences | Explicit and recursive sequences, with graph and table |
| Regression | Curve fitting in 2D, besides the 3D tab |
| Settings | Angles, result format, language, brightness, dark mode, date and time, and Python font |

The [NumWorks manual](https://www.numworks.com/manual/) explains them in detail. It describes a newer version than the one this fork is based on, so some screens differ.

### Screen, battery and clock

The following comes with 0.25. In 0.24 and earlier there is no dark mode, and the brightness and time settings have no effect.

- **Dark mode:** turn it on in **Settings > Dark mode**. It changes every application and the keyboards on the touch screen. Drawings made with Python keep their white background.
- **Brightness:** the one in Settings applies while you use the application. When you leave it or go to the HOME Menu, the console's own brightness comes back. On models that don't let it be read it has no effect: use the one in the HOME Menu.
- **Date and time:** changing them in Settings only affects the calculator, not the console's clock.
- **Battery:** the top right corner shows the percentage, with a lightning bolt while charging. The `.cia` shows the exact value. The `.3dsx` can't read it and shows a range: `>60%` means between 61 and 100.

### Exam mode

**Exam mode** erases your data when you turn it on and has no official validity on the console. What is saved on the microSD card is not erased: your data comes back when you leave that mode or open the application again. Anything you create during the exam is only saved if you leave the mode before closing. If you created something with the same name as one of your functions or variables, yours comes back.

## Troubleshooting

| Problem | Solution |
| --- | --- |
| My functions or tables have disappeared | Up to version 0.19 they are lost when you close the application. Since 0.23, check that the microSD card is the same one and that `3ds/delta-integrale/session.txt` exists. If there is a `session.old`, the application closed while reading the file and started from scratch: that is the previous one |
| I want to start from scratch | With the application closed, delete `3ds/delta-integrale/session.txt`. Scripts are left untouched |
| My scripts have disappeared | Up to version 0.19 they are lost when you close the application. Since 0.23, check that they are still in `3ds/delta-integrale/scripts` and that the microSD card is the same one |
| "The data couldn't be saved" | Check that the microSD card has free space and is not write-protected. If you renamed a script with the `os` module, use only unaccented letters, numbers and `_` |
| A sine, an integral or a graph gives strange values | Check whether the unit is `deg` or `rad` |
| "Syntax error" | Look for an extra parenthesis: some keys already type the closing one |
| The function with `y` does not appear in 3D | Type it with `z=` in front, or change its **Curve type** to **Surface** |
| "No surface is turned on" | Add a surface or turn it on in the function's options |
| There is no 3D effect | Raise the 3D slider. In Lab, the flat tools have no depth |
| The QR is not read | Raise the brightness of the screen showing it, use **Pantalla completa** (full screen) or choose **Pocos** (little) under **Datos por QR**. Move the console slowly closer or farther |
| "This can't be converted" | The formula uses the command shown below the warning. Remove it or type the formula by hand |
| "There is no space left" | Delete scripts or functions you do not use |
| The keyboard shows letters instead of numbers | Press SELECT |
| "The memory is full" | Delete scripts, functions or variables |

If you find another bug, report it in [this repository](https://github.com/ikaobv/Omega), not to NumWorks or Omega. Include the version, the console model and the steps to reproduce it.

---

Delta integrale is an unofficial fork of [Omega](https://github.com/Omega-Numworks/Omega) and [Epsilon](https://github.com/numworks/epsilon), developed with the assistance of artificial intelligence. It is distributed under the [CC BY-NC-SA 4.0](../../LICENSE.md) license.
