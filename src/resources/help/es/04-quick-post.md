# Publicación Rápida

Quick Post prepara una publicación: los archivos y carpetas de la lista forman una release. Al pulsar **Publicar Ficheros**, la publicación pasa a la página **Publicaciones** y Quick Post vuelve a estar vacío, listo para la siguiente release.

## Pasos

1. Añade archivos y carpetas con **Seleccionar archivos** o arrastrándolos.
2. Elige las opciones (abajo).
3. Pulsa **Publicar Ficheros**.

## Opciones

- **Comprimir**: mete los archivos en un archivo comprimido RAR o 7z antes de publicar. Puedes dividirlo en volúmenes.
- **Contraseña**: el archivo comprimido puede tener una contraseña, fija o generada al azar. La contraseña se guarda con la publicación (por ejemplo, en los metadatos del NZB y en el Historial).
- **Nombre aleatorio**: da al archivo comprimido un nombre aleatorio.
- **par2**: crea archivos de recuperación. Ajusta la redundancia en porcentaje: más redundancia permite al descargador reparar más artículos que faltan, pero sube más datos.
- **Ofuscación**: oculta los asuntos de los artículos. Sin el archivo NZB nadie puede encontrar tu publicación, ni siquiera tú.

## Comprobaciones y resumen

Debajo de las tarjetas, una línea te dice qué se va a publicar: el número de elementos, su tamaño y, con compresión o par2, aproximadamente cuánto se sube. El tiempo de subida aparece después de la primera publicación de la sesión, a partir de la velocidad real de esa subida (antes, ngPost no adivina).

El enlace **Vista previa**, abajo a la izquierda, abre una ventana con más detalle cuando lo pides: cuántos archivos comprimidos (volúmenes) aproximadamente, el tamaño de los archivos par2, el número de Articles, el espacio temporal necesario comparado con el libre y el tiempo de subida. El tiempo es solo el de la subida: la compresión y el par2 tardan más. Si todavía no se ha publicado nada en esta sesión, se usa la velocidad de los últimos posts del Historial. No se publica nada.

Cuando pulsas **Publicar Ficheros**, ngPost comprueba primero la publicación. Si algo va mal, una ventana lo explica en palabras sencillas, con un botón que lo arregla:

- **Errores** (la publicación no puede empezar): ningún servidor activado, ningún grupo de noticias válido, carpetas sin compresión, programa rar / 7z o par2 no encontrado, una contraseña activada pero vacía, una carpeta NZB sin permiso de escritura.
- **Avisos** (puedes elegir **Publicar igualmente**): falta la carpeta temporal o puede ser demasiado pequeña, no se encuentra MediaInfo para la información multimedia del NFO.

Tras un arreglo se vuelven a hacer las comprobaciones, así que un problema nuevo aparece enseguida en lugar de a mitad de la publicación. Publicación Automática todavía no tiene esta ventana.

## Nombre, grupos y servidores

La tarjeta **NZB** tiene tres filas más. Vacía, cada una usa lo que está en los Ajustes.

- **Nombre**: una plantilla para el nombre de la publicación (el archivo NZB y, sin nombre aleatorio, el archivo comprimido): `{name}` es el nombre del archivo o carpeta, `{date}` la fecha (2026-11-23), `{time}` la hora (15-04) y `{n}` un número que sube uno en cada publicación. Ejemplo: `{name} [{date}]`.
- **Grupos**: los grupos de esta publicación, con los favoritos (ver [Grupos de noticias](03-newsgroups.md)).
- **Servidores**: todos los servidores activados (por defecto) o solo los que marques en el menú. Una publicación conserva sus servidores en la cola, también tras un reinicio.

Estas filas se recuerdan al cerrar el programa.

## Perfiles

El menú **Perfil** sobre las tarjetas ajusta todas las opciones de una vez.

- **Recomendado**: compresión, nombre y contraseña aleatorios, par2 con un 10 % de redundancia. Es la opción de una instalación nueva.
- **Rápido**: sin compresión, sin nombre ni contraseña aleatorios, sin par2. Para archivos ya comprimidos o para una prueba rápida. Si falta un artículo, no hay nada para repararlo.
- **Máxima protección**: como Recomendado, pero con par2 al 20 % de redundancia. Para posts que deben durar. Tarda más y ocupa más espacio.
- **Nombre oculto, sin contraseña**: compresión y nombre aleatorio, par2 10 %, pero sin contraseña.
- **Conservar los archivos**: como Recomendado, pero los archivos se quedan en el disco tras el post, para volver a publicar o comprobar sin comprimir de nuevo. Ocupa más espacio en disco.
- **Personalizado**: se muestra cuando cambias una opción a mano.
- **Tus propios perfiles**: ajusta las opciones, pulsa **Guardar como perfil...** y ponle un nombre. **Eliminar** borra el perfil elegido. Los perfiles se guardan en el archivo de configuración (clave `profile`) y son los mismos en Publicación Rápida y en Publicación Automática.

La tarjeta **Archivo NFO** (consulta [Archivos NZB](09-nzb-files.md)) también es compartida: Publicación Rápida y Publicación Automática muestran los mismos ajustes.

Al guardar un perfil también puedes guardar la plantilla de nombre, los grupos, los servidores y la carpeta NZB (marca lo que quieras en la ventana). Una parte que no se guarda no cambia al elegir el perfil. Pasa el ratón sobre un perfil del menú para ver lo que contiene.

## Después de Publicar Ficheros

La publicación entra en la cola y el programa muestra la página **Publicaciones**, donde sigues su progreso y su registro. Quick Post conserva tus opciones y crea un nuevo nombre y una nueva contraseña aleatorios, así puedes preparar enseguida la siguiente release. Con **Añadir en pausa** marcado, la publicación espera en la cola hasta que la reanudes.

Consulta también [Progreso y registro](06-progress-and-log.md).
