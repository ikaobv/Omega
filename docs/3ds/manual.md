# Manual de usuario de Delta integrale

**Español** · [English](manual.en.md)

Versión 0.19 · Nintendo 3DS

Delta integrale convierte la consola en una calculadora gráfica. Este manual explica cómo instalarla, cómo escribir en ella y cómo usar lo que este fork añade a Omega y Epsilon: gráficas 3D, matrices con pasos, Laboratorio, teclado QWERTY e importación por QR.

> [!WARNING]
> **Tus datos se guardan solos desde la versión 0.23**, en la microSD: scripts, funciones, tablas y ajustes. [Qué se conserva y dónde está](#qué-se-guarda-al-cerrar). En la 0.19 y anteriores se pierde todo al cerrar la aplicación.

## Índice

1. [Instalar y abrir](#instalar-y-abrir)
2. [Primeros pasos](#primeros-pasos)
3. [Botones y teclados](#botones-y-teclados)
4. [Gráficas 2D](#gráficas-2d)
5. [Gráficas 3D](#gráficas-3d)
6. [Regresión 3D](#regresión-3d)
7. [Matrices](#matrices)
8. [Laboratorio](#laboratorio)
9. [Python](#python)
10. [Importar por QR](#importar-por-qr)
11. [Estadística, Regresión, Sucesión y Probabilidad](#estadística-regresión-sucesión-y-probabilidad)
12. [Las demás aplicaciones](#las-demás-aplicaciones)
13. [Solución de problemas](#solución-de-problemas)

## Instalar y abrir

Necesitas una consola con software casero (*homebrew*). La aplicación está pensada para New Nintendo 3DS y se prueba en una New 3DS XL. Descarga **uno** de los dos archivos de la [página principal](../../README.md#descargas):

| Archivo | Instalación | Cómo se abre |
| --- | --- | --- |
| `delta-integrale.cia` | Instálalo con FBI u otro instalador. Necesita Luma3DS. | Desde su icono del menú HOME |
| `delta-integrale.3dsx` | Cópialo en la carpeta `3ds` de la microSD. | Desde el Homebrew Launcher |

**Para actualizar**, instala el `.cia` nuevo, que sustituye al anterior, o reemplaza el `.3dsx`.

**Para salir**, toca ⏻ en la esquina superior izquierda del teclado de la calculadora. Si ves el teclado QWERTY, pulsa antes SELECT.

## Primeros pasos

![Menú principal y teclado de la calculadora](manual/inicio.png)

La pantalla superior muestra la aplicación y la inferior es el teclado. Muévete con la cruceta, abre con **A** y vuelve con **B**. **START** lleva siempre al menú principal.

**Pon el idioma en español.** Si no aparece así, abre la última aplicación del menú, *Settings*, entra en *Language* y elige *Español*. Los nombres de este manual son los de la interfaz en español.

**Elige grados o radianes.** La calculadora empieza en grados. Para trabajar con radianes, ve a **Configuración > Matemáticas > Medida del ángulo**. La esquina superior izquierda muestra la unidad activa: `gra` son grados y `rad`, radianes.

> [!IMPORTANT]
> Las integrales, derivadas y gráficas con senos o cosenos suelen estar pensadas en radianes. Si un resultado parece absurdo, mira primero la unidad.

**Haz un cálculo.** Abre **Cálculo**, escribe la operación y pulsa **A** o toca EXE. Con la cruceta hacia arriba puedes recuperar cálculos anteriores.

**Cambia de pestaña.** En las aplicaciones con pestañas, pulsa **B** hasta que se resalte una, elige otra con izquierda o derecha y ábrela con **A**.

### Qué se guarda al cerrar

Desde la versión 0.23, la aplicación guarda sola tus datos en la microSD, un par de segundos después de cada cambio y al salir. Al abrirla vuelven a estar.

| Se guarda | No se guarda |
| --- | --- |
| [Scripts de Python](#dónde-se-guardan-los-scripts) | Historial de Cálculo y pila de RPN |
| Funciones, superficies, sucesiones y ecuaciones, con su color y su intervalo | Encuadre y giro de las gráficas |
| Variables y matrices guardadas con `sto→` | Parámetros de Probabilidad, incluidos los contrastes |
| Datos de Estadística, Regresión (también 3D), Matrices y Laboratorio | Resultados y pasos de Matrices: vuelve a calcularlos |
| Configuración: ángulos, formatos, idioma, tipografía, modo oscuro, diferencia de hora con la consola | Brillo |

Está todo en la carpeta `3ds/delta-integrale` de la microSD: los scripts en `scripts`, y lo demás en `session.txt`. Para tener una copia, copia esa carpeta al PC con la aplicación cerrada.

## Botones y teclados

| Botón | Acción |
| --- | --- |
| Cruceta | Moverse; girar las gráficas 3D |
| A | OK |
| B | Volver |
| X | `alpha`: la siguiente tecla escribe su letra gris |
| Y | `shift`: la siguiente tecla hace su función roja |
| L y R | Escriben `-` y `+`; alejan y acercan las gráficas 3D |
| START | Menú principal |
| SELECT | Cambia entre los dos teclados táctiles |
| Circle Pad | Girar las gráficas 3D |
| C-stick | Zoom de las gráficas 3D, solo en New 3DS |
| Control deslizante 3D | Profundidad de las gráficas 3D |

En **Laboratorio** y en la pantalla de **Importar por QR**, X e Y tienen otro uso, que se indica en la propia pantalla.

![Teclado de la calculadora y teclado QWERTY](manual/teclados.png)

### Teclado de la calculadora

Cada tecla tiene hasta tres usos: el grande, el rojo (después de `shift`) y el gris (después de `alpha`).

| Para escribir | Pulsa |
| --- | --- |
| `x` | `x,n,t` |
| `y` | `alpha` y después `3` |
| `z` | `alpha` y después `+` |
| `=` | `shift` y después `π` |
| Una letra mayúscula | `shift`, `alpha` y la letra |
| Varias letras seguidas | `alpha` dos veces, para bloquearlo |

- **⌫** borra un carácter; `shift` y ⌫ (`clear`) borra todo.
- **La maleta** abre la Caja de herramientas, con funciones, unidades y constantes.
- **`var`** muestra las variables y funciones que has definido. Para guardar un valor, escribe por ejemplo `5`, `sto→` (`shift` y `xʸ`) y el nombre de la variable.
- **Los paréntesis se cierran solos** en `sin`, `cos` y funciones parecidas. Sal del paréntesis con la cruceta hacia la derecha; si escribes otro `)`, puede aparecer «Error sintáctico».

### Teclado QWERTY

Tiene todos los signos de Python. Se abre solo en la aplicación **Python**. En las demás, pulsa **SELECT** o elige **Teclado QWERTY** en la Caja de herramientas (en la 0.19 aparece como "Teclado WASD").

- Toca la flecha ⬆ una vez para una mayúscula o un signo rojo, y dos veces para bloquearla.
- Mantén ⌫ para borrar seguido.
- ⬆ y la maleta abren `var`.
- El icono de calculadora, abajo a la izquierda, vuelve al otro teclado.

## Gráficas 2D

1. Abre **Función** y elige **Agregar una función**.
2. Escribe la fórmula con `x`, por ejemplo `x^2-4`, y pulsa **A**.
3. Baja hasta **Gráfico 2D** y pulsa **A**. **Tabla** muestra los valores.

Para usar una función ya preparada, abre la Caja de herramientas mientras editas y entra en **Funciones 2D**: hay 33, incluidas curvas polares y paramétricas.

Para cambiar una función, selecciona su nombre, por ejemplo `f(x)`, y pulsa **A**. Ahí están el tipo de curva, el rango, el nombre y el interruptor que la muestra u oculta. **Para eliminarla**, elige **Eliminar la función**, al final de esas opciones. También puedes seleccionarla en la lista y tocar ⌫ dos veces: la primera borra la fórmula y la segunda, la función.

## Gráficas 3D

![Ecuaciones 3D de la Caja de herramientas y una silla de montar](manual/graficas-3d.png)

1. Abre **Función** y elige **Agregar una función**.
2. Escribe la ecuación **con su signo igual**, por ejemplo `z=x^2-y^2` o `x^2+y^2+z^2=4`, y pulsa **A**. El signo igual hace que se reconozca como superficie.
3. Baja hasta los botones, elige **Gráfico 3D** y pulsa **A**.

También hay 24 superficies preparadas: abre la Caja de herramientas mientras editas y entra en **Ecuaciones 3D**.

| En la gráfica | Acción |
| --- | --- |
| Cruceta o Circle Pad | Girar |
| R y L | Reducir y ampliar a la mitad o al doble el rango de los ejes |
| C-stick | Acercar y alejar la imagen sin cambiar los ejes |
| Control deslizante 3D | Ajustar la profundidad |
| A | Volver a la vista inicial |

**Qué no se puede ver.** Las ecuaciones cuyos dos lados se tocan sin cruzarse, como `(x+y)^2=0`, no aparecen. En ese caso escribe la forma equivalente, `x+y=0`.

## Regresión 3D

![Tabla de puntos y plano ajustado](manual/regresion-3d.png)

Ajusta una superficie a una tabla de hasta 100 puntos.

1. Abre **Regresión** y ve a la pestaña **3D**.
2. Escribe los datos en las columnas X, Y y Z. **A** baja a la fila siguiente, así que es más rápido rellenar por columnas.
3. En **Regresión**, arriba, elige **Plano** (`z=a·x+b·y+c`) o **Cuadrática** (`z=a·x²+b·y²+c·x·y+d·x+e·y+f`).
4. Elige **Gráfico 3D**. Debajo de la gráfica aparecen los coeficientes y `r2`; cuanto más cerca de 1 está `r2`, mejor es el ajuste.

⌫ elimina el punto seleccionado. **A** sobre el título de una columna permite borrarla; si borras la X, se eliminan todos los puntos. Si aparece «Datos no adecuados», faltan puntos o están alineados: un plano necesita al menos 3 y una cuadrática, al menos 6.

## Matrices

![Datos, operaciones, resultado y pasos de un sistema](manual/matrices.png)

Trabaja con matrices de hasta 6×6 y enseña todos los pasos. Usa fracciones exactas siempre que puede.

1. Abre **Matrices**. En la fila superior, el primer botón elige la **operación** y **Tamaño** cambia las dimensiones con izquierda y derecha.
2. Escribe cada número y pulsa **A**: el cursor avanza por la fila y luego baja a la siguiente. Puedes escribir fracciones como `2/3`.
3. Después del último número queda seleccionado **Calcular**. Pulsa **A** otra vez.
4. La pestaña **Resultado** muestra la solución y **Pasos**, cada operación. Lo que cambia en cada paso aparece en color. Si una matriz no cabe, desplázala con izquierda y derecha.

| Operación | Qué hace |
| --- | --- |
| Gauss-Jordan | Resuelve el sistema `A·x = b` e indica si tiene una solución, infinitas o ninguna |
| Forma reducida | Aplica Gauss-Jordan a la matriz y da su rango |
| Determinante | `det(A)` por el método de Gauss |
| Inversa | Aplica Gauss-Jordan a `[A\|I]` |
| Suma | `A + B` |
| Multiplicación | `A·B` |

En **Suma** y **Multiplicación** aparece el botón **Ir a B** para escribir la segunda matriz; también se pasa a ella al terminar la primera.

**Ejemplo.** Para resolver `2x+y−z=8`, `−3x−y+2z=−11`, `−2x+y+2z=−3`, elige Gauss-Jordan y escribe por filas `2 1 −1 8`, `−3 −1 2 −11` y `−2 1 2 −3`. El resultado es `x1 = 2`, `x2 = 3`, `x3 = −1`.

## Laboratorio

![Ajustes y gráfica del retrato de fase](manual/laboratorio.png)

Son 20 herramientas interactivas en tres secciones. Elige una y verás sus ajustes:

- **Ver la gráfica** la abre.
- **Ejemplo** recorre los casos preparados con izquierda y derecha. Es la mejor forma de empezar.
- **Las fórmulas** se cambian seleccionándolas y escribiendo. Los ángulos están **siempre en radianes**, sin importar la configuración.
- **Los ajustes que cuentan cosas**, como los niveles o las subdivisiones, se redondean al entero si escribes un decimal.

Dentro de la gráfica:

| Botón | Acción |
| --- | --- |
| L y R | Bajar y subir el ajuste elegido |
| X | Pasar al ajuste siguiente |
| A | Acción de la herramienta |
| Y | Borrar o reiniciar, si la herramienta lo permite |
| Cruceta | Mover el cursor; si no hay, girar la escena |
| Circle Pad | Mover el cursor en 2D; girar en 3D |
| C-stick | Zoom en 3D |

La primera línea inferior da el resultado y la segunda recuerda los botones que sirven en ese momento.

### Cálculo vectorial

| Herramienta | Qué muestra | Botón A |
| --- | --- | --- |
| Gradiente | Curvas de nivel y dirección de máximo crecimiento | Subir desde el cursor hasta un máximo |
| Rotacional | Cuánto gira un campo en cada punto, en 2D o 3D | Animar o pausar |
| Divergencia | Fuentes y sumideros | Animar o pausar |
| Integral de línea | Trabajo de un campo a lo largo de una curva | Empezar o terminar una curva dibujada a mano |
| Flujo de superficie | Cuánto campo entra y sale por una superficie | — |
| Laplaciano | Diferencia entre un punto y su entorno | — |

### Sistemas dinámicos

| Herramienta | Qué muestra | Botón A |
| --- | --- | --- |
| Líneas de flujo | Movimiento de partículas en un campo | Soltar partículas |
| Retrato de fase | Trayectorias, equilibrios y su tipo | Ir a otro equilibrio |
| Campo de pendientes | Tangentes e isoclinas de `y'=f(x,y)` | Trazar la solución que pasa por el cursor |
| Geodésicas | Camino más corto entre A y B en una superficie | Cambiar el punto que mueves |
| Atractores extraños | Lorenz, Rössler, Chen, Halvorsen, Thomas y Aizawa | Animar o pausar |
| Sección de Poincaré | Dónde cruza una órbita un plano | Animar o pausar |

### Topología y geometría

| Herramienta | Qué muestra | Botón A |
| --- | --- | --- |
| Homotopías | Una figura que se deforma en otra | Animar o pausar |
| Superficies no orientables | Una normal que vuelve invertida en Möbius y Klein | Animar o pausar |
| Teoría de Morse | Puntos críticos y curvas de nivel según la altura | Animar o pausar |
| Curvatura | Curvatura gaussiana o media en cada punto | — |
| Característica de Euler | Recuento `V−E+F` en una triangulación | Animar o pausar |
| Mapeos conformes | Cómo `w=f(z)` transforma una cuadrícula | Animar o pausar |
| Transporte paralelo | Giro de un vector tras recorrer un lazo. En una superficie `z(x,y)`, el lazo es un círculo y se ajusta su radio | Animar o pausar |
| Nudos y enlaces | Cruces, retorcimiento y número de enlace | Deformar o pausar |

**Fórmulas propias.** Usa las variables que indica cada fila: por ejemplo, `f(x,y)` admite `x` e `y`. Se aceptan las cuatro operaciones, potencias, `√`, `abs`, `ln`, `ℯ`, las funciones trigonométricas y sus inversas, y `sinh`, `cosh` y `tanh`. Con otras funciones aparece «Esta fórmula no se puede usar aquí».

## Python

> En la 0.24 y anteriores no está el botón **Añadir archivo desde QR**, **A** edita el script y se ejecuta desde el menú `···`.

La aplicación **Python** abre la lista de scripts con cuatro ejemplos.

- **Crear:** baja hasta **Agregar un archivo**, pulsa **A** y escribe el nombre.
- **Añadir desde un QR:** baja hasta los botones, elige **Añadir archivo desde QR** y pulsa **A**. Apunta al código, revisa el script y pulsa **A** para guardarlo: queda seleccionado en la lista, listo para ejecutarlo. [Cómo crear el QR](#importar-por-qr).
- **Ejecutar:** selecciona el script y pulsa **A**. Con **B** vuelves a la lista.
- **Editar:** selecciona los tres puntos `···` a la derecha del nombre, pulsa **A** y elige **Editar el archivo**. Con **B** vuelves a la lista, y con **A** lo ejecutas. En ese menú también puedes renombrar, duplicar y eliminar.
- **Probar órdenes sueltas:** elige **Interprete de comandos**.
- **Detener un script:** pulsa **B**.

En la Caja de herramientas están los bucles, las condiciones y los módulos `math`, `cmath`, `matplotlib.pyplot`, `turtle`, `random`, `kandinsky`, `ion`, `os` y `time`. El intérprete importa solo los scripts que tienen activada la **Importación auto en intérprete**.

### Dónde se guardan los scripts

Desde la versión 0.23, los scripts se guardan solos en la microSD, también mientras los editas: el cambio se escribe un par de segundos después de dejar de teclear, y al salir. No hay que pulsar nada. Al abrir la aplicación vuelven a estar en la lista, en el mismo orden.

Están en la carpeta `3ds/delta-integrale/scripts` de la microSD, uno por archivo `.py`. Con la aplicación cerrada, puedes:

- **Copiarlos al PC** para tener una copia o editarlos allí.
- **Añadir scripts:** copia el archivo `.py` en esa carpeta. El nombre solo puede tener letras sin acento, números y `_`.

Al eliminar un script en la calculadora se borra también su archivo. Los ejemplos que elimines no vuelven a aparecer; para recuperarlos, borra `index.txt` de esa carpeta. Los scripts comparten 32 KB con las funciones: si copias más de lo que cabe, los que sobran no se cargan, pero sus archivos no se tocan.

## Importar por QR

Pasa fórmulas de LaTeX, scripts de Python y tablas de datos del PC o el móvil a la consola, usando su cámara trasera.

### 1. Crea el código

Abre [generador-qr.html](../../herramientas/generador-qr.html) en GitHub, pulsa el botón de descarga (*Download raw file*) y abre el archivo descargado en tu navegador. Funciona sin conexión y no envía nada a internet.

![Página del generador de QR](manual/generador-qr.png)

1. Elige **LaTeX**, **Python** o **Datos**.
2. Pega el texto o usa **Abrir archivo**. Si es un script, ponle nombre.
3. Deja el código a la vista. Los textos largos se reparten en varios QR que van cambiando solos.

También sirven los QR hechos con otras páginas o aplicaciones, si contienen directamente el texto. En ese caso el tipo se deduce del contenido.

### 2. Léelo con la consola

![Lectura de un QR de dos partes y vista previa de una fórmula](manual/importar-qr.png)

1. Colócate donde quieras insertar el texto: un cálculo, una función, el editor de Python o el intérprete.
2. Abre la **Caja de herramientas** y elige **Importar por QR**.
3. Apunta con la cámara de atrás y acerca o aleja la consola hasta que el QR llene el recuadro amarillo. Se pone verde cuando detecta un código. Si hay varias partes, mantén la consola quieta: se leen en cualquier orden y los cuadros de color son las que ya tiene.
4. Revisa la vista previa y elige:

| Botón | Acción |
| --- | --- |
| A | Insertar. Si el script no se puede insertar ahí, lo guarda como nuevo |
| X | Crear un script nuevo, cuando también se puede insertar |
| Y | Leer otro QR |
| B | Cerrar |
| Arriba y abajo | Recorrer un script largo |

Si ya existe un script con ese nombre, el nuevo recibe un número, por ejemplo `raices2.py`. En el intérprete solo se pueden insertar scripts de una línea.

Para añadir un script nuevo no hace falta la Caja de herramientas: en la lista de scripts de **Python**, usa el botón **Añadir archivo desde QR**. Desde ahí solo se importan scripts, no fórmulas.

### Qué LaTeX se puede importar

| Tipo | Ejemplos |
| --- | --- |
| Fracciones, raíces y potencias | `\frac{a}{b}`, `\sqrt{x}`, `\sqrt[3]{x}`, `x^{2}` |
| Funciones | `\sin`, `\cos`, `\tan`, `\arcsin`, `\sinh`, `\ln`, `\log_{2}`, `\exp` |
| Integrales, sumas y productos **con límites** | `\int_{0}^{1} x \, dx`, `\sum_{n=1}^{10} n^2`, `\prod_{k=1}^{5} k` |
| Derivadas | `\frac{d}{dx}`, `\frac{d^2}{dx^2}` |
| Matrices y determinantes | `pmatrix`, `bmatrix`, `vmatrix` |
| Combinaciones | `\binom{n}{k}` |

- De `f(x)=x^2` solo se importa la parte derecha, `x^2`.
- Lo que no tiene equivalente, como `\pm` o `\lim`, muestra un aviso y no inserta nada.
- En Python, la fórmula se escribe con su sintaxis (`x**2`, `sqrt(x)`). Ahí no se convierten integrales, derivadas ni productos con `\prod`.
- Antes de calcular fórmulas con senos o cosenos, comprueba si necesitas [radianes](#primeros-pasos).

### Tablas de datos

Lo siguiente llega con la próxima versión.

1. En la página, elige **Datos** y pega una o dos columnas de números, copiadas de una hoja de cálculo o escritas con `;`, comas o espacios entre ellas. También se abren archivos `.csv`. La primera línea puede tener títulos.
2. Mira debajo del QR cuántas filas y columnas ha entendido. Si no es lo que esperabas, elige en **Decimales** si usas punto o coma.
3. En la consola, abre **Estadística** o **Regresión**, pulsa **A** sobre el título de una columna y elige **Importar por QR**. Los datos importados sustituyen a los de esa serie.

En Estadística, la segunda columna son las frecuencias; si solo hay una, todas valen 1. Regresión necesita dos columnas, X e Y. Caben 100 filas.

### Límites

Un script puede ocupar hasta 24 KB y 999 líneas, y debe caber en la memoria de la calculadora: 32 KB compartidos entre todos los scripts y funciones. La importación está bloqueada en el modo examen.

## Estadística, Regresión, Sucesión y Probabilidad

Estas aplicaciones vienen de Epsilon y Omega. Aquí están las herramientas que añade este fork en la próxima versión.

![Frecuencias acumuladas, residuos, telaraña y contraste de hipótesis](manual/estadistica.png)

### Estadística

- **Acumulada** es una pestaña nueva. La gráfica muestra qué parte de los datos no supera cada valor; izquierda y derecha pasan de un valor a otro. **Tabla**, arriba, muestra las frecuencias y sus sumas.
- **Medidas** añade la varianza muestral y la moda, con su frecuencia. Si hay varias modas aparecen todas, y si todos los valores tienen la misma frecuencia no hay moda.
- **Caja** separa los valores atípicos y los dibuja como puntos: son los que están a más de 1.5 veces el rango intercuartil de la caja. Los bigotes acaban en el último valor que no es atípico.

### Regresión

En **Gráfico**, pulsa **A** para abrir las opciones de la curva:

- **Gráfica de residuos:** la diferencia entre cada punto y la curva. Si los residuos tienen una forma clara, otro modelo puede ser mejor.
- **Llevar a Función:** añade la ecuación a la aplicación Función, donde puedes derivarla, integrarla o buscar sus raíces.
- **Comparar modelos:** ordena todos los modelos por su R². **A** usa el elegido. Un modelo con más coeficientes tiene casi siempre un R² mayor, sin que por eso sea mejor.

### Sucesión

En **Gráfico**, pulsa **A** para abrir las opciones de la sucesión:

- **Diagrama de telaraña:** para recurrencias de orden uno que no dependan de n, como `u(n+1)=0.5·u(n)+1`. Derecha avanza un paso y **A**, diez.
- **Límite y tipo:** dice si es aritmética, geométrica u otra, si crece o decrece y cuál es su límite. Se calcula con los primeros términos: es una estimación, no una demostración.

### Probabilidad

- **Hipergeométrica:** éxitos al sacar `n` elementos, sin devolverlos, de una población de `N` en la que hay `K` éxitos.
- **Binomial negativa:** número de intentos hasta conseguir `r` éxitos. Cuenta todos los intentos, no solo los fallos.
- **Contrastes e intervalos**, al final de la lista:

| Contraste | Cuándo usarlo |
| --- | --- |
| Media, σ conocida o desconocida | Comparar una media con un valor |
| Dos medias, σ conocidas o desconocidas | Comparar dos muestras independientes. Con σ desconocidas usa el método de Welch |
| Proporción y dos proporciones | Comparar porcentajes de éxitos |
| Bondad de ajuste | Ver si unas frecuencias siguen las esperadas |
| Independencia | Ver si las filas y las columnas de una tabla están relacionadas |

Rellena los datos, elige la hipótesis alternativa **H1** y el nivel de significación, y pulsa **Calcular**. El resultado da el estadístico, el valor p y la decisión, y en medias y proporciones también el intervalo de confianza. En medias, pulsa **A** sobre **Datos** para tomarlos de una serie de Estadística. Si aparece el aviso de frecuencias menores de 5, no te fíes del resultado: hacen falta más datos.

## Las demás aplicaciones

Vienen de Epsilon y Omega y funcionan igual que en ellas.

| Aplicación | Para qué sirve |
| --- | --- |
| Cálculo | Operaciones, fracciones, unidades, números complejos y cálculo simbólico |
| RPN | Calculadora de notación polaca inversa |
| Estadística | Histograma, diagrama de caja, [frecuencias acumuladas](#estadística) y medidas de una serie |
| Probabilidad | Distribuciones binomial, normal, Poisson, Student y otras, y [contrastes de hipótesis](#probabilidad) |
| Ecuaciones | Ecuaciones y sistemas |
| Atomic | Tabla periódica |
| Sucesión | Sucesiones explícitas y recurrentes, con gráfico y tabla |
| Regresión | Ajuste de curvas en 2D, además de la pestaña 3D |
| Configuración | Ángulos, formato de los resultados, idioma, brillo, modo oscuro, fecha y hora, y tipografía de Python |

El [manual de NumWorks](https://www.numworks.com/manual/), en inglés, las explica con detalle. Describe una versión más reciente que la base de este fork, así que algunas pantallas cambian.

### Pantalla, batería y reloj

Lo siguiente llega con la 0.25. En la 0.24 y anteriores no hay modo oscuro, y el brillo y el cambio de hora de Configuración no tienen efecto.

- **Modo oscuro:** actívalo en **Configuración > Modo oscuro**. Cambia todas las aplicaciones y los teclados de la pantalla táctil. Los dibujos hechos con Python mantienen el fondo blanco.
- **Brillo:** el de Configuración vale mientras usas la aplicación. Al salir o ir al menú HOME vuelve el de la consola. En los modelos que no permiten leerlo no tiene efecto: usa el del menú HOME.
- **Fecha y hora:** cambiarlas en Configuración solo afecta a la calculadora, no al reloj de la consola.
- **Batería:** arriba a la derecha está el porcentaje, con un rayo si está cargando. El `.cia` muestra el valor exacto. El `.3dsx` no puede leerlo y muestra el tramo: `>60%` significa entre 61 y 100.

### Modo examen

El **modo examen** borra tus datos al activarse y no tiene validez oficial en la consola. Lo guardado en la microSD no se borra: tus datos vuelven al salir de ese modo o al abrir de nuevo la aplicación. Lo que crees durante el examen solo se guarda si sales del modo antes de cerrar. Si creaste algo con el mismo nombre que una función o variable tuya, vuelve la tuya.

## Solución de problemas

| Problema | Solución |
| --- | --- |
| Han desaparecido mis funciones o tablas | Hasta la versión 0.19 se pierden al cerrar. Desde la 0.23, comprueba que la microSD es la misma y que existe `3ds/delta-integrale/session.txt`. Si hay un `session.old`, la aplicación se cerró al leer el archivo y empezó de cero: ese es el anterior |
| Quiero empezar de cero | Con la aplicación cerrada, borra `3ds/delta-integrale/session.txt`. Los scripts no se tocan |
| Han desaparecido mis scripts | Hasta la versión 0.19 se pierden al cerrar. Desde la 0.23, comprueba que siguen en `3ds/delta-integrale/scripts` y que la microSD es la misma |
| «No se pudieron guardar los datos» | Comprueba que la microSD tiene espacio y no está protegida contra escritura. Si cambiaste el nombre de un script con el módulo `os`, usa solo letras sin acento, números y `_` |
| Un seno, una integral o una gráfica dan valores raros | Revisa si la unidad es `gra` o `rad` |
| «Error sintáctico» | Busca un paréntesis de más: algunas teclas ya escriben el de cierre |
| La función con `y` no sale en 3D | Escríbela con `z=` delante, o cambia su **Tipo de curva** a **Superficie** |
| «Ninguna superficie activada» | Agrega una superficie o actívala en las opciones de la función |
| No hay efecto 3D | Sube el control deslizante. En Laboratorio, las herramientas planas no tienen profundidad |
| No lee el QR | Sube el brillo de la pantalla que lo muestra, usa **Pantalla completa** o elige **Pocos** en **Datos por QR**. Acerca o aleja la consola poco a poco |
| «No se puede convertir» | La fórmula usa la orden que aparece debajo del aviso. Quítala o escribe la fórmula a mano |
| «No queda espacio» | Elimina scripts o funciones que no uses |
| El teclado muestra letras en vez de números | Pulsa SELECT |
| «La memoria está llena» | Elimina scripts, funciones o variables |

Si encuentras otro fallo, comunícalo en [este repositorio](https://github.com/ikaobv/Omega), no a NumWorks ni a Omega. Indica la versión, el modelo de consola y los pasos para repetirlo.

---

Delta integrale es un fork no oficial de [Omega](https://github.com/Omega-Numworks/Omega) y [Epsilon](https://github.com/numworks/epsilon), desarrollado con asistencia de inteligencia artificial. Se distribuye con la licencia [CC BY-NC-SA 4.0](../../LICENSE.md).
