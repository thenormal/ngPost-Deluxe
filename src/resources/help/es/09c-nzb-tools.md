# Herramientas NZB

La página **Herramientas NZB** trabaja con archivos NZB: ver lo que contienen, cambiar el título y la contraseña, unirlos, dividirlos y quitar los archivos duplicados.

Elija los archivos NZB con **Añadir archivos NZB...** o arrástrelos a la página. El NZB que abre **nunca se modifica**: cada resultado es un **archivo nuevo junto al original**, y un archivo existente nunca se sobrescribe (se añade un número al nombre).

## Contenido

Los archivos del NZB con su tamaño y el número de Articles; encima de la tabla están el título, la contraseña y los grupos de noticias.

## Título y contraseña

El título y la contraseña están escritos en la cabecera del NZB. Cámbielos, o deje un campo vacío para quitarlo, y pulse **Guardar como NZB nuevo**: el archivo es `nombre_edited.nzb`.

## Unir

**Unir los archivos NZB de la lista** junta todos los archivos NZB de la lista en uno: `nombre_merged.nzb`. El título y la contraseña son los del primero. **Quitar los archivos duplicados** (activado por defecto) deja un solo archivo de los idénticos.

## Dividir

**Dividir el NZB seleccionado** lo corta en varios archivos NZB: `nombre_part1.nzb`, `nombre_part2.nzb`... Elija un número máximo de archivos por parte, un tamaño máximo, o ambos: una parte se cierra en cuanto se alcanza un límite. Un archivo nunca se corta. La ventana indica cuántos archivos NZB obtendrá, y el título de cada parte recibe *(part 1/3)*.

## Archivos duplicados

**Buscar** busca en el NZB seleccionado los archivos que están duplicados: mismo nombre y mismos Articles. Con **También los archivos con el mismo nombre y tamaño pero otros Articles** encuentra además un archivo que se publicó de nuevo. El primer archivo de cada grupo se conserva; marque los que quiere quitar y pulse **Guardar sin los archivos marcados**: `nombre_nodup.nzb`.

## Conviene saber

- Después de cada cambio se reescriben los números de los asuntos (`[1/10]`, `[2/10]`...), así SABnzbd y NZBGet muestran la cuenta correcta.
- Para comprobar que los Articles de un NZB siguen en el servidor, véase [Archivos NZB](09-nzb-files.md).
