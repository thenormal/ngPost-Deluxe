# NZB-bestanden

Een NZB-bestand somt de artikelen van een post op. Iedereen die het heeft kan de post van Usenet downloaden.

## Waar het wordt opgeslagen

De map wordt ingesteld bij **Instellingen**, categorie **NZB-bestanden**. Het bestand krijgt de naam van de post (het eerste bestand of de eerste map).

## Gebruik

- Deel het samen met het wachtwoord van het archief, als u er een hebt ingesteld.
- Een downloadprogramma (een newsreader) opent het en downloadt de bestanden.
- Met versluiering is de NZB de **enige** manier om uw post te vinden: bewaar een kopie.

## Na de post

In **Instellingen**, categorie **NZB-bestanden**, kaart **Na de post**, kan de NZB ook naar andere bestemmingen gaan, zodra de post **compleet** is (na de controle, als die aan staat). Het NZB-bestand blijft altijd in de map van de NZB-bestanden.

- **Kopiëren naar de map**: bijvoorbeeld de bewaakte map van SABnzbd of NZBGet.
- **Verzenden naar het adres**: HTTP of HTTPS (het bestand wordt in een formulier verstuurd, veld `file`) of FTP (het wordt in de map van het adres gezet).
- **Verzenden naar**: een downloadprogramma van de pagina **Servers** (SABnzbd of NZBGet), met zijn **Categorie** (leeg: die van het programma).

De NZB van een post met ontbrekende Articles wordt **niet** verzonden: hij wordt verzonden zodra ze opnieuw zijn gepost. Een mislukte verzending wordt na 30 seconden, 2 minuten en 10 minuten opnieuw geprobeerd, daarna krijgt u een melding (*post heeft fouten*). Op de opdrachtregel gelden dezelfde instellingen en wacht het programma op de verzendingen voordat het afsluit (`--nzb_upload_url` en `--nzb_post_cmd` volgen dezelfde regel).

## Een NZB controleren

Op de opdrachtregel controleert `--check` of de artikelen van een NZB nog beschikbaar zijn op de server.

Klik in de **Geschiedenis** met de rechtermuisknop op een post en kies **Opnieuw controleren**: dezelfde controle, met de servers die zijn aangevinkt met **gebruiken om te controleren** (of de ingeschakelde servers); het resultaat komt in de kolom **Gecontroleerd**. Met meerdere posts geselecteerd (Shift of Ctrl): klik met de rechtermuisknop op een ervan: **Opnieuw controleren** controleert ze een voor een, met één venster (*Post 3 van 20*, met **Stop**) en één samenvatting aan het eind; het resultaat van elke post komt in zijn kolom **Gecontroleerd**. Er wordt niet gewacht voordat de server wordt gevraagd: laat nieuwe posts zich eerst over de servers verspreiden.

Op de pagina **Geschiedenis** opent de knop **Een NZB controleren...** (of een NZB-bestand dat op de pagina wordt neergezet) een venster dat elke NZB controleert, van u of niet: hoeveel artikelen er nog zijn, bestand voor bestand. **Snelle controle** vraagt alleen naar 200 artikelen verspreid over de post: veel sneller, het percentage is dan een schatting.

## Geschiedenis

De pagina **Geschiedenis** somt uw eerdere uploads op (datum, naam, grootte, snelheid, archief, wachtwoord, groepen). U kunt de geschiedenis uitzetten in de Instellingen. Het wachtwoord wordt in leesbare tekst opgeslagen. **Wachtwoorden tonen** toont ze in de kolom **Wachtwoord**; een post zonder wachtwoord toont daar *-*. Dubbelklik op een wachtwoord om het te kopiëren. Voor posts zonder archief die vóór 1.7.3 zijn gemaakt (hun regel heeft geen wachtwoord) wordt het wachtwoord uit de NZB van de post gelezen, als het bestand er nog is.

De weergave **Statistieken** van deze pagina (de schakelaar naast **Lijst**) maakt van de geschiedenis totalen en grafieken: zie [Statistieken](09b-statistics.md).

De kolom **NZB verzonden** toont wat er na de post is gebeurd: *OK* (elke bestemming heeft de NZB ontvangen), *failed* (een verzending is mislukt, ook na de laatste poging), *not sent* (de post was niet compleet) of *-* (niets te verzenden, of een oudere post). Klik met de rechtermuisknop op een post en kies **NZB opnieuw verzenden** om het bestand van die regel naar de in de Instellingen gekozen bestemmingen te sturen (niet beschikbaar als het bestand niet meer bestaat of er geen bestemming is gekozen).

De kolom **Gecontroleerd** toont het resultaat van de [controle](07-failed-articles.md) van elke post: OK, het aantal ontbrekende artikelen, of niet gecontroleerd (*-* voor een post die niet is gecontroleerd). Klik met de rechtermuisknop op een post voor meer acties: het wachtwoord, de naam of de archiefnaam kopiëren, de NZB-map openen, **Opnieuw posten** (de bestanden gaan naar Quick Post, klaar om te posten), **NFO-bestand opnieuw schrijven** (naast de NZB, met de nu gekozen stijl) en **Opnieuw controleren**. Posts van vóór versie 1.6 onthouden hun bestanden niet: Opnieuw posten en NFO-bestand opnieuw schrijven zijn voor hen niet beschikbaar.

### Posts die al in de geschiedenis staan

Voordat een post start, zoekt ngPost in de geschiedenis naar een geslaagde post met dezelfde NZB-naam en dezelfde totale grootte van de bestanden. In **Quick Post** vraagt een venster of u hem opnieuw wilt posten (**Toch posten** of **Annuleren**). In **Auto Posting** en op de opdrachtregel wordt de post overgeslagen en vermeldt een regel in het logboek dat. Om hem toch opnieuw te posten, gebruikt u de optie `--allow_repost` of zet u de waarschuwing uit bij **Instellingen**, categorie **Geschiedenis en wachtrij** (kaart Geschiedenis van de uploads). De controle vereist dat de geschiedenis aan staat en kijkt alleen naar de naam en de grootte: een hernoemde map wordt niet herkend.

## Beschikbaarheid van de oude posts

Zet in **Instellingen**, categorie **Geschiedenis en wachtrij**, kaart **Beschikbaarheid van de oude posts**, **Af en toe controleren of de oude posts nog op de servers staan** aan. Eén keer per uur, als er niets wordt gepost, controleert ngPost opnieuw tot 10 posts van de Geschiedenis die sinds 7 dagen (aanpasbaar) niet gecontroleerd zijn, met een steekproef van 200 artikelen per post (0: alle), met de servers die zijn aangevinkt met **gebruiken om te controleren** (anders de ingeschakelde servers). Het resultaat komt in de kolommen **Gecontroleerd** en **Laatste controle** van de Geschiedenis. Een post die begint te verdwijnen, of meer artikelen verliest, wordt in het log geschreven en gemeld als de meldingen van fouten aan staan. De controle stopt zodra er een post begint. **Nu controleren** controleert meteen alle posts van de Geschiedenis.

Het werkt zolang het venster open is, of met gevolgde mappen (Docker). Op de opdrachtregel controleert `--check_old` één keer de posts die aan de beurt zijn en sluit dan af (voor een geplande taak).

## NFO-bestand

Een NFO is een klein tekstbestand dat de post beschrijft: de naam, de datum, de bestanden met hun grootte, hoe hij is voorbereid (archief en par2) en een tekst van uzelf. Schakel het in bij de kaart **NFO-bestand** van Quick Post of Auto Posting (het is dezelfde kaart: de instellingen worden gedeeld).

- **Een NFO-bestand naast de nzb schrijven**: `naam.nfo` wordt opgeslagen in dezelfde map als `naam.nzb`.
- **Het NFO-bestand ook met de bestanden posten**: het wordt met de post geüpload en verschijnt in de NZB.
- **Media-informatie opnemen (MediaInfo)**: standaard aan. Voor video- en audiobestanden somt de NFO de duur op, de video (formaat, afmetingen, framesnelheid, HDR), de audiosporen (taal, formaat, kanalen, bitsnelheid) en de ondertitels. Hoogstens 20 bestanden worden beschreven (de andere worden geteld) en het lezen stopt na 20 seconden. Het gebruikt het gratis programma MediaInfo: het zit in het Windows-installatieprogramma en de Docker-image; installeer in Linux en macOS het pakket `mediainfo`, of kies het programma in de Instellingen. Zonder MediaInfo heeft de NFO gewoon geen mediasectie.
- **Het wachtwoord van het archief schrijven**: standaard uit. In een geposte NFO kan het wachtwoord worden gelezen door iedereen die de post downloadt.
- **Stijl** (knop **Voorbeeld...**): het uiterlijk van het bestand. **Scene** (standaard) heeft een grote banner en versierde secties, **Clean** is eenvoudig en modern, **Box** zet alles in een kader, **Elegant** is gecentreerd, **Retro** gebruikt gearceerde balken en **Classic** is het eenvoudige formaat van oudere versies. Het voorbeeld toont een voorbeeldpost en volgt je keuzes. Als de symbolen in het programma waarmee je de NFO opent er verkeerd uitzien, vink dan **Alleen ASCII-tekens** aan. Op de opdrachtregel: `--nfo_style naam` en `--nfo_ascii`. **De banner met de naam van het programma tonen** en **De naam van het programma tonen** zetten, afzonderlijk, de grote titel bovenaan en de naam van het programma (de regel aan het einde en de regel *Posted with*) uit. Beide staan standaard aan; met beide uit noemt de NFO het programma niet. Op de opdrachtregel: `--no_nfo_banner` en `--no_nfo_credit`.
- **Tekst die aan het eind wordt toegevoegd**: notities, links, alles wat u wilt zeggen. Dezelfde tekst wordt voor alle posts gebruikt.

Als de namen van de bestanden verborgen zijn (versluiering van de artikelen of van de bestandsnamen), bevat de geposte NFO geen bestandsnamen of media-informatie, en krijgt het bestand zelf een willekeurige naam. Gebruik op de opdrachtregel `--gen_nfo`, `--nfo_in_post`, `--nfo_password` en `--nfo_text file.txt`, plus `--no_nfo_media` en `--mediainfo_path pad`.

## SFV-controlebestand

Een SFV-bestand is een kleine lijst met de CRC32 van elk bestand van de post. Wie de post downloadt, kan het gebruiken, met een programma als QuickSFV, cksfv of de controle van zijn downloader, om te zien of elk bestand precies het geposte bestand is. Het controleert alleen: om te herstellen heb je de par2-bestanden nodig.

Schakel het in bij **Instellingen > NZB-bestanden**: **Een SFV-controlebestand aan de post toevoegen** (standaard uit).

- Het bestand heeft de naam van de post (`naam.sfv`). Het bevat de geposte bestanden (de archieven als je comprimeert), maar niet de par2-bestanden en niet de NFO.
- Het wordt samen met de bestanden gepost, dus het staat in de NZB, en een kopie wordt naast de NZB opgeslagen.
- Als de bestandsnamen verborgen zijn (obfuscatie), wordt het **niet** gepost, omdat het ze zou tonen: alleen de kopie naast de NZB wordt geschreven, met de echte namen.
- De CRC32 worden berekend vóór het uploaden, nadat de archieven en par2-bestanden zijn gemaakt. Daarbij worden de bestanden nog een keer gelezen, dus bij een heel grote post begint het uploaden na een korte wachttijd (het venster blijft bruikbaar en **Stoppen** werkt).

Gebruik op de opdrachtregel `--gen_sfv`.
