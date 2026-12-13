<img align="left" width="80" height="80" src="src/resources/icons/ngPost.png" alt="ngPost">

# ngPost Deluxe

[English](README.md) | [Français](README_FR.md) | [Deutsch](README_DE.md) | [Italiano](README_IT.md) | **Español** | [Nederlands](README_NL.md) | [Português](README_PT.md) | [中文](README_ZH.md)

**Un cargador de Usenet rápido, gratuito y moderno para Windows, Linux y Docker.**<br/>
Comprime, añade par2, ofusca y publica tus archivos desde una interfaz limpia (temas claro y oscuro) o desde la línea de comandos.

[![Latest release](https://img.shields.io/github/v/release/thenormal/ngPost-Deluxe)](https://github.com/thenormal/ngPost-Deluxe/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/thenormal/ngPost-Deluxe/total)](https://github.com/thenormal/ngPost-Deluxe/releases)
[![Build](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/build-windows.yml/badge.svg?branch=master)](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/build-windows.yml)
[![Tests](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/tests.yml/badge.svg?branch=master)](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/tests.yml)
[![Docker](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/docker.yml/badge.svg)](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/docker.yml)
![Platforms](https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20Docker-lightgrey)
![Languages](https://img.shields.io/badge/interface-8%20languages-informational)
[![Licence: GPL v3](https://img.shields.io/badge/licence-GPL%20v3-blue)](LICENSE)

[![Download](https://img.shields.io/badge/Download-latest%20release-2ea44f?style=for-the-badge)](https://github.com/thenormal/ngPost-Deluxe/releases/latest)

**ngPost Deluxe** es una versión revisada y rediseñada del famoso cargador de Usenet **ngPost**.<br/>
Es un fork de [mbruel/ngPost](https://github.com/mbruel/ngPost) (v4.16, licencia GPL v3). Todo el mérito del programa original corresponde a su autor, Matthieu Bruel.<br/>

### Primeros pasos
| Instalador de Windows | Windows portátil | Docker / Unraid |
|---|---|---|
| Descarga `ngPostDeluxe-v…-win64-setup.exe` (o `win32`) desde la página [Releases](https://github.com/thenormal/ngPost-Deluxe/releases/latest). 7-Zip está incluido. | Descomprime `ngPostDeluxe-v…-win64.zip` (o `win32`) donde quieras e inicia `ngPostDeluxe.exe`. Los ajustes están en el `ngPost.conf` junto al programa. | Imagen `ghcr.io/thenormal/ngpost-deluxe` con una plantilla para Unraid. Ver [docker/README.md](docker/README.md). |

> Windows puede mostrar «Windows protegió su PC» porque el instalador no está firmado digitalmente: haz clic en **Más información** y luego en **Ejecutar de todas formas**.

### Inicio rápido
1. Instala e inicia ngPost Deluxe.
2. Abre **Servers**, añade tu servidor de Usenet y pulsa **Test connection**.
3. Abre **Quick Post** y arrastra tus archivos o carpetas a la ventana. Para publicar una release por cada archivo o carpeta usa **Publicación Automática**. El perfil **Recomendado** es un buen punto de partida (compresión, nombre y contraseña aleatorios, par2 10 %).
4. Pulsa **Post Files**. El archivo NZB se escribe en la carpeta elegida en los ajustes y cada subida aparece en **History**.

> ¿Primera vez con ngPost Deluxe? Prueba **Publicación guiada** en la barra lateral: te hace unas preguntas y prepara la publicación por ti.

¿Ya usas ngPost? Copia tu `ngPost.conf` en `%APPDATA%\ngPost Deluxe` y tendrás tus servidores y ajustes.

### Capturas de pantalla

| Publicación guiada (tema claro) | Quick Post (tema claro) |
|---|---|
| ![Publicación guiada (tema claro)](docs/screenshots/guided-post.png) | ![Quick Post (tema claro)](docs/screenshots/quick-post.png) |
| **Publicación Automática (tema claro)** | **Historial** |
| ![Publicación Automática (tema claro)](docs/screenshots/auto-posting.png) | ![Historial](docs/screenshots/history.png) |
| **Estadísticas (tema oscuro)** | **Ajustes (tema oscuro)** |
| ![Estadísticas (tema oscuro)](docs/screenshots/statistics-dark.png) | ![Ajustes (tema oscuro)](docs/screenshots/settings-dark.png) |
| **Servidores (tema oscuro)** | **Inicio (tema claro)** |
| ![Servidores (tema oscuro)](docs/screenshots/servers-dark.png) | ![Inicio](docs/screenshots/home.png) |
| **Herramientas NZB (tema claro)** | **Buscar (tema claro)** |
| ![Herramientas NZB](docs/screenshots/nzb-tools.png) | ![Buscar](docs/screenshots/search.png) |

### Qué cambia en este fork

**Fácil de usar**
-   **Publicación guiada**: un asistente en la barra lateral que pregunta qué quieres hacer (una release, cada elemento, analizar una carpeta, vigilar una carpeta), qué publicar, las opciones y dónde, y luego prepara la publicación con las mismas comprobaciones que Quick Post y la Publicación Automática. Recuerda tus últimas opciones y puede iniciar varias publicaciones a la vez
-   **Una lista única de los posts**: la página Posts muestra todos los posts juntos (estado, barra de progreso, gráfico de velocidad, tamaño, tiempo restante, NZB, contraseña y un registro de cada post con filtros y búsqueda). Cada post tiene una prioridad, se puede pausar y reordenar (botones, clic derecho, arrastrar y soltar) y la cola se conserva tras un reinicio. Quick Post es ahora un formulario que vuelve a quedar vacío tras cada post
-   **Publicación Automática, rediseñada**: tres opciones claras (publicar lo que elijo, escanear una carpeta una vez, vigilar una carpeta y publicar lo que llega), vista previa de lo que se publicará con los tamaños, estado de la vigilancia de la carpeta siempre visible (carpeta, publicaciones de hoy, botón de pausa) y elección de qué pasa con los archivos después: nada (por defecto), moverlos a una carpeta «Posted» o borrarlos
-   **Perfiles**: un perfil «Recomendado» ya listo (compresión, nombre y contraseña aleatorios, par2 10 %) y tus propios perfiles, guardados desde el menú de Quick Post y Publicación Automática
-   **Perfiles completos**: un perfil también guarda la plantilla del nombre (`{name}`, `{date}`, `{time}`, `{n}`), los grupos de noticias, los servidores y la carpeta de los NZB. Los grupos y servidores se pueden elegir para cada post, también para las carpetas vigiladas, y los grupos más usados se pueden marcar como favoritos
-   **Comprobaciones antes de publicar**: una ventana en palabras sencillas con la corrección en un clic (sin servidor o grupo, carpetas sin compresión, rar / 7z o par2 no encontrados, contraseña vacía, carpeta NZB no escribible...)
-   **Recuerda tus elecciones**: Quick Post y Auto Posting conservan las últimas opciones y el perfil seleccionado para el próximo inicio, y el botón Publicar queda siempre visible bajo la página con desplazamiento
-   **Ayuda en el primer inicio**: una barra dice qué falta (servidor, newsgroup) con un botón a la página correcta; los **Ajustes** ahora están en cinco categorías
-   **Grupos de noticias**: un cuadro con «chips», sugerencias y comprobaciones, y un menú para elegir adónde van las publicaciones cuando hay varios grupos
-   **Nueva interfaz**: barra lateral (Quick Post, Publicación Automática, Servidores, Ajustes, Historial), páginas con tarjetas, opciones avanzadas ocultas hasta que se necesitan, un nuevo icono y una pantalla vacía que explica qué hacer. **Temas claro y oscuro**, o automático como Windows (clave `theme`). Define la variable de entorno `NGPOST_NO_THEME` para volver al aspecto nativo
-   **Nueva sección Servidores**: lista de servidores con un indicador de estado y una casilla activado/desactivado, ficha de detalle (contraseña visible a petición) y un botón **Probar conexión** que comprueba el acceso. Modificar los servidores durante una subida ya no puede bloquear ngPost

**Informado**
-   **Estadísticas** (página Historial, selector Lista / Estadísticas): totales y gráficos del periodo elegido (hoy, 7 días, 30 días, 12 meses, todo): datos publicados, velocidad, resultados, días y horas más activos, grupos de noticias, servidores, cómo se iniciaron las publicaciones y opciones usadas, además de clasificaciones. Exportación a documento PDF, página web, archivo CSV o imágenes PNG de los gráficos
-   **Página Historial**: cada subida se registra (`ngPost_history.csv` junto a la configuración, o `POST_HISTORY`) con su estado, número de archivos y duración. La página las muestra con búsqueda, filtro por periodo, totales, contraseñas ocultas hasta que se piden, copia, exportación y carpeta del NZB. Cuidado: el archivo contiene las contraseñas de los archivos comprimidos en texto claro
-   **Notificaciones** cuando las publicaciones terminan o fallan: notificación del sistema, Discord, Telegram o un webhook, un mensaje al final o uno por cada publicación
-   **Más notificaciones**: correo electrónico, ntfy, Gotify, Pushover y Slack, junto a la notificación del sistema, Discord, Telegram y webhook (un mensaje al final o uno por post, nunca las contraseñas)
-   **Archivo NFO** escrito junto al NZB (se puede publicar con los archivos, con la contraseña si quieres) e información del vídeo con MediaInfo: duración, vídeo, audio y subtítulos
-   **Archivo NFO en seis estilos** (Scene, Clean, Box, Elegant, Retro y el antiguo Classic) con una vista previa en el programa, un banner del programa y una opción de solo caracteres ASCII
-   **¿Ya publicado?** Un aviso lista los elementos que ya están en el historial, con una casilla «Publicar de nuevo», en lugar de una pregunta por cada publicación
-   **Diagnóstico**: ngPost registra la duración y la velocidad de cada fase (compresión, par2, subida), los errores y los bloqueos, y el botón **Informe de diagnóstico** guarda un informe para analizar un problema. Contraseñas, usuarios y nombres de archivo se ocultan, no se envía nada

**Fiable**
-   **Artículos fallidos**: un artículo que falla se vuelve a intentar en otro servidor y en una segunda ronda; el botón **Repost missing Articles** publica solo los que faltan y corrige el NZB; los archivos originales se conservan cuando hay artículos fallidos
-   **Cola**: las publicaciones sin terminar se guardan y se ofrecen de nuevo en el siguiente inicio (`--resume_queue` en línea de comandos)
-   **Carpetas vigiladas recordadas**: si el programa se cierra mientras la Publicación automática vigila carpetas, el siguiente inicio propone vigilarlas de nuevo
-   **Contraseña incorrecta**: la publicación se detiene, con un mensaje claro, cuando el servidor rechaza el inicio de sesión en todas las conexiones
-   **Problemas más claros**: un aviso cuando la carpeta temporal está sincronizada (OneDrive y similares), un mensaje cuando los archivos de origen se leen despacio y un error claro con el nombre del archivo o carpeta movidos antes de la compresión (7-Zip ya no los busca en todos los discos)
-   **Verificación**: cuando termina la subida, ngPost pregunta al servidor por cada artículo (STAT) y dice si la publicación está completa, también en un servidor de otro proveedor; los artículos que faltan se vuelven a publicar solos y se corrige el NZB (desactivada por defecto; Ajustes, Publicaciones, o `--verify` en la línea de comandos). Los archivos originales solo se borran o se mueven después de la verificación
-   **Una publicación continúa donde se quedó**: tras un reinicio, un fallo o conexiones perdidas se usan los archivos comprimidos y los par2 ya preparados y solo se envían los artículos que aún no están en el servidor
-   **Servidores de reserva**: un servidor marcado como «backup» solo se usa cuando se pierden o se rechazan todas las demás conexiones, así la publicación sigue sola
-   **Disponibilidad de las publicaciones**: **Comprobar un NZB** (página Historial o `--check`) muestra, archivo por archivo, cuánto de una publicación sigue en los servidores; una vez por hora, cuando no se publica nada, se vuelven a comprobar las publicaciones antiguas del historial y se avisa cuando una empieza a desaparecer (desactivada por defecto; `--check_old`). Clic derecho en el Historial: **Publicar de nuevo**, **Escribir de nuevo el archivo NFO**, **Comprobar de nuevo**; **Comprobar de nuevo** funciona también con varias publicaciones seleccionadas, con una sola ventana de progreso y un solo resumen. Si el historial no tiene la contraseña de una publicación, se lee de su NZB

**Nuevo aspecto, Búsqueda y NZB** (1.7)
-   **Nuevo aspecto**: una página **Inicio** con una guía para el primer arranque, una barra lateral con indicadores, la búsqueda rápida **Ctrl+K** (una página, una publicación o una acción), filtros por estado en la página Publicaciones y animaciones suaves (se pueden desactivar)
-   **Búsqueda en Usenet**: la página **Buscar** usa tus indexadores con la API Newznab (el estándar de Sonarr, Radarr y SABnzbd): todos los indexadores juntos, comprobación de disponibilidad, historial y búsquedas guardadas con aviso de los resultados nuevos
-   **Envío a SABnzbd o NZBGet**: desde la Búsqueda y después de la publicación (copia en una carpeta, envío a una dirección o a un programa de descarga, con nuevos intentos si falla). El Historial muestra **NZB enviado**
-   **Herramientas NZB**: ver el contenido de un NZB, cambiar su título y contraseña, unir, dividir, quitar los archivos repetidos y comprobar los archivos descargados con un archivo **SFV**. El NZB que abres nunca se modifica
-   **Vista previa antes de publicar**: archivos comprimidos, par2, Articles, espacio temporal y tiempo de subida (`--dry_run` en la línea de comandos), y un aviso en el registro cuando la carpeta temporal puede ser demasiado pequeña
-   **Archivo de control SFV** en la publicación, **archivo NFO sin publicidad** y más perfiles listos (Rápido, Máxima protección, Nombre oculto, Conservar los archivos)
-   **Copiar NZB** desde la página Publicaciones, un NZB soltado en cualquier página se abre en las Herramientas NZB, y una **búsqueda de newsgroups** en tu servidor mientras escribes

**Rápido y bajo control**
-   **ParPar** (un generador de par2 mucho más rápido) se incluye para Windows de 64 bits (v0.4.6, dominio público) y se usa automáticamente cuando `parpar.exe` está en la carpeta de ngPost. Se ha quitado par2cmdline de 64 bits del paquete; el de 32 bits se mantiene para Windows de 32 bits
-   **Compresión más rápida en Windows**: la salida de 7-Zip / rar ahora se lee a medida que llega (un post de 115 MB esperaba 200 s, ahora 1 s)
-   **Límite de velocidad**: una velocidad máxima de subida en MB/s para todas las conexiones y todas las publicaciones juntas (Ajustes, Publicaciones, Subida; `--max_speed` en la línea de comandos), para que el resto de tu conexión siga siendo usable. Se puede cambiar mientras se publica
-   **Codificación mucho más rápida**: la codificación yEnc y el CRC32 usan las instrucciones más rápidas de la CPU ([rapidyenc](https://github.com/animetosho/rapidyenc), dominio público): de 13 a 27 veces más rápida en un núcleo y alrededor de un 65 % menos de CPU al publicar
-   **Prueba de velocidad de un servidor** (página Servidores o `--speed_test`): prueba 1, 2, 4, 8... conexiones, mide la velocidad y el tiempo de respuesta, recomienda el número de conexiones y el tamaño de artículo y los aplica con un clic

**Seguridad**
-   **Corrección de seguridad**: posible desbordamiento de memoria en el búfer de codificación yEnc (con ciertos datos la salida podía ser mayor que el búfer)
-   **Contraseña del archivo fuera de la línea de comandos**: 7-Zip la recibe por su entrada estándar y rar mediante la variable de entorno `RAR`, así que ya no aparece en la lista de procesos

**Paquetes e idiomas**
-   **Imagen Docker** de la versión de línea de comandos: vigila una carpeta y publica todo lo que llega, con una plantilla para **Unraid** y una guía para usarla detrás de una VPN
-   **Instalador de Windows** (64 y 32 bits, con **7-Zip incluido**) y paquetes ZIP portátiles, creados automáticamente en GitHub y publicados en las Releases (`ngPostDeluxe.exe`)
-   **Aviso de nueva versión**: una vez al día el programa pregunta a GitHub por la última versión y muestra un botón «Versión X disponible» en la barra lateral (no descarga nada; se desactiva en los Ajustes)
-   **Ayuda en 8 idiomas**, un botón **Feedback** en la ventana Acerca de (abre una nueva incidencia de GitHub ya rellenada) y las notificaciones en el informe de diagnóstico

**Ajustes y herramientas**
-   **Exportar e importar los ajustes**: lleva ajustes, perfiles, notificaciones y servidores a otro ordenador (Ajustes, Historial y cola; `--export_settings` y `--import_settings`). Las contraseñas, los tokens y las carpetas del ordenador nunca van en el archivo
-   **NZB_POST_CMD**: los marcadores pueden contener espacios (una ruta como `C:\Mis carpetas\archivo.nzb` sigue siendo UN SOLO argumento) y el comando se lanza en segundo plano (ngPost ya no lo espera, así que su código de salida ya no se registra)
-   **RAR_EXTRA y PAR2_ARGS**: se analizan respetando las comillas. 7-Zip se detecta por el nombre del programa y no por toda la ruta
-   **Guardado automático**: cada cambio de los ajustes se guarda automáticamente (el archivo anterior se conserva como `ngPost.conf.bak`)

Los instaladores y paquetes portátiles para Windows y la imagen Docker están en [Releases](https://github.com/thenormal/ngPost-Deluxe/releases/latest). En los demás sistemas, compílalo desde el código fuente (ver abajo).<br/>

La lista completa de cambios de cada versión está en las [notas de la versión](https://github.com/thenormal/ngPost-Deluxe/releases) y en la [hoja de ruta](ROADMAP.md).

### Funciones principales
-   **Cargador de Usenet por línea de comandos y con una bonita interfaz gráfica** para binarios, desarrollado en **C++11/Qt5**
-   está diseñado para ser **lo más rápido posible** y ofrecer TODAS las funciones principales **para publicar datos de forma fácil y segura**.
-   puede **comprimir** (con tu programa rar externo) y **generar los par2** antes de publicar!
-   tiene una **cola de publicación** para preparar varias publicaciones (sobre todo en la interfaz gráfica con pestañas).
-   **prepara la siguiente publicación mientras sube la actual** (compresión + generación de par2)
-   puede **automatizar publicaciones** **escaneando carpetas** y publicando cada archivo/carpeta por separado tras comprimirlos (con un posible nombre de archivo y contraseña aleatorios) y generar los par2!
-   puede **vigilar carpetas y publicar cada nuevo archivo/carpeta** por separado tras comprimirlos.
-   puede **borrar automáticamente archivos/carpetas una vez publicados** (solo con la vigilancia en la interfaz gráfica y con --auto y --monitor a la vez en la línea de comandos)
-   puede **ejecutar un COMANDO o un script tras cada publicación** (ver NZB_POST_CMD en el archivo de configuración)
-   puede **apagar el ordenador** cuando todas las publicaciones han terminado
-   **perfiles** de opciones, **archivo NFO** con la información del vídeo (MediaInfo), **comprobaciones antes de publicar**, aviso de lo que ya está en el historial y **notificaciones** (sistema, Discord, Telegram, webhook)
-   asistente **Publicación guiada** y **Estadísticas** de tus subidas (gráficos, exportación a PDF, página web, CSV o PNG)
-   está **traducido al chino, neerlandés, inglés, francés, alemán, italiano, portugués y español**.

### Palabras clave de configuración modificadas en este fork
El archivo de configuración funciona como en el proyecto original (por defecto: **~/.ngPost** en Linux y Mac, **ngPost.conf** en la carpeta de instalación en Windows). Aquí solo se listan las palabras clave cuyo comportamiento ha cambiado:

- **NZB_POST_CMD**: comando ejecutado después de cada post. Los marcadores pueden contener espacios y el comando se ejecuta en segundo plano (su código de salida no se registra)
- **RAR_EXTRA**: para personalizar el comando rar (no hace falta poner 'a', '-idp' ni '-r'). No hace falta para 7-zip, salvo que quieras cambiar el nivel de compresión.
- **PAR2_PATH**: para cambiar el generador de par2 y poder usar [Parpar](https://github.com/animetosho/ParPar) o [Multipar](http://hp.vector.co.jp/authors/VA021385/). (par2cmdline es el generador incluido por defecto; ParPar se usa automáticamente en Windows de 64 bits si `parpar.exe` está en la carpeta de ngPost)
- **PAR2_ARGS**: para personalizar el comando par2, sobre todo si eliges otro programa distinto del par2cmdline por defecto
- **theme**: tema de la interfaz, `AUTO` (como Windows), `LIGHT` o `DARK`
- **history**: `ON` (por defecto) u `OFF`, historial de subidas mostrado en la página Historial. Sin **POST_HISTORY** el archivo es `ngPost_history.csv` junto a la configuración. Se añaden nuevas columnas al final de cada línea: estado, número de archivos, duración y archivo NZB; desde la v1.4 también los servidores, las opciones, cómo se inició la publicación y el tamaño exacto
- **move_posted**: carpeta donde Publicación Automática mueve cada archivo o carpeta una vez publicado (junto a cada elemento se crea una carpeta con un nombre como `Posted`, una ruta completa se usa tal cual); también `--move_posted`
- **warn_duplicates**: `ON` (por defecto) u `OFF`, avisa (GUI) u omite (línea de comandos) lo que ya está en el historial; `--allow_repost` lo publica igualmente
- **limit_speed** (`ON` / `OFF`) y **max_speed** (MB/s): velocidad máxima de subida para todas las conexiones juntas, también `--max_speed`; `max_speed` solo activa el límite (cómodo con Docker)
- **gen_nfo**, **nfo_in_post**, **nfo_password**, **nfo_media** (`ON` / `OFF`), **mediainfo_path** y **nfo_text**: archivo NFO escrito junto al NZB, publicado con los archivos, con la contraseña, con la información de MediaInfo; ruta de MediaInfo; texto libre añadido al final
- **profile**: los perfiles de opciones guardados desde la GUI, una línea por perfil (mejor gestionarlos desde el menú de Quick Post y Publicación Automática que a mano)
- **quick_options**, **auto_options**, **quick_profile** y **auto_profile**: las opciones y el perfil de Quick Post y Auto Posting al cerrar el programa, escritos por el propio programa (no hace falta editarlos)
- **check_updates**: `ON` (por defecto) o `OFF`, una vez al día la interfaz busca una versión nueva en GitHub (la línea de comandos y Docker nunca lo hacen)
- **notify_discord**, **notify_telegram_token**, **notify_telegram_chat**, **notify_webhook** y **notify_when** (`all_done` o `each`): notificaciones cuando las publicaciones terminan. Trata las direcciones y el token como contraseñas

### Cómo compilar
#### Linux
Dependencias (Ubuntu / Debian):
```
sudo apt install build-essential qtbase5-dev qt5-qmake libssl-dev
```
Compilar la versión gráfica, o solo la de línea de comandos (no hacen falta las bibliotecas gráficas de Qt):
```
# GUI
cd src && qmake ngPost.pro && make -j$(nproc)

# command line only, in its own folder
mkdir build-cmd && cd build-cmd && qmake ../src/ngPost_cmd.pro && make -j$(nproc)
```
El ejecutable **ngPost** se crea en la carpeta donde has compilado: cópialo a una carpeta de tu PATH.

#### Windows
Instala [Qt 5.15](https://www.qt.io/download) con MinGW y abre `src/ngPost.pro` en Qt Creator, o desde un símbolo del sistema de Qt: `mkdir build && cd build && qmake ../src/ngPost.pro CONFIG+=release && mingw32-make`. El programa se llama `ngPostDeluxe.exe`. El instalador se crea con [Inno Setup](https://jrsoftware.org/isinfo.php) (`installer/ngPostDeluxe.iss`); todos los pasos de los paquetes oficiales están en `.github/workflows/build-windows.yml`.

#### Docker
Versión de línea de comandos en un contenedor (ver [docker/README.md](docker/README.md)):
```
docker build -t ngpost-deluxe .
```

#### Otros sistemas
Al estar hecho en C++/Qt, se puede compilar y ejecutar en cualquier sistema (macOS, Android...): lo más fácil es [instalar Qt](https://www.qt.io/download) y abrir `src/ngPost.pro` en Qt Creator.

### Documentación completa
Las opciones de línea de comandos, la lista completa de palabras clave de configuración y las guías de instalación son las del proyecto original: consulta el [README de ngPost](https://github.com/mbruel/ngPost#readme). Sus guías de instalación se refieren a los binarios originales, no a este fork.

### FAQ

**Windows dice «Windows protegió su PC». ¿Es seguro?**<br/>
El instalador no está firmado digitalmente (una firma cuesta dinero), por eso SmartScreen avisa ante cualquier programa desconocido. Pulsa **Más información** y luego **Ejecutar de todos modos**. El programa es de código abierto y los paquetes se generan automáticamente a partir de este repositorio.

**¿Dónde están mis ajustes y mi historial?**<br/>
Con el instalador: en `%APPDATA%\ngPost Deluxe` (`ngPost.conf` y `ngPost_history.csv`). Con la versión portátil: `ngPost.conf` junto al programa. Si hay un `ngPost.conf` junto a `ngPostDeluxe.exe`, se usa en lugar del de `%APPDATA%`. El historial se puede mover con `POST_HISTORY`.

**¿Cómo conservo los ajustes del ngPost original?**<br/>
Cierra ngPost Deluxe, copia tu antiguo `ngPost.conf` en `%APPDATA%\ngPost Deluxe` y, si contiene una línea `PAR2_PATH` que apunta a una carpeta antigua, bórrala (el programa usará su propio ParPar). También se lee tu antiguo `ngPost_history.csv`: cópialo junto a la configuración o mantén su ruta en `POST_HISTORY`.

**Algo no funciona (compresión, par2, subida…). ¿Qué puedo hacer?**<br/>
Pulsa **Diagnostic report** en el registro y adjunta el archivo a una [issue](https://github.com/thenormal/ngPost-Deluxe/issues). Las contraseñas, los nombres de usuario y los nombres de archivo están enmascarados y no se envía nada.

**¿Tengo que instalar 7-Zip o rar?**<br/>
No: 7-Zip está incluido en el instalador y en el paquete portátil. En los ajustes puedes elegir otro 7-Zip o WinRAR.

**¿El historial es privado?**<br/>
Contiene las contraseñas de los archivos en texto claro: mantén privados `ngPost_history.csv` y `ngPost.conf` (que contiene el acceso a tu servidor) y no los adjuntes a una issue pública.

### Licencia
[**ngPost**](https://github.com/mbruel/ngPost) se distribuye con la licencia **GPL v3** (ver [LICENSE](LICENSE)). Copyright (C) 2020 Matthieu Bruel. ngPost Deluxe es un fork mantenido por [thenormal](https://github.com/thenormal).

### Preguntas / Problemas / Peticiones
- para preguntas sobre este fork, puedes contactar con su mantenedor en GitHub: [thenormal](https://github.com/thenormal)
- para el programa original, consulta el [proyecto original](https://github.com/mbruel/ngPost) y a su autor Matthieu Bruel

### Idiomas admitidos
Por ahora ngPost está traducido al chino, neerlandés, inglés, francés, alemán, italiano, portugués y español (la traducción al italiano se añadió en este fork).<br/>
Si quieres traducir ngPost a tu idioma, es fácil (hay una buena interfaz para ello: QtLinguist). Los archivos de traducción están en la carpeta **src/lang**.

### Agradecimientos
- Matthieu Bruel (mbruel) por haber creado ngPost y publicarlo bajo GPL v3
- Uukrull por sus intensas pruebas y comentarios y por construir todos los paquetes de MacOS.
- awsms por sus pruebas en un servidor de verdad con conexión de 10 Gb/s que ayudaron a mejorar la velocidad de subida de ngPost y la compatibilidad con multihilo
- animetosho por haber desarrollado ParPar, el generador de par2 más rápido que existe!
- demanuel por el desarrollo de NewsUP, que fue mi primer cargador
- noobcoder1983, tensai y luego yuppie por la traducción al alemán
- tiriclote por la traducción al español
- hunesco por la traducción al portugués
- Peng por la traducción al chino
- todos los usuarios de ngPost ;)

### Apoyar este fork
ngPost Deluxe es gratuito. Si te resulta útil, puedes apoyar su desarrollo en Ko-fi:<br/>
[![Ko-fi](https://img.shields.io/badge/Ko--fi-support%20ngPost%20Deluxe-FF5E5B?logo=ko-fi&logoColor=white)](https://ko-fi.com/thenormal)

### Apoyar al autor original
ngPost fue creado por Matthieu Bruel. Si usas la aplicación y quieres contribuir al esfuerzo, hazlo en el [proyecto original](https://github.com/mbruel/ngPost).
