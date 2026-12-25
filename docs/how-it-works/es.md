# Cómo funciona FontSwap

[English](en.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · **Español** · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Esta página explica qué hace FontSwap dentro de la consola. No necesitas leerla para usar la aplicación. Para eso está la [guía](../tutorial/es.md).

## 1. El problema

Una 3DS tiene una **fuente compartida**. Cuando la consola arranca, un módulo del sistema (NS) descomprime la fuente de la región de la consola desde la memoria interna (NAND) a un bloque fijo de la RAM. El menú HOME y casi todos los juegos dibujan su texto con esta única copia.

Hay cuatro fuentes de este tipo:

| Nombre corto | Región | Caracteres principales |
|---|---|---|
| `std` | Japón, EE. UU., Europa, Australia | latinos, kana, kanji japoneses |
| `kr` | Corea | latinos, hangul |
| `cn` | China | latinos, chino simplificado |
| `tw` | Taiwán | latinos, chino tradicional |

Un juego coreano en una consola americana pide caracteres hangul, la fuente `std` no los tiene y el juego muestra cuadros.

FontSwap pone la fuente adecuada en este bloque de la RAM justo antes de que empiece el juego, y vuelve a poner la fuente propia de la consola para el menú HOME. La NAND solo se lee. Después de reiniciar, NS vuelve a llenar el bloque, así que no queda nada del cambio.

## 2. Las partes

| Parte | Dónde está | Qué hace |
|---|---|---|
| Plugin | `luma/plugins/default.3gx` | se ejecuta al inicio de cada juego, elige la fuente y la escribe |
| Aplicación | `3ds/fontswap.3dsx` | crea los archivos de fuentes una vez, crea los archivos de región y guarda los ajustes |
| Archivos de fuentes | `3ds/fontswap/fonts/` | se crean en tu consola a partir de sus propias fuentes |

El plugin usa el cargador de plugins de [Luma3DS](https://github.com/LumaTeam/Luma3DS). Luma3DS carga `default.3gx` en cada juego y lo ejecuta **antes** de la primera instrucción del juego. Cuando el plugin termina, el juego empieza y encuentra la fuente adecuada como si siempre hubiera estado ahí.

## 3. Cómo es un archivo de fuente

```
cabecera    altura de una línea y dónde están las demás partes
hojas       imágenes con todos los caracteres en celdas iguales, 16 tonos de gris
CWDH        el ancho del carácter de cada celda
CMAP        qué carácter está en cada celda
```

Para dibujar una «A», un programa busca en CMAP la celda de la «A», busca en CWDH su ancho y copia la celda desde la hoja. En la RAM, las partes están unidas mediante direcciones, y el bloque tiene espacio para 3 350 400 bytes de fuente. No caben dos fuentes completas.

## 4. Qué ocurre cuando empieza un juego

1. El plugin pregunta a Luma3DS el ID de título del programa en el que se ejecuta. Solo continúa si es un juego o una demo.
2. Busca el bloque y comprueba que realmente contiene una fuente. Si algo no parece correcto, no escribe nada.
3. Lee la región de la consola en el propio bloque (un número indica cuál de las cuatro fuentes se cargó al arrancar). No se la pregunta al sistema, porque Luma3DS puede responder con la región del juego (consulta la sección 8).
4. Lee la región del juego en el archivo de icono del propio juego, que tiene una lista de regiones permitidas.
5. Elige la fuente. Se usa la primera regla que se cumpla:
   1. una fuente que hayas elegido para este juego
   2. un perfil que mencione este juego
   3. una fuente que hayas elegido para la región del juego
   4. un perfil para la región del juego
   5. la región del archivo de región del juego, `locale.txt`
   6. la región del icono del juego
   7. la fuente propia de la consola
6. Si esa fuente ya está en el bloque, no se escribe nada. Para saberlo, FontSwap deja una pequeña marca (`FSWP` y el nombre de la fuente) en un lugar del bloque que no se usa.
7. Si no está, escribe la fuente y el juego empieza.

Los juegos que funcionan en todas las regiones reciben la fuente propia de la consola. Lo que se ha decidido se escribe en `3ds/fontswap/plugin.log`.

## 5. Una fuente para dos programas

El menú HOME sigue funcionando detrás del juego y usa el mismo bloque. Por eso no basta con cambiar una fuente por otra: el menú HOME recuerda el texto que ya ha compuesto como **posiciones de celdas**, no como caracteres. Si se pone otra fuente, las mismas celdas contienen otros caracteres y el menú HOME muestra caracteres equivocados.

Por eso, para los juegos coreanos en consolas japonesas, americanas y europeas, la aplicación crea una fuente especial, `dual_std_kr.bcfnt`:

- Empieza como una copia exacta de la fuente `std`. Cada carácter que se queda conserva su celda, así que el texto que el menú HOME ya ha compuesto sigue siendo correcto.
- Los caracteres coreanos van a las celdas vacías y a las celdas de kanji poco comunes. El orden es fijo: primero, los kanji que no están en la lista estándar japonesa de kanji comunes (nivel 1 de JIS), y los comunes solo si con eso no basta. Los caracteres kana, griegos y rusos se comparten.
- Tiene **dos listas** (CMAP) para las mismas imágenes. La lista HOME tiene los caracteres de `std` y también el hangul. La lista del juego tiene los caracteres y los anchos de la fuente coreana, así que el texto del juego tiene el ancho que previeron sus creadores.

```
                   ┌─ lista HOME ──────→ caracteres de std + hangul
las mismas celdas ─┤
                   └─ lista del juego ─→ caracteres y anchos de la fuente coreana
```

Así, pasar del menú HOME al juego y viceversa consiste en cambiar dos números de la cabecera, no en escribir 3 MB. Si después de un juego coreano viene uno americano o europeo, la fuente puede quedarse, porque esos juegos no usan los kanji poco comunes.

En todas las demás combinaciones, como un juego chino en una consola americana, el plugin escribe la fuente completa de la región del juego, y vuelve a escribir la fuente propia de la consola cuando se abre el menú HOME o termina el juego.

**Fuente unificada** (un ajuste) usa `uni_std_kr.bcfnt`. Tiene los caracteres de `std` y el hangul con una sola lista, y conserva más kanji. Se escribe una vez después de arrancar la consola y luego no se cambia nunca.

## 6. Escribir mientras otros leen

El menú HOME puede buscar un carácter en cualquier momento, incluso en mitad de una escritura. Si siguiera una dirección escrita a medias, se colgaría. Esto ocurrió de verdad en una New 3DS con una versión temprana. Ahora el plugin trabaja en este orden:

1. Deja en el bloque la marca «sin terminar». Si la consola se apaga o el juego se cierra a la fuerza en ese momento, la próxima ejecución sabe que tiene que escribir de nuevo.
2. Escribe las tablas nuevas (CWDH y CMAP) en un lugar que nadie lee y completa sus direcciones.
3. Cambia la cabecera a las tablas nuevas de una sola vez.
4. Espera 60 ms, más de lo que tarda cualquier búsqueda, antes de sobrescribir las tablas antiguas.
5. Escribe las imágenes. En el peor de los casos, un carácter se ve mal un momento, pero nada puede colgarse.
6. Cambia la marca por el nombre de la fuente.

Si la lectura del archivo de fuente falla a medias, se vuelve a poner la fuente propia de la consola.

**Cómo llega el plugin al bloque.** Para los juegos, el bloque es de solo lectura. Luma3DS abre a los plugins una ventana a la memoria física, y el bloque está siempre al principio de la parte del sistema de esa memoria. El plugin escribe a través de esta ventana. El espacio de direcciones del juego queda exactamente como estaba, y eso es importante: con una versión temprana que lo cambiaba, un juego se detuvo nada más empezar.

## 7. De vuelta a la fuente de la consola

Luma3DS avisa al plugin cuando se abre el menú HOME, cuando el juego continúa y cuando termina. Un pequeño segundo hilo espera estos avisos y cambia la fuente cada vez. Luma3DS los deduce de las llamadas del propio juego, así que el aviso «el juego continúa» puede llegar un poco antes de tiempo. Con la fuente de la sección 5, esto no causa ningún problema. Si se cambia la fuente completa, el menú HOME puede mostrar caracteres incorrectos durante un momento.

## 8. Archivos de región

Algunos juegos preguntan a la consola su región al empezar y se detienen si no es la suya. Luma3DS puede dar otra respuesta a un juego concreto si hay un archivo `luma/titles/<ID de título>/locale.txt` que contenga, por ejemplo, `KOR KO`. **Crear archivos de región** escribe este archivo para los juegos instalados de otra región. Usa el idioma de tu consola si los juegos de esa región lo tienen. Los archivos que ya existen no se cambian nunca. Luma3DS solo los lee si **Enable game patching** está activado.

## 9. Por qué las fuentes se crean en tu consola

Las fuentes pertenecen a Nintendo, así que la descarga no contiene ninguna. Pero una consola guarda también en su NAND fuentes de otras regiones, como datos normales del sistema que una aplicación puede abrir. Si una fuente no está, se omite. **Crear archivos de fuentes** las descomprime, crea las fuentes especiales y lo guarda todo en la tarjeta SD. Cada archivo recibe su nombre solo cuando está completo, así que nunca se usa un archivo escrito a medias. Si a la consola le falta una fuente necesaria, la aplicación pregunta primero y luego instala la original desde el servidor de actualizaciones de Nintendo (requiere Wi-Fi). Es la única vez que escribe en la memoria de la consola. Una fuente que ya esté solo se sustituye si tú lo eliges: si la fuente coreana de la consola no es la original (por ejemplo, una fuente coreana y japonesa combinada), la aplicación pregunta si quieres **restaurar la fuente original** o **mantener la fuente actual** y crear los archivos con ella. Después de restaurarla, reinicia la consola.

El mismo código existe para PC (`tools/inplace.py`). Las pruebas comparan los dos, y en una consola coreana los archivos fueron iguales, byte por byte.

## 10. Límites

- Solo se cambia la fuente compartida. Un juego que trae su propia fuente no lo necesita, y a uno que espera caracteres que ninguna fuente tiene no se le puede ayudar.
- Luma3DS solo ejecuta un plugin en cada juego. Si un juego tiene el suyo en `luma/plugins/<ID de título>/`, FontSwap no se ejecuta en él.
- Los emuladores no tienen ninguna ventana a la memoria física. En ellos, el plugin mapea el bloque de otra manera, y los avisos sobre el menú HOME no existen.
- Lo que se ha probado en una consola real, y lo que no, está en el [README](../../README.md#what-has-been-tested).

## Dónde encontrarlo en el código fuente

| Tema | Archivo |
|---|---|
| inicio de un juego, escritura, menú HOME | `plugin/source/main.c` |
| elección de la fuente | `src/fontrule.c`, `src/fontrule_ex.c` |
| creación de las fuentes | `app/source/fontmake.c`, lo mismo para PC en `tools/inplace.py` |
| archivos de región | `app/source/main.c` |
