[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · **Español** · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

# FontSwap para Nintendo 3DS

Las fuentes de una 3DS solo cubren bien los caracteres de su propia región. Los juegos de otras regiones pueden mostrar cuadros vacíos en lugar de texto. FontSwap da automáticamente a cada juego una fuente con sus caracteres y después restaura la de la consola.

**[Guía paso a paso](../tutorial/es.md)**: instalación y uso, con imágenes.

| Primer inicio: toca **Crear archivos de fuentes** | Después: nada más que hacer |
|---|---|
| ![First start](../images/make-es.png) | ![Ready](../images/ready-es.png) |

Texto coreano con la fuente de una consola de EE. UU. Es un pequeño programa de prueba en un emulador, no un juego:

| Sin FontSwap | Con FontSwap |
|---|---|
| ![Without FontSwap](../images/without-fontswap.png) | ![With FontSwap](../images/with-fontswap.png) |

## Qué hace

- Lee la región de cada juego al iniciarlo y cambia la fuente compartida en la memoria
- No hay nada que configurar para cada juego. Si quieres, hay ajustes avanzados
- Los archivos de fuentes se crean **en tu consola**, con las fuentes que ya tiene dentro. No hace falta un PC
- No se escribe nada en la memoria interna de la consola (NAND). Al reiniciar, todo vuelve a su estado original. Si a la consola le falta una fuente necesaria, la aplicación pregunta primero y luego instala la original desde el servidor de actualizaciones de Nintendo (requiere Wi-Fi). Es la única vez que escribe en la memoria de la consola. Una fuente que ya esté solo se sustituye si tú lo eliges: si la fuente coreana de la consola no es la original (por ejemplo, una fuente coreana y japonesa combinada), la aplicación pregunta si quieres **restaurar la fuente original** o **mantener la fuente actual** y crear los archivos con ella. Después de restaurarla, reinicia la consola.
- Aplicación en 12 idiomas

## Instalación en resumen

1. Necesitas una consola con [Luma3DS](https://github.com/LumaTeam/Luma3DS) 13 o posterior.
2. Descarga el zip desde **Releases** y copia `luma` y `3ds` en la raíz de la tarjeta SD.
3. Enciende la consola manteniendo pulsado SELECT, activa **Enable game patching** y pulsa START.
4. Pulsa L + Abajo en la cruceta + SELECT, pon **Plugin Loader** en **[Enabled]** y elige **Save settings**.
5. Abre **FontSwap** desde el Homebrew Launcher: crea los archivos de fuentes por sí solo. Después toca **Crear archivos de región**, si aparece.

Si ya tienes otro `luma/plugins/default.3gx`, cámbiale antes el nombre. Solo se puede usar uno.

## Consolas probadas

| Consola | Versión del sistema | Luma3DS | Qué se probó |
|---|---|---|---|
| New 3DS (EE. UU.) | 11.17.0-50U | 13.3.3 | modo automático con juegos coreanos y americanos |
| 3DS antigua (Corea) | 11.16.0-42K | 13.5 | el botón **Crear archivos de fuentes**. Los archivos eran idénticos a los creados en un PC. No se probaron juegos en esta consola |
| New 3DS XL (Europa) | 11.17.0-50E | 13.5 | el botón **Crear archivos de fuentes** funciona (aviso de un usuario) |

Las dos primeras filas se probaron con la versión 1.0. La versión 1.1 cambia cómo se crean los archivos de fuentes y lo que muestra la pantalla cuando falla; solo se ha probado en un emulador. La reparación automática añadida en la versión 1.2 solo se ha probado en un PC, no en una consola.

Los textos de la aplicación se revisaron después de estas pruebas. Los textos nuevos solo se han comprobado en un emulador.

**No se ha probado nada más en una consola real.** El botón **Crear archivos de fuentes** en consolas americanas, japonesas, chinas y taiwanesas y el ajuste «Fuente unificada» se probaron solo en un emulador. Los juegos en modelos antiguos y en consolas de otras regiones se probaron solo mediante simulación. No se probaron otras versiones del sistema ni de Luma3DS.

Si lo pruebas en otra consola, abre una issue y cuéntanos qué tal te ha ido.

## Sin archivos de Nintendo

Ni este repositorio ni la descarga contienen fuentes. No compartas los archivos de fuentes creados en tu consola ni los adjuntes a ninguna issue.

## Cómo funciona

Cómo funciona la fuente compartida de la 3DS, cómo la cambia el plugin mientras otros programas la leen y por qué el menú HOME conserva sus letras.

**[Leer cómo funciona](../how-it-works/es.md)**

## Para desarrolladores

Consulta [docs/BUILD.md](../BUILD.md) (en inglés).

| Carpeta | Contenido |
|---|---|
| `plugin/` | el plugin que cambia la fuente al iniciar un juego |
| `app/` | la aplicación FontSwap |
| `src/`, `include/` | las reglas para elegir la fuente (las usan ambos) |
| `tools/` | la misma creación de fuentes para PC, herramientas para empaquetar el plugin y la descarga |
| `tests/` | pruebas que se ejecutan en un PC |

## Licencia

[MIT License](../../LICENSE). Las bibliotecas tienen sus propias licencias: [THIRD_PARTY.md](../../THIRD_PARTY.md).

Este es un proyecto de fans no oficial. No está hecho ni respaldado por Nintendo. Nintendo 3DS es una marca de Nintendo. Úsalo bajo tu propia responsabilidad y guarda una copia de seguridad.
