# Novedades

Una lista breve de lo que ha cambiado en cada versión. La historia completa está en el changelog, en la página del proyecto.

## Versión 1.7

- **Inicio**: la página con la que se abre el programa. Las cifras del día, el gráfico de la velocidad total, los avisos (por ejemplo artículos que faltan, con los botones para comprobar de nuevo o publicar de nuevo), las publicaciones en curso y las últimas publicaciones. En el primer arranque muestra tres pasos para prepararse. Véase [Primeros pasos](01-first-steps.md).
- **Búsqueda rápida (Ctrl+K)**: una sola casilla para ir a una página, una publicación, el Historial o una acción.
- **Buscar**: encuentre publicaciones en Usenet con sus indexadores, envíe su NZB a SABnzbd o NZBGet, o guárdelo. Puede guardar una búsqueda y recibir un aviso cuando aparecen publicaciones nuevas. Véase [Buscar](08b-search.md).
- **Herramientas NZB**: vea lo que hay dentro de un NZB, cambie su título o su contraseña, únalo, divídalo y quite los archivos duplicados. Véase [Herramientas NZB](09c-nzb-tools.md).
- **Archivo de control SFV**: la nueva opción **Añadir al post un archivo de control SFV** (Ajustes > Archivos NZB) añade al post el CRC32 de cada archivo, y la pestaña **Verificar** de las Herramientas NZB comprueba lo que has descargado. Ver [Archivos NZB](09-nzb-files.md) y [Herramientas NZB](09c-nzb-tools.md).
- **Vista previa y aviso de espacio**: el enlace **Vista previa** de Quick Post muestra cómo será el post (archivos comprimidos, par2, Articles, espacio temporal, tiempo de subida) antes de publicar; `--dry_run` hace lo mismo en la línea de comandos. Si la carpeta temporal puede ser demasiado pequeña, se escribe un aviso en el registro del post, también para Guided Post, Auto Posting y la línea de comandos. Ver [Quick Post](04-quick-post.md).
- **Copiar NZB** en la página Publicaciones: copia el archivo NZB de una publicación para pegarlo en una carpeta, un correo o un chat; **Abrir carpeta NZB** ahora selecciona el archivo en Windows. Ver [Cola](05-queue.md).
- **Los archivos NZB se abren en Herramientas NZB**: **Ver contenido** en la página Búsqueda, un NZB soltado en una página o un NZB abierto con ngPost. Ver [Búsqueda](08b-search.md).
- **Pequeñas correcciones**: la rueda del ratón sobre un campo numérico o una lista no seleccionados ahora desplaza la página en lugar de cambiar el valor; el filtro elegido en la página Publicaciones se conserva al reiniciar; en Auto Posting la lista vacía de archivos y los números de la tarjeta Archivo ya no se cortan en ventanas pequeñas.
- **Más perfiles preparados**: además de Recomendado, cuatro nuevos en el menú Perfil: Rápido, Máxima protección, Nombre oculto sin contraseña y Conservar los archivos. Ver [Quick Post](04-quick-post.md).
- **Después de publicar**: cuando una publicación está completa, su NZB puede copiarse en una carpeta, enviarse a una dirección o enviarse a SABnzbd o NZBGet. En el Historial, la columna **NZB enviado** muestra cómo fue. Véase [Archivos NZB](09-nzb-files.md).
- **Búsqueda de grupos de noticias en el servidor**: mientras escribe en una casilla de grupos, el primer servidor activo sugiere los grupos que coinciden.
- **Área de notificación**: un icono con la velocidad y un menú, y las publicaciones pueden continuar al cerrar la ventana. Un clic en una notificación abre esa publicación.
- **Página Publicaciones y registro**: filtros por estado, los servidores de cada publicación, y un registro con filtros y un botón para copiarlo para un informe.
- **Animaciones ligeras** (puede reducirlas en los Ajustes), un tema claro para los usuarios nuevos, y la interfaz y la Ayuda en 8 idiomas.

## Versiones anteriores

- **1.6**: verificación de las publicaciones, una publicación que continúa donde se detuvo, Comprobar un NZB, disponibilidad de las publicaciones antiguas, servidores de respaldo, prueba de velocidad de un servidor, codificación mucho más rápida.
- **1.5**: una lista única de todas las publicaciones con un registro para cada una, prioridad y pausa, perfiles completos, grupos de noticias favoritos, archivo NFO en seis estilos, más notificaciones, exportación e importación de los ajustes.
- **1.4**: Publicación guiada, Estadísticas, límite de ancho de banda.
- **1.3**: Auto Posting rediseñado, perfiles, comprobaciones antes de publicar, archivo NFO con MediaInfo, notificaciones, Ayuda en 8 idiomas.
- **1.2 y anteriores**: artículos fallidos recuperados con Publicar de nuevo los que faltan, una cola que sobrevive a un reinicio, página Historial, página Servidores con Probar conexión, la nueva interfaz con temas claro y oscuro.
