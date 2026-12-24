# Ultrabar2026

![img](img/ultrabar2026-a.png)

Reproductor de audio de escritorio para Linux, escrito en **C** con **GTK3**, **GStreamer** y **libcurl**. Incluye listas de reproducción por pestañas, ecualizador y efectos DSP, editor de metadatos, carátulas y letras online, karaoke sincronizado y **39 visualizaciones reactivas al audio**.

**Versión:** v1.24

---

## Índice

1. [Características](#características)
2. [Dependencias e instalación](#dependencias-e-instalación)
3. [Compilación y ejecución](#compilación-y-ejecución)
4. [Archivo de configuración](#archivo-de-configuración)
5. [Atajos de teclado](#atajos-de-teclado)
6. [Menús](#menús)
7. [Visualizaciones](#visualizaciones)
8. [Controles del área de visualización](#controles-del-área-de-visualización)
9. [Estructura del proyecto](#estructura-del-proyecto)
10. [Créditos](#créditos)
11. [Licencia](#licencia)
12. [Imagenes](#imagenes)

---

## Características

- **Reproducción** mediante GStreamer (`playbin`): reproducir/pausar, anterior, siguiente, detener, volumen y barra de progreso interactiva.
- **Listas por pestañas**: abrir archivos y carpetas, crear/renombrar/eliminar pestañas, importar y guardar listas `.m3u`, buscar, ordenar A→Z / Z→A y vaciar la lista.
- **Ecualizador de 10 bandas** (60 Hz – 16 kHz) con preamp y preajustes.
- **Efectos DSP**: balance estéreo / espacializador, tono (*pitch*, 0.5x–2.0x) y compresor dinámico (umbral, relación, ataque y liberación).
- **Editor de metadatos (*Propiedades*)**: modifica título, artista, álbum, género, año/fecha, número de pista y comentario usando `mutagen`.
- **Carátulas online** vía iTunes Search API, con caché local.
- **Letras y karaoke sincronizado** vía LRCLIB, con editor de letras y pantalla completa.
- **Mini reproductor** al minimizar la ventana principal.
- **Temas claro y oscuro** con CSS.
- **39 visualizaciones** dibujadas en Cairo y sincronizadas con el audio.

---

## Dependencias e instalación

| Paquete | Función |
| --- | --- |
| `gcc`, `make`, `pkg-config` | Compilación |
| `gtk+-3.0` | Interfaz gráfica y Cairo |
| `gstreamer-1.0`, `gstreamer-pbutils-1.0` | Reproducción y DSP (`equalizer`, `audioconvert`, `audiodynamic`, `soundtouch`) |
| `libcurl` | Descargas HTTP de carátulas y letras |
| `python3` + `mutagen` | Lectura y escritura de metadatos (*Propiedades*) |

En Debian / Ubuntu:

```bash
sudo apt install build-essential pkg-config libgtk-3-dev \
    libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev \
    libgstreamer-plugins-good1.0-dev libgstreamer-plugins-bad1.0-dev \
    gstreamer1.0-plugins-good gstreamer1.0-plugins-bad gstreamer1.0-plugins-ugly \
    libcurl4-openssl-dev python3-mutagen
```

---

## Compilación y ejecución

```bash
cd /home/alan/ubar
make -j4
./ultrabar2026
```

Comandos auxiliares:

```bash
make           # compilar
make clean     # eliminar objetos y ejecutable
./cleanmake.sh # limpiar y recompilar
./fixtime.sh   # actualizar marcas de tiempo de los archivos
```

---

## Archivo de configuración

`ultrabar2026.ini` (junto al ejecutable) guarda la configuración del programa y se actualiza **automáticamente** en cuanto cambias una opción y al salir. Al iniciar, el programa lee ese archivo y restaura los valores.

| Sección | Ajustes conservados |
| --- | --- |
| `[General]` | Tema claro/oscuro y volumen |
| `[Window]` | Tamaño y estado maximizado, posición del panel divisorio y pestaña lateral activa |
| `[Audio]` | Ecualizador habilitado, balance/espacializador, *pitch*, compresor y sus parámetros |
| `[Equalizer]` | Preamp y las 10 bandas (`band_0` … `band_9`) |
| `[Visualization]` | Modo activo y modo/preset/paleta/resolución de Goom Ultra, Infinity, Space X, Oscilloscope, Ambience X y MilkDrop |
| `[Playlists]` | Nombres de las pestañas de listas y pestaña activa |

Puedes editarlo a mano (se conservan los comentarios); los valores ausentes o fuera de rango toman el predeterminado. El contenido de las listas de reproducción se guarda por separado en `.m3u` desde **Listas → Guardar lista**.

---

## Atajos de teclado

| Atajo | Acción |
| --- | --- |
| `Ctrl + O` | Abrir archivos |
| `Ctrl + S` | Guardar lista (`.m3u`) |
| `Ctrl + F` | Buscar canción |
| `Ctrl + Q` | Salir |
| `F11` | Visualización en pantalla completa |
| `F12` | Karaoke en pantalla completa |

---

## Menús

| Menú | Opciones |
| --- | --- |
| **Archivo** | Abrir archivos..., Añadir carpetas..., Salir |
| **Listas** | Nueva pestaña, Renombrar pestaña actual, Abrir/Guardar lista (`.m3u`), Buscar canción, Ordenar A→Z / Z→A, Borrar lista, Eliminar pestaña |
| **Reproducción** | Anterior, Play/Pause, Siguiente, Stop, **Ecualizador y efectos...**, **Propiedades** |
| **Ver** | Cambiar tema Claro / Oscuro, Visualización pantalla completa, Karaoke pantalla completa |
| **Ayuda** | Acerca de... |

---

## Visualizaciones

Se seleccionan en el selector de la pestaña **Visualizaciones**, en el mismo orden que el enum `VIS_MODE_*` de `app.h`:

| # | Nombre | Descripción |
| --- | --- | --- |
| 0 | AIMP Spectrum | Espectro de barras estilo AIMP |
| 1 | Wave / Oscilloscope | Onda clásica |
| 2 | Winamp Classic LED | Barras LED estilo Winamp |
| 3 | Audacious Scope | Osciloscopio de Audacious |
| 4 | GOM Player Ring | Anillo radial estilo GOM |
| 5 | MilkDrop Warp | Efecto warp clásico de MilkDrop |
| 6 | Sonique Starfield | Campo de estrellas de Sonique |
| 7 | CoR's Spec'n'Hopp 1.1 | Espectro saltarín |
| 8 | AIMP Ambience | Ambience de AIMP |
| 9 | Rabbit Hole | Túnel en espiral |
| 10 | Plenoptic | Campo plenóptico |
| 11 | Infinite Rabbit Hole | Túnel infinito |
| 12 | Alchemy | Átomos, órbitas y líneas giratorias |
| 13 | Greenshift | Matriz verde |
| 14 | Mandelbrot Inference | Fractal de Mandelbrot animado |
| 15 | Space Core Tunnel | Túnel espacial |
| 16 | Torus Space | Toro en 3D |
| 17 | Matrix Audio | Lluvia de caracteres estilo Matrix |
| 18 | Noiz2sa | Partículas y geometría |
| 19 | PARSEC47 | Disparos y explosiones |
| 20 | rRootage | Ondas y bloques |
| 21 | Gunroar | Combate y explosiones |
| 22 | Titanion | Osciladores y patrones |
| 23 | Torus Ultra | Toro mejorado |
| 24 | Particles | Partículas con estelas y giro reactivo |
| 25 | Chemistry | Átomos, enlaces, orbitales y burbujas |
| 26 | Goom Ultra | Tentáculos, fuegos artificiales, ondas estéreo, destellos, fractales y lluvia de líneas (9 modos) |
| 27 | Infinity | Feedback real con 5 estilos de onda y 6 paletas |
| 28 | Space X | 10 presets espaciales estilo Winamp/JetAudio |
| 29 | Xoo | Humo/fuego con feedback estilo Sonique |
| 30 | Oscilloscope | CRT verde de doble canal con persistencia de fósforo (3 modos) |
| 31 | Nebula | Osciloscopio volador + fuegos artificiales tipo estrella |
| 32 | Ambience X | Campos RGB con feedback estilo WMP Ambience (11 presets / 4 resoluciones) |
| 33 | Punkie | Ondas dentadas neón (magenta/cian/amarillo) con chispas y estrellas punk |
| 34 | Miffo | Vórtice espacial antihorario con núcleo blanco de 5 aristas y círculos brillantes |
| 35 | Osciloscopio difuminado | Línea de osciloscopio con glow que se desplaza y cambia de color |
| 36 | Back DJ | Loop VJ estilo DJ: mandala/diamante central, haces de luz y anillos |
| 37 | Tunnel Neon | Túnel neón en perspectiva (rombos/anillos violeta-magenta) |
| 38 | MilkDrop | Motor estilo MilkDrop/projectM: feedback warp (`fDecay`, `zoom`, `rot`, `warp`), shader por píxel, ondas aditivas, detección de pulso y 6 presets |

---

## Controles del área de visualización

| Visualización | Clic izquierdo | Clic central | Rueda |
| --- | --- | --- | --- |
| **Goom Ultra** | Siguiente modo (9): `Normal`, `Wave`, `Crystal Ball`, `Amulette`, `Water`, `Hypercos 1`, `Hypercos 2`, `Y-Only`, `Speedway` | — | — |
| **Infinity** | Siguiente estilo (5): `Feedback Echo`, `Waveform Ribbon`, `Infinite Tunnel`, `Mirror Waves`, `Spiral Feedback` | Siguiente paleta (6): `Neon Green`, `Aurora`, `Inferno`, `Ice Blue`, `Magenta`, `Spectrum` | — |
| **Space X** | Siguiente preset (10): `Deep Starfield`, `Warp Speed`, `Ringed Planet`, `Nebula Clouds`, `Meteor Shower`, `Orbital Rings`, `Galaxy Spiral`, `Space Tunnel`, `Binary Stars`, `Asteroid Belt` | — | Preset aleatorio |
| **Oscilloscope** | Siguiente modo (3): `Dual Channel`, `Lissajous XY`, `Single Sweep` | — | — |
| **Ambience X** | Siguiente preset (11): `Swirl`, `Warp`, `Anon`, `Falloff`, `Bubble`, `Windmill`, `Blender`, `Down the Drain`, `Vortex`, `Ripple`, `Drift` | Siguiente resolución (4): `Low (64x48)`, `Medium (96x72)`, `High (128x96)`, `Ultra (160x120)` | — |
| **MilkDrop** | Siguiente preset (6): `Geiss - Feedback Warp`, `Plasma Bloom`, `Hyperspace`, `Beat Detector`, `Tentacle Dream`, `Rainbow Spiral` | — | — |

El modo, estilo, preset o resolución activo se muestra en la **barra de estado**. En cualquier visualización, **doble clic izquierdo o `F11`** alterna la pantalla completa.

---

## Estructura del proyecto

| Archivo | Contenido |
| --- | --- |
| `main.c` | Punto de entrada, menús, barra superior y construcción de la interfaz |
| `app.h` | Constantes, enum `VIS_MODE_*` y estructura `AppData` |
| `visualizer.c` / `visualizer.h` | Despacho de dibujo, estados de visualización y eventos de ratón |
| `milkdrop.c` / `milkdrop.h` | Motor visual estilo MilkDrop/projectM (feedback warp, presets y ondas) |
| `audio_eq.c` / `audio_eq.h` | Reproducción, progreso, ecualizador y efectos DSP |
| `idtag.c` / `idtag.h` | Editor de metadatos (*Propiedades*) |
| `playlist.c` / `playlist.h` | Pestañas, listas `.m3u`, búsqueda y ordenamiento |
| `lyrics_karaoke.c` / `lyrics_karaoke.h` | Letras, karaoke sincronizado y carátulas |
| `mini_player.c` / `mini_player.h` | Mini reproductor y minimizado |
| `network.c` / `network.h` | Descargas HTTP con libcurl y caché |
| `ui_helpers.c` / `ui_helpers.h` | Estilos CSS, iconos y diálogo *Acerca de* |
| `config.c` / `config.h` | Carga y guardado automático de `ultrabar2026.ini` |
| `ultrabar2026.ini` | Configuración persistente del programa |
| `Makefile` | Reglas de compilación de `ultrabar2026` |

---

## Créditos

Desarrollado por **Alan Rodriguez** (`taketoalan@gmail.com`) con `@Gemini Ai`.

Las visualizaciones están inspiradas en plugins clásicos de **AIMP**, **Winamp**, **Sonique**, **MilkDrop** y **Windows Media Player** (Goom, Alchemy, Infinite, Space, Xoo, Oscillograph, Nebula, Ambience, projectM), con implementación propia en Cairo sobre el motor de este proyecto.

## Licencia

Este proyecto está licenciado bajo **GNU General Public License v3.0 (GPLv3)**. Puedes usar, estudiar, modificar y redistribuir el software bajo los términos de la GPLv3; cualquier obra derivada o redistribución del código fuente debe mantenerse bajo la misma licencia.

```text
Copyright (C) 2026 Alan Rodriguez

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <https://www.gnu.org/licenses/>.

```
## Imagenes
![img](img/001.png)
![img](img/002.png)
![img](img/003.png)
![img](img/004.png)
![img](img/005.png)
![img](img/006.png)
![img](img/007.png)
![img](img/008.png)
![img](img/009.png)
![img](img/010.png)
![img](img/011.png)



