# Grupos de noticias

Los grupos de noticias son los lugares de Usenet donde se publican tus artículos. Se configuran en **Ajustes**, categoría **Publicaciones**, tarjeta **Grupos de noticias**.

## El cuadro de grupos

Cada grupo de noticias es una pequeña «etiqueta»:

- Escribe un nombre y pulsa **Intro**, **Tab**, coma o espacio para añadirlo.
- Mientras escribes, se sugiere una lista corta de grupos habituales.
- Haz clic en la **×** de una etiqueta, o pulsa **Retroceso** en el cuadro vacío, para quitarla.
- Un nombre que no es válido (por ejemplo, sin un punto) se muestra en rojo.

Un nombre válido tiene letras minúsculas, dígitos, `+`, `_` o `-`, separados por puntos, por ejemplo `alt.binaries.test`.

## Búsqueda en el servidor

Mientras escribe en una casilla de grupos, después de al menos 3 letras y una breve pausa, ngPost pregunta a su **primer servidor activo** (no uno de respaldo) solo por los grupos que contienen lo escrito (`LIST ACTIVE *texto*`). La lista completa del servidor nunca se descarga. Los grupos encontrados (50 como máximo) se añaden a las sugerencias, junto a los favoritos y los grupos habituales. Al servidor solo se envían las letras y los signos de un nombre de grupo.

Si el servidor no permite el comando, un mensaje lo dice una vez y ese servidor no se vuelve a consultar hasta reiniciar el programa. Tras un error de conexión o de inicio de sesión no se vuelve a consultar durante un minuto. Las demás sugerencias siguen funcionando.

## Favoritos

Haz clic en la estrella de un grupo para hacerlo favorito (otro clic lo quita). Los favoritos aparecen primero en las sugerencias, en todos los cuadros de grupos. El botón de la estrella a la derecha del cuadro los muestra: haz clic en uno para añadirlo al cuadro o quitarlo. Se guardan en el archivo de configuración (clave `favorite_groups`).

## Los grupos de una sola publicación

Quick Post y la publicación automática tienen su propio cuadro **Grupos**. Vacío, muestra los grupos de los Ajustes, que son los que se usan. Rellénalo para publicar en otros grupos sin cambiar los Ajustes; un perfil puede guardar estos grupos. El menú "Adónde van las publicaciones" de los Ajustes también se aplica a ellos.

## Comprobaciones antes de publicar

ngPost no inicia una publicación si no hay ningún grupo de noticias, o si alguno no es válido. El mensaje te indica que los corrijas en Ajustes.

## Adónde van las publicaciones

Cuando tienes varios grupos, el menú junto al cuadro elige adónde va cada artículo:

- **Todos los grupos en cada publicación** (predeterminado): cada artículo se publica en todos los grupos.
- **Un grupo al azar para cada publicación**: cada publicación va a un grupo de la lista, elegido al azar.
- **Un grupo al azar para cada archivo**: cada archivo va a un grupo elegido al azar. Esto requiere la opción de **ofuscación de artículos** (en Privacidad).

Usa un grupo de prueba como `alt.binaries.test` mientras aprendes. Para las publicaciones reales, usa los grupos que esperan tu proveedor y la comunidad.
