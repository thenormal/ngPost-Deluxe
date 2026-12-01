# Archivos NZB

Un archivo NZB lista los artículos de una publicación. Cualquiera que lo tenga puede descargar la publicación de Usenet.

## Dónde se guarda

La carpeta se configura en **Ajustes**, categoría **Archivos NZB**. El archivo toma el nombre de la publicación (el primer archivo o carpeta).

## Cómo usarlo

- Compártelo junto con la contraseña del archivo comprimido, si has puesto una.
- Un programa de descarga (un lector de noticias) lo abre y descarga los archivos.
- Con la ofuscación, el NZB es la **única** forma de encontrar tu publicación: guarda una copia.

## Comprobar un NZB

En la línea de comandos, `--check` verifica que los artículos de un NZB siguen disponibles en el servidor.

En el **Historial**, haz clic derecho en una publicación y elige **Comprobar de nuevo**: la misma comprobación, con los servidores marcados **usar para verificar** (o los servidores activados); el resultado va a la columna **Verificado**.

En la página **Historial**, el botón **Comprobar un NZB...** (o un archivo NZB soltado en la página) abre una ventana que comprueba cualquier NZB, tuyo o no: cuántos artículos siguen ahí, archivo por archivo. **Comprobación rápida** solo pregunta por 200 artículos repartidos por la publicación: mucho más rápido, el porcentaje es entonces una estimación.

## Historial

La página **Historial** lista tus subidas pasadas (fecha, nombre, tamaño, velocidad, archivo comprimido, contraseña, grupos). Puedes desactivar el historial en Ajustes. La contraseña se guarda en texto claro.

La vista **Estadísticas** de esta página (el selector junto a **Lista**) convierte el historial en totales y gráficos: consulta [Estadísticas](09b-statistics.md).

La columna **Verificado** muestra el resultado de la [verificación](07-failed-articles.md) de cada publicación: OK, el número de artículos que faltan, o sin comprobar (*-* para una publicación que no se verificó). Clic derecho en una publicación para más acciones: copiar la contraseña, el nombre o el nombre del archivo comprimido, abrir la carpeta del NZB, **Publicar de nuevo** (sus archivos van a Quick Post, listos para publicarse), **Escribir de nuevo el archivo NFO** (junto al NZB, con el estilo elegido ahora) y **Comprobar de nuevo**. Las publicaciones hechas antes de la versión 1.6 no recuerdan sus archivos: Publicar de nuevo y Escribir de nuevo el archivo NFO no están disponibles para ellas.

### Publicaciones que ya están en el historial

Antes de que empiece una publicación, ngPost busca en el historial una publicación correcta con el mismo nombre de NZB y el mismo tamaño total de los archivos. En **Publicación Rápida** una ventana pregunta si publicarla de nuevo (**Publicar igualmente** o **Cancelar**). En **Publicación Automática** y en la línea de comandos la publicación se omite y una línea del registro lo indica. Para publicarla de todos modos, usa la opción `--allow_repost` o desactiva el aviso en **Ajustes**, categoría **Historial y cola** (tarjeta Historial de las subidas). La comprobación necesita que el historial esté activado y solo mira el nombre y el tamaño: una carpeta renombrada no se reconoce.

## Disponibilidad de las publicaciones antiguas

En **Ajustes**, categoría **Historial y cola**, tarjeta **Disponibilidad de las publicaciones antiguas**, activa **Comprobar de vez en cuando que las publicaciones antiguas siguen en los servidores**. Una vez por hora, cuando no se publica nada, ngPost vuelve a comprobar hasta 10 publicaciones del Historial no comprobadas desde hace 7 días (se puede cambiar), con una muestra de 200 artículos cada una (0: todos), usando los servidores marcados **usar para verificar** (si no, los servidores activados). El resultado va a las columnas **Verificado** y **Última comprobación** del Historial. Una publicación que empieza a desaparecer, o pierde más artículos, se escribe en el registro y se notifica si las notificaciones de errores están activadas. La comprobación se detiene en cuanto empieza una publicación. **Comprobar ahora** comprueba enseguida todas las publicaciones del Historial.

Funciona mientras la ventana está abierta, o con carpetas vigiladas (Docker). En la línea de comandos, `--check_old` comprueba una vez las publicaciones pendientes y sale (para una tarea programada).

## Archivo NFO

Un NFO es un pequeño archivo de texto que describe la publicación: su nombre, la fecha, los archivos con sus tamaños, cómo se preparó (archivo comprimido y par2) y un texto tuyo. Actívalo en la tarjeta **Archivo NFO** de Publicación Rápida o de Publicación Automática (es la misma tarjeta: los ajustes son compartidos).

- **Escribir un archivo NFO junto al nzb**: `nombre.nfo` se guarda en la misma carpeta que `nombre.nzb`.
- **Publicar también el archivo NFO con los archivos**: se sube con la publicación y aparece en el NZB.
- **Incluir información multimedia (MediaInfo)**: activado de forma predeterminada. Para los archivos de vídeo y audio, el NFO lista la duración, el vídeo (formato, tamaño, fotogramas por segundo, HDR), las pistas de audio (idioma, formato, canales, tasa de bits) y los subtítulos. Se describen como máximo 20 archivos (los demás se cuentan) y la lectura se detiene tras 20 segundos. Usa el programa gratuito MediaInfo: viene con el instalador de Windows y la imagen de Docker; en Linux y macOS instala el paquete `mediainfo`, o elige el programa en Ajustes. Sin MediaInfo, el NFO simplemente no tiene sección multimedia.
- **Escribir la contraseña del archivo comprimido**: desactivado de forma predeterminada. En un NFO publicado, la contraseña la puede leer cualquiera que descargue la publicación.
- **Estilo** (botón **Vista previa...**): el aspecto del archivo. **Scene** (por defecto) tiene un gran banner y secciones decoradas, **Clean** es sencillo y moderno, **Box** lo pone todo en un recuadro, **Elegant** va centrado, **Retro** usa barras sombreadas y **Classic** es el formato simple de las versiones anteriores. La vista previa muestra una publicación de ejemplo y sigue tus elecciones. Si los símbolos se ven mal en el programa con el que abres el NFO, marca **Solo caracteres ASCII**. En la línea de comandos: `--nfo_style nombre` y `--nfo_ascii`.
- **Texto añadido al final**: notas, enlaces, lo que quieras decir. El mismo texto se usa para todas las publicaciones.

Cuando los nombres de los archivos están ocultos (ofuscación de los artículos o de los nombres de archivo), el NFO que se publica no lista ningún nombre de archivo ni información multimedia, y el propio archivo recibe un nombre aleatorio. En la línea de comandos usa `--gen_nfo`, `--nfo_in_post`, `--nfo_password` y `--nfo_text file.txt`, además de `--no_nfo_media` y `--mediainfo_path ruta`.
