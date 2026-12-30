# Cambios de Delta integrale

Cambios de este fork para Nintendo 3DS, de la versión más reciente a la más antigua. Los cambios de Omega están en [su propio registro](https://github.com/Omega-Numworks/Omega/wiki/Changelog).

## 0.19 (en pruebas)

### Nuevo

- **Importar por QR**, en la Caja de herramientas: la cámara de la consola lee un QR y trae una fórmula de LaTeX o un script de Python. Las fórmulas se convierten a la sintaxis de la calculadora, o a la de Python dentro de esa aplicación. Los scripts se insertan en el editor o se guardan como scripts nuevos.
- **Generador de QR** para PC y móvil: [generador-qr.html](herramientas/generador-qr.html), una página que funciona sin conexión y no envía nada a internet. Los textos largos se reparten en varios QR que se van alternando.
- **[Manual de usuario](docs/3ds/manual.md)** en español, con capturas de cada aplicación nueva.

### Corregido

- La consola de Python se congelaba al importar un script con errores de sintaxis. Ahora muestra el error y la línea.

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
- **Teclado WASD** en la pantalla táctil: un QWERTY completo con todos los signos de Python. Se abre solo en la aplicación Python; en las demás, desde la Caja de herramientas o con SELECT.
- **Logo 3D animado** en el menú HOME, con la superficie `z = cos(r)` girando. Solo en el `.cia`.

### Cambiado

- SELECT, que antes no hacía nada, cambia entre las teclas de la calculadora y el teclado WASD.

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
