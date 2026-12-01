# Servidores y conexiones

Un servidor es tu proveedor de Usenet. Puedes introducir varios: las publicaciones se suben a todos los servidores activados.

## Campos

- **Host** y **Puerto**: los da tu proveedor. Los puertos habituales son 563 (o 443) con SSL y 119 sin él.
- **SSL**: úsalo siempre que tu proveedor lo ofrezca. Cifra la conexión.
- **Usuario** y **Contraseña**: tu cuenta.
- **Conexiones**: cuántas conexiones se abren en paralelo. Más conexiones pueden ser más rápidas, pero tu proveedor tiene un límite (a menudo de 20 a 50). Superarlo causa errores.
- **usar para verificar**: se pregunta al servidor para [verificar las publicaciones](07-failed-articles.md) y comprobar archivos NZB. Elige un servidor de otro proveedor; desactívalo si solo debe verificar (así no se usa para subir).

## Probar conexión

Pulsa **Probar conexión** antes de publicar. La prueba se conecta e inicia sesión, y te dice si el host, el puerto, el ajuste SSL o las credenciales son incorrectos.

## Errores comunes

- *No se puede conectar*: host o puerto incorrectos, sin internet, o un cortafuegos o una VPN bloquea la conexión.
- *Falló la autenticación*: nombre de usuario o contraseña incorrectos. Reintenta solo unas pocas veces: los proveedores pueden bloquear temporalmente una cuenta tras muchos inicios de sesión fallidos.
- *Demasiadas conexiones*: reduce el número de conexiones.

Consulta también [Problemas comunes](12-problems.md).
