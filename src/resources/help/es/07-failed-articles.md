# Artículos fallidos y republicación

Durante una subida algunos artículos pueden fallar (se corta una conexión, el servidor los rechaza). ngPost intenta cada artículo varias veces. Si algunos siguen fallando, la publicación termina en naranja y el registro indica cuántos artículos fallaron.

## Republicar los artículos que faltan

Cuando algunos artículos han fallado, selecciona la publicación en la página **Publicaciones**: el botón **Volver a publicar los artículos que faltan** publica de nuevo **solo esos artículos** y corrige el archivo NZB. No hace falta enviar de nuevo toda la publicación.

La nueva publicación aparece como una línea nueva en la lista; si termina sin errores, ya no falta nada.

## Verificación de las publicaciones

En **Ajustes**, categoría **Publicaciones**, tarjeta **Verificación de las publicaciones**, activa **Verificar cada publicación**. Al terminar la subida, ngPost pregunta al servidor por cada artículo (es rápido: no se descarga nada). La publicación muestra **Verificando** en la página **Publicaciones** y el Historial recibe el resultado en la columna **Verificado**. Mientras tanto, la barra de la parte inferior de la ventana y la línea de la publicación cuentan los artículos comprobados (por ejemplo *Verificando 120/308*); durante la espera previa a la comprobación, la barra se mueve sin porcentaje.

- **Qué servidor**: los servidores marcados **usar para verificar** en **Servidores**. Un servidor de otro proveedor muestra que la publicación se ha propagado de verdad; puede estar desactivado, para usarse solo para verificar. Si no hay ningún servidor marcado, se pregunta a los servidores de la publicación.
- **Espera e intentos**: una nueva publicación puede tardar en llegar a otro servidor. ngPost espera antes de comprobar (30 segundos por defecto) y vuelve a buscar los artículos que faltan (3 intentos por defecto) antes de declararlos como faltantes.
- **Volver a publicar lo que falte**: activado por defecto. Los artículos que faltan se vuelven a publicar automáticamente y el NZB se corrige, como con el botón de arriba. El Historial muestra entonces *OK (n publicados de nuevo)*.
- Los archivos originales se borran o mueven (opción de Publicación Automática) solo después de la verificación, y solo si no falta nada.
- Un artículo que no se pudo comprobar (servidor caído, sin respuesta) aparece **sin comprobar**, nunca como OK. **Detener** en la página **Publicaciones** detiene la verificación: la publicación sigue subida.

## Consejos

- Si fallan muchos artículos, la causa suele ser la conexión. Reduce el número de conexiones o revisa los límites del proveedor.
- Si los mismos artículos fallan una y otra vez, revisa tu cuenta y los grupos de noticias.
- El número de reintentos se puede configurar con la opción `--retry` (5 por defecto) o en el archivo de configuración.

Consulta [Servidores y conexiones](02-servers.md).
