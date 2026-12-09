# NZB-hulpmiddelen

De pagina **NZB-hulpmiddelen** werkt met NZB-bestanden: bekijken wat erin zit, titel en wachtwoord wijzigen, samenvoegen, splitsen en dubbele bestanden verwijderen.

Kies de NZB-bestanden met **NZB-bestanden toevoegen...** of sleep ze naar de pagina. De NZB die u opent wordt **nooit gewijzigd**: elk resultaat is een **nieuw bestand naast het origineel**, en een bestaand bestand wordt nooit overschreven (er komt een getal achter de naam). Een NZB-bestand dat op een andere pagina van het programma wordt neergezet (niet op Quick Post, Guided Post en Geschiedenis, die het zelf gebruiken), of met ngPost wordt geopend (dubbelklik, **Openen met**), opent ook hier.

## Inhoud

De bestanden van de NZB met hun grootte en het aantal Articles; boven de tabel staan de titel, het wachtwoord en de nieuwsgroepen.

## Titel en wachtwoord

De titel en het wachtwoord staan in de kop van de NZB. Wijzig ze, of laat een veld leeg om het te verwijderen, en druk op **Opslaan als nieuwe NZB**: het bestand is `naam_edited.nzb`.

## Samenvoegen

**De NZB-bestanden van de lijst samenvoegen** zet alle NZB-bestanden van de lijst in één: `naam_merged.nzb`. De titel en het wachtwoord zijn die van de eerste. **Dubbele bestanden verwijderen** (standaard aan) houdt van identieke bestanden maar één over.

## Splitsen

**De geselecteerde NZB splitsen** knipt hem in meerdere NZB-bestanden: `naam_part1.nzb`, `naam_part2.nzb`... Kies een maximaal aantal bestanden per deel, een maximale grootte, of allebei: een deel wordt gesloten zodra een grens is bereikt. Een bestand wordt nooit doorgeknipt. Het venster zegt hoeveel NZB-bestanden u krijgt, en de titel van elk deel krijgt *(part 1/3)*.

## Dubbele bestanden

**Zoeken** zoekt in de geselecteerde NZB naar bestanden die dubbel zijn: dezelfde naam en dezelfde Articles. Met **Ook bestanden met dezelfde naam en grootte maar andere Articles** vindt het ook een bestand dat opnieuw is geplaatst. Het eerste bestand van elke groep blijft; vink aan wat u wilt verwijderen en druk op **Opslaan zonder de aangevinkte bestanden**: `naam_nodup.nzb`.

## Controleren

**Controleren** controleert de bestanden die je hebt gedownload met het SFV-bestand van de post (zie [NZB-bestanden](09-nzb-files.md)). Kies het SFV-bestand met **SFV kiezen...** of sleep het naar de pagina, controleer de map met de gedownloade bestanden (standaard de map van het SFV-bestand, te wijzigen met **Map kiezen...**) en klik op **Bestanden controleren**.

De CRC32 van elk bestand wordt berekend en vergeleken met het SFV-bestand. De tabel toont voor elk bestand **OK**, **Afwijkend** (het bestand is beschadigd of onvolledig: houd de muis erboven om de verwachte en de gevonden CRC32 te zien) of **Ontbreekt**. Aan het eind zegt een regel hoeveel bestanden goed zijn. **Stoppen** beëindigt de controle. Er wordt niets gewijzigd; om een afwijkend bestand te herstellen heb je de par2-bestanden nodig. Een bestandsnaam in het SFV-bestand die de map probeert te verlaten, wordt nooit gelezen.

## Goed om te weten

- Na elke wijziging worden de nummers in de onderwerpen (`[1/10]`, `[2/10]`...) opnieuw geschreven, zodat SABnzbd en NZBGet het juiste aantal tonen.
- Om te controleren of de Articles van een NZB nog op de server staan, zie [NZB-bestanden](09-nzb-files.md).
