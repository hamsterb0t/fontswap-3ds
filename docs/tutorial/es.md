# FontSwap para Nintendo 3DS

[한국어](ko.md) · [English](en.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · **Español** · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Las fuentes de una 3DS solo cubren bien los caracteres de su propia región. Por ejemplo, un juego coreano en una consola americana puede mostrar cuadros vacíos en lugar de texto. FontSwap carga la fuente adecuada al iniciar un juego y restaura la de la consola al salir de él.

- Funciona automáticamente con todos los juegos
- Lee la región de cada juego, así que no hay nada que configurar
- Solo cambia la fuente en la memoria de trabajo. No escribe nada en la memoria interna de la consola (NAND) y al reiniciar todo vuelve a su estado original
- Los archivos de fuentes se crean en tu propia consola con las fuentes que ya tiene dentro

## 1. Qué necesitas

- Una consola con **Luma3DS 13 o posterior** (custom firmware). Si aún no lo tienes, sigue primero [3ds.hacks.guide](https://3ds.hacks.guide/)
- Unos 20 MB libres en la tarjeta SD

## 2. Copia los archivos

1. Descarga `fontswap-3ds-v1.3.zip` de la página Releases y descomprímelo.
2. Apaga la consola e inserta la tarjeta SD en el PC.
3. Si ya existe `luma/plugins/default.3gx` en la tarjeta SD, cámbiale primero el nombre. Solo se puede usar un plugin de este tipo a la vez.
4. Copia las carpetas `luma` y `3ds` del zip a la raíz de la tarjeta SD. Si se te pregunta, combina las carpetas.
5. Vuelve a insertar la tarjeta SD en la consola. **Mantén pulsado SELECT** mientras la enciendes.
6. En el menú de Luma3DS, activa **Enable game patching** y pulsa START para guardar.

## 3. Activa el Plugin Loader

1. Pulsa a la vez **L + Abajo en la cruceta + SELECT**. Se abre el menú Rosalina.
2. Pon **Plugin Loader** en **[Enabled]**.
3. Elige **Save settings**, si tu versión de Luma3DS lo tiene, para que siga activado al reiniciar.
4. Pulsa B para salir del menú.

## 4. Crea los archivos de fuentes (una sola vez)

Las fuentes pertenecen a Nintendo, así que no se incluyen en la descarga. La aplicación crea los archivos a partir de las fuentes de tu consola. No hace falta un PC.

1. Abre el Homebrew Launcher e inicia **FontSwap**.
2. FontSwap crea los archivos de fuentes por sí solo. Espera hasta que aparezca **Archivos de fuentes creados**. No apagues la consola. Si a la consola le falta una fuente, la aplicación pregunta si quieres instalarla: toca **Instalar**.
3. Si aparece el botón **Crear archivos de región**, tócalo también. Los juegos de otras regiones necesitan estos pequeños archivos para iniciarse correctamente.
4. Cuando en la pantalla superior aparezca **Todo listo. No hace falta nada más.**, pulsa START para salir.

![Crear archivos de fuentes](../images/make-es.png) ![Todo listo. No hace falta nada más.](../images/ready-es.png)

## 5. Juega

Basta con iniciar un juego. Después de instalar juegos nuevos de otras regiones, abre FontSwap otra vez y toca **Crear archivos de región** si aparece.

- **Automático (recomendado)**: cada juego usa una fuente con los caracteres de su región
- **Fuente unificada (siempre la misma)**: se usa siempre la misma fuente, con coreano y japonés. Pueden faltar caracteres japoneses poco comunes. Aún no se ha probado en una consola real y solo sirve para consolas japonesas, americanas y europeas

## 6. Desactivar o quitar

Pon Plugin Loader en [Disabled] en el menú Rosalina, o borra `luma/plugins/default.3gx`, y reinicia la consola. También puedes borrar la carpeta `3ds/fontswap`.

## 7. Si algo va mal

**El texto del juego sigue sin aparecer**  
Comprueba que FontSwap muestra «Todo listo. No hace falta nada más.» y que Plugin Loader está en [Enabled].

**Un juego se cuelga al iniciarse**  
Abre FontSwap y toca Crear archivos de región. Si se sigue colgando, pon Plugin Loader en [Disabled] cuando juegues a ese juego. Comprueba también que Enable game patching está activado (mantén pulsado SELECT al encender la consola).

**Aparece «Outdated plugin loader»**  
Actualiza Luma3DS a la última versión.

**No se pueden crear los archivos de fuentes**  
Comprueba que la tarjeta SD tiene suficiente espacio libre y que no está protegida contra escritura, y vuelve a intentarlo. Si a la consola le falta una fuente necesaria, la aplicación pregunta primero y luego instala la original desde el servidor de actualizaciones de Nintendo (requiere Wi-Fi). Es la única vez que escribe en la memoria de la consola. Una fuente que ya esté solo se sustituye si tú lo eliges: si la fuente coreana de la consola no es la original (por ejemplo, una fuente coreana y japonesa combinada), la aplicación pregunta si quieres **restaurar la fuente original** o **mantener la fuente actual** y crear los archivos con ella. Después de restaurarla, reinicia la consola.

**Algunos menús muestran caracteres incorrectos**  
Reinicia la consola. Así se vuelve a cargar la fuente original.

## 8. Consolas probadas

Las pruebas en consolas reales se hicieron solo con:

| Consola | Versión del sistema | Luma3DS | Qué se probó |
|---|---|---|---|
| New 3DS (EE. UU.) | 11.17.0-50U | 13.3.3 | Juegos coreanos y americanos en modo automático. |
| 3DS antigua (Corea) | 11.16.0-42K | 13.5 | Crear los archivos de fuentes con el botón de la aplicación (solo en esta consola). No se probaron juegos en ella |
| New 3DS XL (Europa) | 11.17.0-50E | 13.5 | el botón Crear archivos de fuentes funciona (aviso de un usuario) |

Las dos primeras filas se probaron con la versión 1.0. La versión 1.1 cambia cómo se crean los archivos de fuentes y lo que muestra la pantalla cuando falla; solo se ha probado en un emulador. La reparación automática añadida en la versión 1.2 solo se ha probado en un PC, no en una consola.

**No se ha probado nada más en una consola real.** Las demás regiones, modelos y versiones, como mucho, se han probado en un emulador o mediante simulación. Haz antes una copia de seguridad de la tarjeta SD y cuéntanos qué tal te ha ido abriendo una issue.
