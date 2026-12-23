# Ultrabar2026 (v1.21)

![icono](/img/ultrabar2026-a.png)

Reproductor de audio para Linux desarrollado en **C** con **GTK+ 3**, **GStreamer**, **Cairo** y **libcurl**. Combina una interfaz con menú estilo Geany, pestañas de listas de reproducción editables, ecualizador de 10 bandas con efectos de audio, letras sincronizadas en modo karaoke (pantalla completa) y 24 modos de visualización reactivos al audio.

## Características principales

* **Listas de reproducción en pestañas**:

  * Múltiples pestañas editables (doble clic para renombrar, botón `×` para cerrar).

  * Importación recursiva de múltiples carpetas de audio (`.mp3`, `.flac`, `.ogg`, `.opus`, `.wav`, `.m4a`, `.aac`, `.wma`).

  * Soporte para abrir y guardar listas en formato `.m3u` y `.m3u8`.

  * Resaltado visual de la pista activa.

* **Motor de audio y efectos (GStreamer)**:

  * Ecualizador ISO de 10 bandas estilo VLC (`60 Hz` a `16 kHz`) con preajustes integrados (`Flat`, `Classical`, `Club`, `Dance`, `Full Bass`, `Rock`, `Techno`, etc.).

 ![img](img/005.png)

  * Control de preamplificación (**Preamp** de `-20 dB` a `+20 dB`).

  * Filtros opcionales: Balance estéreo (`audiopanorama`), Compresor dinámico (`audiodynamic`) y Tono/Pitch (`pitch` de SoundTouch).

![img](img/006.png)

## Ventana Principal Tema Claro
 
 ![img](img/001.png)

## Ventana Principal Tema Oscuro

 ![img](img/004.png)

## Karaoke
 
 ![img](img/002.png)

## Karaoke Pantalla Completa Tema Claro

 ![img](img/007.png)

## Karaoke Pantalla Completa Tema Oscuro

 ![img](img/008.png)

* **Carátulas y letras Karaoke**:

  * Extracción de carátulas desde metadatos embebidos, carpeta local (`cover.jpg`, `folder.jpg`, etc.) o descarga automática desde la API de iTunes con caché local.

  * Carga de letras locales (`.lrc` / `.txt`) y búsqueda automática en línea vía **LRCLIB**.

  * Modo **Karaoke** sincronizado con marcas de tiempo LRC, modo editor para guardar cambios y pantalla completa (`F12`).

* **24 Modos de visualización (Cairo)**:

  * Espectro AIMP, Onda / Osciloscopio, Winamp Classic LED, Audacious Scope, GOM Player Ring, MilkDrop Warp, Sonique Starfield, CoR's Spec'n'Hopp 1.1, AIMP Ambience, Rabbit Hole, Plenoptic, Infinite Rabbit Hole, Alchemy, Greenshift, Mandelbrot Inference, Space Core Tunnel, Torus Space, Matrix Audio, Noiz2sa, PARSEC47, rRootage, Gunroar, Titanion y Torus Ultra.

  * Doble clic sobre el visualizador o `F11` para alternar pantalla completa.
 
## Visualizaciones
 
![img](img/011.png)
![img](img/012.png)
![img](img/013.png)
![img](img/014.png)
![img](img/015.png)
![img](img/016.png)
![img](img/017.png)
![img](img/018.png)
![img](img/019.png)
![img](img/020.png)
![img](img/021.png)
![img](img/022.png)
![img](img/023.png)
![img](img/024.png)
![img](img/025.png)
![img](img/026.png)
![img](img/027.png)
![img](img/028.png)
![img](img/029.png)
![img](img/030.png)
![img](img/031.png)
![img](img/032.png)
![img](img/009.png)

* **Minireproductor y temas**:

  * Al minimizar la ventana principal se abre un minireproductor flotante con barra de progreso y controles de reproducción.

  * Alternancia entre tema **claro** y **oscuro**.
 
## Mini Reproductor Tema Claro
![img](img/ultra_claro.png)

## Mini Reproductor Tema Oscuro
![img](img/ultra_oscuro.png)

## Dependencias en Linux

En sistemas basados en Debian / Ubuntu:

```
sudo apt update
sudo apt install build-essential pkg-config \
    libgtk-3-dev \
    libgstreamer1.0-dev \
    libgstreamer-plugins-base1.0-dev \
    libcurl4-openssl-dev \
    gstreamer1.0-plugins-good \
    gstreamer1.0-plugins-bad \
    gstreamer1.0-plugins-ugly \
    gstreamer1.0-libav
    libcurl4-openssl-dev
    python3-mutagen
```

*(Los plugins `good` y `bad` habilitan el ecualizador de 10 bandas, `audiopanorama`, `audiodynamic` y el filtro `pitch`.)*

## Compilación

```
gcc ultrabar2026-v8.c -o ultrabar2026 \
    $(pkg-config --cflags --libs gtk+-3.0 gstreamer-1.0 gstreamer-pbutils-1.0 libcurl) \
    -lm

```

## Icono de la aplicación (`ultrabar2026.png`)

La aplicación busca `ultrabar2026.png` automáticamente para mostrarlo en el diálogo **Acerca de**, la barra de título y el selector de ventanas (`Alt+Tab`). El orden de búsqueda es:

1. Misma carpeta que el ejecutable (`./ultrabar2026.png`).

2. `./icons/ultrabar2026.png`

3. `/usr/share/pixmaps/ultrabar2026.png`

4. `/usr/share/icons/hicolor/256x256/apps/ultrabar2026.png`

5. `/usr/share/icons/hicolor/128x128/apps/ultrabar2026.png`

6. `/usr/share/icons/hicolor/256x256/apps/ultrabar2026.png`

### Integración con el menú y el escritorio (`.desktop`)

Para que el sistema muestre el icono en el lanzador y en el menú de aplicaciones, crea el archivo `~/.local/share/applications/ultrabar2026.desktop`:

```
[Desktop Entry]
Name=Ultrabar2026
Comment=Reproductor de audio y visualizador
Exec=/ruta/completa/a/ultrabar2026
Icon=/ruta/completa/a/ultrabar2026.png
Terminal=false
Type=Application
Categories=AudioVideo;Audio;Player;
StartupWMClass=ultrabar2026

```

Y actualiza la base de datos de accesos directos:

```
chmod +x ~/.local/share/applications/ultrabar2026.desktop
update-desktop-database ~/.local/share/applications/

```

## Atajos de teclado

| Atajo | Acción | 
| ----- | ----- | 
| `Ctrl + O` | Abrir archivos de audio | 
| `Ctrl + S` | Guardar lista de reproducción (`.m3u`) | 
| `Ctrl + Q` | Salir de la aplicación | 
| `F11` | Visualización en pantalla completa | 
| `F12` | Karaoke en pantalla completa | 
| `Esc` | Salir de pantalla completa (Visualizador / Karaoke) | 

## Autoría y contacto

Desarrollado por **Alan Rodriguez** (`taketoalan@gmail.com`) @Gemini Ai.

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
