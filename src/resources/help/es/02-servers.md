# Servidores y conexiones

Un servidor es tu proveedor de Usenet. Puedes introducir varios: las publicaciones se suben a todos los servidores activados.

## Campos

- **Host** y **Puerto**: los da tu proveedor. Los puertos habituales son 563 (o 443) con SSL y 119 sin él.
- **SSL**: úsalo siempre que tu proveedor lo ofrezca. Cifra la conexión.
- **Usuario** y **Contraseña**: tu cuenta.
- **Conexiones**: cuántas conexiones se abren en paralelo. Más conexiones pueden ser más rápidas, pero tu proveedor tiene un límite (a menudo de 20 a 50). Superarlo causa errores.
- **usar para verificar**: se pregunta al servidor para [verificar las publicaciones](07-failed-articles.md) y comprobar archivos NZB. Elige un servidor de otro proveedor; desactívalo si solo debe verificar (así no se usa para subir).
- **reserva**: el servidor no se usa al empezar una publicación. Si las conexiones a los demás servidores se pierden o son rechazadas, la publicación continúa en él automáticamente. Con varios servidores de reserva, se usan uno tras otro, en el orden de la lista (la prioridad).

## Probar conexión

Pulsa **Probar conexión** antes de publicar. La prueba se conecta e inicia sesión, y te dice si el host, el puerto, el ajuste SSL o las credenciales son incorrectos.

## Prueba de velocidad

**Prueba de velocidad...** mide la velocidad de subida del servidor: se publican artículos de datos aleatorios en `alt.binaries.test` (el grupo hecho para pruebas) con 1, 2, 4, 8... conexiones, hasta el máximo que elijas, unos segundos cada vez (como mucho 50 MB cada vez). También mide el tiempo de conexión y la ida y vuelta. Cuenta en tu cuota si tu plan tiene una.

El consejo: el **número de conexiones** es el menor que alcanza el 90 % de la mejor velocidad (más conexiones no van más rápido y cargan el servidor), el **tamaño de artículo** supera los 700 KiB solo cuando la ida y vuelta es larga (como mucho 900 KiB, por debajo del límite de 1 MB de algunos proveedores). **Aplicar el consejo** cambia el servidor y el tamaño de artículo de los ajustes. Si el servidor rechaza conexiones, la prueba se detiene ahí: es el límite de tu proveedor.

## Indexadores y programas de descarga

La página Servidores tiene dos tarjetas más para la página [Buscar](08b-search.md): **Indexadores (página Buscar)**, con la dirección y la clave API de sus indexadores Newznab, y **Programas de descarga (página Buscar)**, con SABnzbd o NZBGet (dirección y clave API, o nombre de usuario y contraseña). **Probar conexión** los comprueba. Los mismos programas de descarga pueden recibir el NZB de cada publicación, véase **Después de publicar** en [Archivos NZB](09-nzb-files.md).

## Errores comunes

- *No se puede conectar*: host o puerto incorrectos, sin internet, o un cortafuegos o una VPN bloquea la conexión.
- *Falló la autenticación*: nombre de usuario o contraseña incorrectos. Reintenta solo unas pocas veces: los proveedores pueden bloquear temporalmente una cuenta tras muchos inicios de sesión fallidos.
- *Demasiadas conexiones*: reduce el número de conexiones.

Consulta también [Problemas comunes](12-problems.md).
