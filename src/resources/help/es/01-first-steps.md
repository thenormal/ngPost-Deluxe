# Primeros pasos

Esta página te lleva desde una instalación nueva hasta tu primera publicación.

## Qué necesitas

- Una cuenta con un **proveedor de Usenet** (nombre del host, puerto, nombre de usuario y contraseña).
- Los archivos o carpetas que quieres publicar.
- Opcionalmente, las herramientas para comprimir (**7-Zip** o **RAR**) y para crear archivos par2 (**ParPar** o **par2**). El instalador de Windows ya incluye 7-Zip y ParPar.

## Tu primera publicación

Mientras no haya un servidor y un grupo de noticias configurados, una barra azul en la parte superior de Publicación Rápida y de Publicación Automática te dice qué falta, con un botón que abre la página adecuada. Desaparece sola.

1. Abre **Servidores**, añade tu proveedor y pulsa **Probar conexión**. Consulta [Servidores y conexiones](02-servers.md).
2. Abre **Ajustes**, categoría **Publicaciones**, tarjeta **Grupos de noticias**, y añade al menos un grupo de noticias. Consulta [Grupos de noticias](03-newsgroups.md).
3. Abre **Publicación Rápida**, pulsa **Seleccionar archivos** (o arrastra archivos y carpetas a la ventana).
4. Elige las opciones que quieras (compresión, par2, contraseña) y pulsa **Publicar Ficheros**.
5. Sigue el progreso en la parte inferior de la ventana y en el registro. Al final el **archivo NZB** se guarda y se muestra en el registro.

El archivo NZB es el «mapa» de tu publicación: sin él nadie puede encontrar los artículos, sobre todo si usas la ofuscación. Guárdalo bien.

## Dónde está cada cosa

La barra izquierda tiene un icono para cada página (un número muestra las publicaciones en curso, o las publicaciones nuevas de las búsquedas guardadas):

- **Inicio**: la página con la que se abre el programa. Las cifras del día, el gráfico de la velocidad total, los avisos (por ejemplo Articles que faltan, con los botones **Comprobar de nuevo** y **Publicar de nuevo**), las publicaciones en curso y las últimas publicaciones. Mientras no haya un servidor y un grupo de noticias configurados, muestra en su lugar tres pasos (añadir el servidor, elegir un grupo de noticias, publicar) y un botón para importar una configuración existente. En **Ajustes** puede elegir abrir en **Publicaciones** (**Empezar siempre en Inicio**).
- **Publicación guiada**: responda a unas preguntas y la publicación se prepara por usted. Véase [Publicación guiada](01b-guided-post.md).
- **Quick Post**: publique archivos y carpetas ahora.
- **Auto Posting**: analizar o vigilar carpetas.
- **Publicaciones**: las publicaciones en curso, con filtros por estado.
- **Buscar**: encuentre publicaciones en Usenet con sus indexadores. Véase [Buscar](08b-search.md).
- **Herramientas NZB**: ver, unir, dividir y limpiar archivos NZB. Véase [Herramientas NZB](09c-nzb-tools.md).
- **Servidores**: sus proveedores de Usenet, indexadores y programas de descarga.
- **Ajustes**: opciones por defecto del programa, en cinco categorías (General, Publicaciones, Archivos NZB, Notificaciones, Historial y cola).
- **Historial**: todo lo que ha publicado, con sus [estadísticas](09b-statistics.md).
- **Ayuda**: esta sección.

Puede arrastrar archivos y carpetas a cualquier página para publicarlos.

## Búsqueda rápida

**Ctrl+K** (o el botón **Ir a...** en la parte superior de la barra izquierda) abre una ventana para saltar a una página, una publicación, el Historial o una acción: escriba unas letras y pulse Intro. Busca en todo el Historial; cuando hay más resultados que líneas, la última línea los abre todos en la página Historial.

## Aspecto y área de notificación

En **Ajustes**, categoría **General**, puede elegir el tema (claro, oscuro o **Seguir Windows**), **Reducir animaciones**, y mostrar un icono en el **área de notificación** con la velocidad y un menú (Abrir, **Pausar todo**, Salir). Con **Al cerrar la ventana, seguir en el área de notificación** las publicaciones continúan después de cerrar la ventana. Un clic en la notificación de una publicación la abre. Si inicias ngPost de nuevo mientras ya está en marcha (oculto en el área de notificación, por ejemplo), la ventana en marcha pasa al primer plano y la copia nueva se cierra; un archivo `.nzb` que se le dé se abre en las Herramientas NZB.

## Nuevas versiones

Una vez al día, al iniciar el programa, ngPost Deluxe pregunta a GitHub si existe una versión más reciente (GitHub solo ve tu dirección IP). Si la hay, aparece un botón **Version X available** en la parte inferior de la barra izquierda: haz clic para abrir la página de la versión. No se descarga ni se instala nada por sí solo, y las versiones candidatas nunca se anuncian.

Para desactivarlo, desmarca **Buscar una nueva versión al iniciar el programa** en **Ajustes**, categoría **General**, tarjeta **Interfaz**. La versión de línea de comandos y la imagen de Docker nunca lo comprueban.

## Cambiar de ordenador o compartir una configuración

En **Ajustes**, categoría **Historial y cola**, tarjeta **Exportar e importar los ajustes**, **Exportar los ajustes...** escribe un archivo de texto con los ajustes del programa, los perfiles, los grupos de noticias favoritos, las notificaciones elegidas y, si quieres, los servidores. **Importar los ajustes...** lee ese archivo en otro ordenador y muestra lo que contiene antes de cambiar nada.

El archivo nunca contiene una contraseña, un token, la dirección de una notificación, la contraseña fija de los archivos ni una carpeta del ordenador. Los servidores importados quedan desactivados hasta que escribas su contraseña en **Servidores**. Los servidores que ya tienes no se tocan, y un perfil con el mismo nombre se conserva salvo que pidas reemplazarlo. La configuración anterior se guarda junto a la nueva (`.before-import`) y ngPost se reinicia para usar los nuevos ajustes.

Desde la línea de comandos: `--export_settings archivo` y `--import_settings archivo` (después el programa sale).

Siguiente: [Servidores y conexiones](02-servers.md).
