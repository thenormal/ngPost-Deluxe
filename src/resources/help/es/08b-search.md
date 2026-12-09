# Buscar

La página **Buscar** encuentra publicaciones que otras personas han subido a Usenet y prepara su archivo NZB. ngPost solo busca y prepara el NZB: **no descarga**. La descarga la hace su programa de descargas (SABnzbd o NZBGet).

## Qué necesita

- Una cuenta en un **indexador** que tenga la **API Newznab** (el estándar que también usan Sonarr, Radarr y SABnzbd). Su dirección y su **clave API** están en su perfil del indexador.
- Para enviar los archivos NZB: SABnzbd o NZBGet, en este equipo, en un NAS o en un servidor.

Ambos se configuran en la página **Servidores**: la tarjeta **Indexadores (página Buscar)** y la tarjeta **Programas de descarga (página Buscar)**. Escriba la dirección (y la clave API, o el nombre de usuario y la contraseña) y pulse **Probar conexión**. Si una dirección empieza por `http://` y no está en su red local, la clave o la contraseña viaja en claro: use `https://` si puede.

Mientras no haya un indexador, la página Buscar muestra un botón **Añadir un indexador**.

## Buscar

1. Escriba una parte del nombre, o elija solo una **Categoría**.
2. Elija **Todos los indexadores** o uno solo y pulse **Buscar**. Con varios indexadores los resultados se juntan y la misma publicación aparece una sola vez.
3. La tabla se ordena por cualquier columna. **Más resultados** pide los siguientes.

El número de peticiones que quedan para hoy (en la última búsqueda) se muestra cuando el indexador lo indica: las cuentas gratuitas tienen pocas.

### Filtros

El botón **Filtros** contiene el tamaño (**Tamaño desde**, hasta), la **Antigüedad hasta** en días, el **Grupo de noticias** y el número de **Archivos como mínimo**. Se envían con la siguiente búsqueda (un indexador que los conoce devuelve menos resultados) y ocultan al instante los resultados que no coinciden. Una publicación no se oculta por un dato que su indexador no da. **Borrar los filtros** los quita.

## Después de encontrar una publicación

Seleccione una o varias publicaciones y luego:

- **Enviar a SABnzbd / NZBGet**: ngPost envía él mismo el archivo NZB, así la clave API del indexador se queda en ngPost. El programa de descargas descarga las publicaciones.
- **Ver contenido**: guarda el archivo NZB y lo abre en la página [Herramientas NZB](09c-nzb-tools.md), para ver sus archivos, tamaños y contraseña antes de descargar.
- **Guardar el NZB**: los archivos se guardan en la carpeta indicada (**Cambiar...** para elegir otra). Con **Abrir después de guardar** se abren con el programa de su equipo para archivos `.nzb`.
- **Comprobar disponibilidad...**: antes de descargar, se pregunta a sus servidores (página Servidores) si los Articles siguen ahí. El indexador lo cuenta como una descarga.

## Búsquedas guardadas

**Guardar esta búsqueda** conserva el texto, el indexador, la categoría y los filtros. Una búsqueda guardada se vuelve a comprobar cada pocas horas **mientras el programa esté abierto** (cada 6 horas por defecto, de 1 a 24: **Comprobar las búsquedas guardadas cada**). Cada comprobación cuesta **una petición en cada indexador**. Cuando aparecen publicaciones nuevas recibe un aviso y un número junto a Buscar en la barra izquierda; las nuevas están en negrita («Nuevo desde la última vez»). No se descarga ni se envía nada solo: eso es trabajo de Sonarr y Radarr.

Abra, **Comprobar ahora**, renombre o elimine una búsqueda guardada desde la lista **Búsquedas guardadas**.

## Historial de las búsquedas

Las últimas 50 búsquedas se sugieren mientras escribe. En **Ajustes** puede desactivarlo y vaciar la lista. Se guardan en un archivo aparte (`ngPost_search_history.json`) que nunca se exporta con los ajustes.

Véase también [Archivos NZB](09-nzb-files.md) y [Herramientas NZB](09c-nzb-tools.md).
