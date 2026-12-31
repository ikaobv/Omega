# Cambios de Delta integrale

Cambios de este fork para Nintendo 3DS, de la versión más reciente a la más antigua. Los cambios de Omega están en [su propio registro](https://github.com/Omega-Numworks/Omega/wiki/Changelog).

## Próxima versión (sin publicar)

### Nuevo

- **Contrastes e intervalos**, al final de la lista de Probabilidad: contrastes z y t para una o dos medias, z para una o dos proporciones, y chi-cuadrado de bondad de ajuste y de independencia. Dan el estadístico, el valor p, la decisión y, cuando corresponde, el intervalo de confianza. Los datos se escriben a mano o se toman de Estadística.
- **Distribuciones hipergeométrica y binomial negativa** en Probabilidad.
- **Estadística:** pestaña Acumulada, con la gráfica y la tabla de frecuencias acumuladas; moda y varianza muestral en Medidas; y valores atípicos como puntos separados en el diagrama de caja.
- **Regresión:** gráfica de residuos, comparación de todos los modelos por su R², y "Llevar a Función", que copia la ecuación a esa aplicación.
- **Sucesión:** diagrama de telaraña, y tipo, variación y límite de cada sucesión. El límite se estima con los primeros términos.
- **Importar tablas por QR** en Estadística y Regresión, desde las opciones de una columna. El generador de QR tiene un tipo nuevo, Datos, que admite lo copiado de una hoja de cálculo y archivos `.csv`.

### Cambiado

- En el diagrama de caja, los bigotes llegan hasta el último valor que no es atípico, en lugar de al mínimo y al máximo.

## 0.25 (sin publicar)

### Nuevo

- **Modo oscuro**, en Configuración, debajo de Brillo. Cambia todas las aplicaciones y los teclados de la pantalla táctil sin reiniciar, y se conserva al cerrar. Los dibujos hechos con Python mantienen el fondo blanco.
- **La batería se muestra en porcentaje**, con un rayo si está cargando y en amarillo al llegar al 10 %. El `.cia` lee el valor exacto. El `.3dsx` no tiene acceso a ese dato y muestra el tramo en que está: `>60%`, `>30%`, `>10%`, `>5%` o `>0%`.
- **Añadir archivo desde QR**, un botón en la lista de scripts de Python: lee el código, guarda el script y lo deja seleccionado, sin abrir el editor ni la Caja de herramientas.

### Cambiado

- **"Acerca de"** muestra la versión de Delta integrale, las de Omega y Epsilon en que se basa y, en Colaboradores, los de este fork. Se quitan el número de serie y el FCC ID, que son de la calculadora NumWorks y no de la consola.
- En la lista de scripts de Python, el botón A ejecuta el script. Para editarlo, elige "Editar el archivo" en su menú `···`.

### Corregido

- El **brillo** de Configuración no hacía nada. Ahora cambia el de las dos pantallas, y al salir o ir al menú HOME vuelve el de la consola. En los modelos que no permiten leerlo sigue sin efecto.
- **Cambiar la fecha o la hora** no hacía nada. Ahora cambia la de la calculadora, sin tocar el reloj de la consola. Ya no se aceptan fechas imposibles, como el 30 de febrero.
- Textos mal traducidos en Configuración: "Cruz" en lugar de "Contrariar", entre otros. También en portugués, neerlandés e italiano.
- **Tabla periódica al día** (aplicación Atomic). Las masas atómicas son las vigentes de la IUPAC, con las revisiones de 2024 de gadolinio, lutecio y circonio. Los elementos sin masa estándar muestran el isótopo más duradero según la lista de diciembre de 2026.
- Nombres de elementos mal traducidos: el plomo aparecía como "Dirigir", el yodo como "Indino" y el rutenio como "Ruhemio", entre otros. También en los demás idiomas.
- Neutrones de 25 elementos, que no correspondían al isótopo más abundante o más duradero; configuración electrónica de paladio, gadolinio, platino y oro; y electronegatividad de cobalto y níquel, que estaban intercambiadas.
- Los elementos sin electronegatividad conocida muestran "-" en lugar de "-1".
- La aplicación se congelaba al abrirla, y también en uso, si la consola daba la batería por agotada y no estaba cargando.
- Se perdían pulsaciones de botones y de la pantalla táctil mientras se guardaban los datos en la microSD.

## 0.24 (sin publicar)

### Nuevo

- **Los scripts de Python se conservan** al cerrar la aplicación. Se guardan solos en la microSD, en `3ds/delta-integrale/scripts`, uno por archivo `.py`: también se pueden copiar al PC o añadir desde él.
- **También se conservan las funciones, las tablas y los ajustes**: funciones y superficies, sucesiones, ecuaciones, variables, y los datos de Estadística, Regresión, Matrices y Laboratorio. Están en `3ds/delta-integrale/session.txt`.
- Al salir del modo examen vuelven los datos que había antes de activarlo.
- El menú principal muestra el número de versión junto al título.

### Cambiado

- El teclado de la pantalla táctil se llama "Teclado QWERTY" en la Caja de herramientas; antes, "Teclado WASD".

### Limitaciones

- No se conservan el historial de Cálculo, la pila de RPN, los parámetros de Probabilidad ni el encuadre de las gráficas.

## 0.19 (29 de diciembre de 2026)

### Nuevo

- **Importar por QR**, en la Caja de herramientas: la cámara de la consola lee un QR y trae una fórmula de LaTeX o un script de Python. Un recuadro guía se pone verde al detectar el código. Las fórmulas se convierten a la sintaxis de la calculadora, o a la de Python dentro de esa aplicación. Los scripts se insertan en el editor o se guardan como scripts nuevos.
- **Generador de QR** para PC y móvil: [generador-qr.html](herramientas/generador-qr.html), una página que funciona sin conexión y no envía nada a internet. Los textos largos se reparten en varios QR que se van alternando.
- **Manual de usuario** en [español](docs/3ds/manual.md) y en [inglés](docs/3ds/manual.en.md), con capturas de cada aplicación nueva.

### Corregido

- La consola de Python se congelaba al importar un script con errores de sintaxis. Ahora muestra el error y la línea.
- Cierres de la aplicación: en RPN, al operar con números demasiado largos; en húngaro, en la regresión 3D sin datos suficientes; y en el gradiente de Laboratorio, que se quedaba congelado con funciones constantes.
- Al borrar o sustituir un texto seleccionado, el campo podía quedar dañado o dejar de admitir texto.
- El menú de opciones de una función no mostraba "Eliminar la función".
- Las letras con acento y la ñ de los textos importados se veían como "≥".
- Los QR con texto en ISO 8859-1 no se leían bien.
- En Laboratorio, el transporte paralelo sobre una gráfica recorría un lazo que se salía de la superficie, y los ajustes enteros mostraban decimales que no usaban.
- El generador de QR daba error en el móvil con scripts de más de 23 KB.
- Al salir de una celda con ALPHA y una flecha, o de la fecha y la hora con las flechas, la celda se quedaba a medio editar.

### Limitaciones

- Solo se importan fórmulas de LaTeX que la calculadora puede escribir. Con las demás, como `\pm` o `\lim`, avisa y no inserta nada.
- Un script importado puede ocupar hasta 24 KB, si queda sitio en la memoria de la calculadora.

## 0.18 (29 de diciembre de 2026)

Reúne las versiones de prueba 0.15 a 0.18.

### Nuevo

- **Laboratorio**, una aplicación con 20 herramientas interactivas. Todas tienen ejemplos y admiten fórmulas propias, con los ángulos en radianes.
  - Cálculo vectorial: gradiente, rotacional, divergencia, integrales de línea, flujo de superficie y laplaciano.
  - Sistemas dinámicos: líneas de flujo, retratos de fase, campos de pendientes con isoclinas, geodésicas, atractores extraños y secciones de Poincaré.
  - Topología y geometría: homotopías, superficies no orientables, teoría de Morse, curvatura gaussiana y media, característica de Euler, mapeos conformes, transporte paralelo, y nudos y enlaces.
- **Teclado QWERTY** en la pantalla táctil, con todos los signos de Python. Se abre solo en la aplicación Python; en las demás, desde la Caja de herramientas o con SELECT.
- **Logo 3D animado** en el menú HOME, con la superficie `z = cos(r)` girando. Solo en el `.cia`.

### Cambiado

- SELECT, que antes no hacía nada, cambia entre las teclas de la calculadora y el teclado QWERTY.

### Corregido

- El teclado táctil perdía toques durante las animaciones o al mover el Circle Pad.

### Limitaciones

- Al cerrar la aplicación se pierden las funciones y los scripts: todavía no se guardan en la microSD.

## 0.14 (26 de diciembre de 2026)

Primera versión pública con el nombre Delta integrale, con icono y banner propios. Las versiones anteriores se llamaban Omega.

- Gráficas 3D estereoscópicas de superficies `z=f(x,y)` y de ecuaciones en `x`, `y`, `z`, con la profundidad regulada por el control 3D de la consola.
- 24 superficies 3D y 33 funciones 2D listas para usar en la Caja de herramientas.
- Regresión 3D: ajuste de un plano o de una superficie cuadrática a una tabla de puntos.
- Aplicación Matrices: suma, multiplicación, determinante, inversa, forma reducida y sistemas por Gauss-Jordan, con todos los pasos.
- Interfaz a los 400 píxeles de ancho de la pantalla superior, teclado táctil rediseñado y botón de apagado que cierra la aplicación.
- Paquete `.cia` instalable, además del `.3dsx`.
- Correcciones: la compilación para 3DS, la duración de las pausas y un cierre inesperado en Regresión y Estadística.
