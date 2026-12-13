<img align="left" width="80" height="80" src="src/resources/icons/ngPost.png" alt="ngPost">

# ngPost Deluxe

[English](README.md) | [Français](README_FR.md) | [Deutsch](README_DE.md) | [Italiano](README_IT.md) | [Español](README_ES.md) | **Nederlands** | [Português](README_PT.md) | [中文](README_ZH.md)

**Een snelle, gratis en moderne Usenet-poster voor Windows, Linux en Docker.**<br/>
Comprimeer, voeg par2 toe, versluier en post je bestanden via een overzichtelijke interface (licht en donker thema) of via de opdrachtregel.

[![Latest release](https://img.shields.io/github/v/release/thenormal/ngPost-Deluxe)](https://github.com/thenormal/ngPost-Deluxe/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/thenormal/ngPost-Deluxe/total)](https://github.com/thenormal/ngPost-Deluxe/releases)
[![Build](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/build-windows.yml/badge.svg?branch=master)](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/build-windows.yml)
[![Tests](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/tests.yml/badge.svg?branch=master)](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/tests.yml)
[![Docker](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/docker.yml/badge.svg)](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/docker.yml)
![Platforms](https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20Docker-lightgrey)
![Languages](https://img.shields.io/badge/interface-8%20languages-informational)
[![Licence: GPL v3](https://img.shields.io/badge/licence-GPL%20v3-blue)](LICENSE)

[![Download](https://img.shields.io/badge/Download-latest%20release-2ea44f?style=for-the-badge)](https://github.com/thenormal/ngPost-Deluxe/releases/latest)

**ngPost Deluxe** is een herziene en opnieuw ontworpen versie van de bekende Usenet-uploader **ngPost**.<br/>
Het is een fork van [mbruel/ngPost](https://github.com/mbruel/ngPost) (v4.16, licentie GPL v3). Alle eer voor het oorspronkelijke programma gaat naar de auteur, Matthieu Bruel.<br/>

### Aan de slag
| Windows-installatieprogramma | Windows draagbaar | Docker / Unraid |
|---|---|---|
| Download `ngPostDeluxe-v…-win64-setup.exe` (of `win32`) van de pagina [Releases](https://github.com/thenormal/ngPost-Deluxe/releases/latest). 7-Zip is inbegrepen. | Pak `ngPostDeluxe-v…-win64.zip` (of `win32`) ergens uit en start `ngPostDeluxe.exe`. De instellingen staan in het `ngPost.conf` naast het programma. | Image `ghcr.io/thenormal/ngpost-deluxe` met een sjabloon voor Unraid. Zie [docker/README.md](docker/README.md). |

> Windows kan "Windows heeft uw pc beschermd" tonen omdat het installatieprogramma niet digitaal is ondertekend: klik op **Meer info** en daarna op **Toch uitvoeren**.

### Snelstart
1. Installeer ngPost Deluxe en start het.
2. Open **Servers**, voeg je Usenet-server toe en druk op **Test connection**.
3. Open **Quick Post** en sleep je bestanden of mappen in het venster. Om voor elk bestand of elke map een aparte release te posten, gebruik je **Auto Posting**. Het profiel **Aanbevolen** is een goed begin (compressie, willekeurige naam en wachtwoord, par2 10 %).
4. Druk op **Post Files**. Het NZB-bestand wordt weggeschreven in de map die je in de instellingen koos, en elke upload staat in **History**.

> Nieuw bij ngPost Deluxe? Probeer **Begeleide post** in de zijbalk: het stelt een paar vragen en bereidt de post voor je voor.

Gebruik je al ngPost? Kopieer je `ngPost.conf` naar `%APPDATA%\ngPost Deluxe` en je servers en instellingen zijn er weer.

### Schermafbeeldingen

| Begeleide post (licht thema) | Quick Post (licht thema) |
|---|---|
| ![Begeleide post (licht thema)](docs/screenshots/guided-post.png) | ![Quick Post (licht thema)](docs/screenshots/quick-post.png) |
| **Auto Posting (licht thema)** | **Geschiedenis** |
| ![Auto Posting (licht thema)](docs/screenshots/auto-posting.png) | ![Geschiedenis](docs/screenshots/history.png) |
| **Statistieken (donker thema)** | **Instellingen (donker thema)** |
| ![Statistieken (donker thema)](docs/screenshots/statistics-dark.png) | ![Instellingen (donker thema)](docs/screenshots/settings-dark.png) |
| **Servers (donker thema)** | **Start (licht thema)** |
| ![Servers (donker thema)](docs/screenshots/servers-dark.png) | ![Start](docs/screenshots/home.png) |
| **NZB-hulpmiddelen (licht thema)** | **Zoeken (licht thema)** |
| ![NZB-hulpmiddelen](docs/screenshots/nzb-tools.png) | ![Zoeken](docs/screenshots/search.png) |

### Wat is er anders in deze fork

**Makkelijk te gebruiken**
-   **Begeleide post**: een assistent in de zijbalk die vraagt wat je wilt doen (één release, elk item, een map scannen, een map bewaken), wat je wilt posten, de opties en waar, en daarna de post voorbereidt met dezelfde controles als Quick Post en Auto Posting. Hij onthoudt je laatste keuzes en kan meerdere posts tegelijk starten
-   **Eén lijst van de posts**: de pagina Posts toont alle posts samen (status, voortgangsbalk, snelheidsgrafiek, grootte, resterende tijd, NZB, wachtwoord en een log per post met filters en zoeken). Elke post heeft een prioriteit, kan worden gepauzeerd en herordend (knoppen, rechtsklik, slepen) en de wachtrij blijft na een herstart bewaard. Quick Post is nu een formulier dat na elke post weer leeg is
-   **Auto Posting, opnieuw ontworpen**: drie duidelijke keuzes (post wat ik kies, scan een map eenmalig, bewaak een map en post wat binnenkomt), voorbeeld van wat gepost wordt met de groottes, de status van het bewaken van de map altijd zichtbaar (map, posts van vandaag, pauzeknop) en de keuze wat er daarna met de bestanden gebeurt: niets (standaard), verplaatsen naar een map "Posted" of verwijderen
-   **Profielen**: een kant-en-klaar profiel "Aanbevolen" (compressie, willekeurige naam en wachtwoord, par2 10 %) en je eigen profielen, opgeslagen via het menu van Quick Post en Auto Posting
-   **Volledige profielen**: een profiel bewaart ook het naamsjabloon (`{name}`, `{date}`, `{time}`, `{n}`), de newsgroups, de servers en de NZB-map. Newsgroups en servers kunnen per post worden gekozen, ook voor bewaakte mappen, en de meest gebruikte newsgroups kunnen als favoriet worden gemarkeerd
-   **Controles voor het posten**: een venster in gewone woorden met een oplossing met één klik (geen server of groep, mappen zonder compressie, rar / 7z of par2 niet gevonden, leeg wachtwoord, NZB-map niet beschrijfbaar...)
-   **Onthoudt je keuzes**: Quick Post en Auto Posting bewaren de laatste opties en het gekozen profiel voor de volgende start, en de knop Posten blijft altijd zichtbaar onder de scrollende pagina
-   **Hulp bij de eerste start**: een balk zegt wat er ontbreekt (server, newsgroup) met een knop naar de juiste pagina; de **Instellingen** zijn nu in vijf categorieën
-   **Newsgroups**: een vak met "chips", suggesties en controles, en een menu om te kiezen waar de posts heen gaan als er meerdere groepen zijn
-   **Nieuwe interface**: zijbalk (Quick Post, Auto Posting, Servers, Instellingen, Geschiedenis), pagina's met kaarten, geavanceerde opties verborgen tot ze nodig zijn, een nieuw pictogram en een leeg scherm dat uitlegt wat te doen. **Licht en donker thema**, of automatisch zoals Windows (sleutel `theme`). Zet de omgevingsvariabele `NGPOST_NO_THEME` om het native uiterlijk terug te krijgen
-   **Nieuwe sectie Servers**: lijst van de servers met een statuslampje en een aan/uit-vakje, detailformulier (wachtwoord op verzoek zichtbaar) en een knop **Verbinding testen** die de aanmelding controleert. Servers wijzigen tijdens het posten kan ngPost niet meer laten crashen

**Geïnformeerd**
-   **Statistieken** (pagina Geschiedenis, schakelaar Lijst / Statistieken): totalen en grafieken voor de gekozen periode (vandaag, 7 dagen, 30 dagen, 12 maanden, alles): geposte data, snelheid, resultaten, drukste dagen en uren, newsgroups, servers, hoe de posts zijn gestart en gebruikte opties, plus ranglijsten. Exporteren als PDF-document, webpagina, CSV-bestand of PNG-afbeeldingen van de grafieken
-   **Pagina Geschiedenis**: elke upload wordt bewaard (`ngPost_history.csv` naast de configuratie, of `POST_HISTORY`) met status, aantal bestanden en duur. De pagina toont ze met zoeken, periodefilter, totalen, verborgen wachtwoorden, kopiëren, exporteren en de map van de NZB. Let op: het bestand bevat de archiefwachtwoorden in leesbare tekst
-   **Meldingen** wanneer de posts klaar zijn of mislukken: systeemmelding, Discord, Telegram of een webhook, één bericht aan het eind of één per post
-   **Meer meldingen**: e-mail, ntfy, Gotify, Pushover en Slack, naast de systeemmelding, Discord, Telegram en webhook (één bericht aan het einde of één per post, nooit de wachtwoorden)
-   **NFO-bestand** naast het NZB-bestand (desgewenst mee gepost met de bestanden, desgewenst met het wachtwoord) en media-informatie met MediaInfo: duur, video, audio en ondertitels
-   **NFO-bestand in zes stijlen** (Scene, Clean, Box, Elegant, Retro en het oude Classic) met een voorbeeld in het programma, een banner van het programma en een optie voor alleen ASCII-tekens
-   **Al gepost?** Een waarschuwing toont de items die al in de geschiedenis staan, met een vakje "Opnieuw posten", in plaats van één vraag per post
-   **Diagnose**: ngPost registreert de duur en snelheid van elke fase (compressie, par2, upload), de fouten en het vastlopen, en de knop **Diagnoserapport** slaat een rapport op om een probleem te analyseren. Wachtwoorden, gebruikersnamen en bestandsnamen worden gemaskeerd, er wordt niets verstuurd

**Betrouwbaar**
-   **Mislukte artikelen**: een artikel dat mislukt wordt opnieuw geprobeerd op een andere server en in een tweede ronde; de knop **Repost missing Articles** post alleen de ontbrekende artikelen en herstelt de NZB; de originele bestanden blijven bewaard als er artikelen mislukt zijn
-   **Wachtrij**: posts die niet klaar zijn worden bewaard en bij de volgende start opnieuw aangeboden (`--resume_queue` op de opdrachtregel)
-   **Bewaakte mappen worden onthouden**: als het programma wordt gesloten terwijl Auto Posting mappen bewaakt, stelt de volgende start voor ze opnieuw te bewaken
-   **Verkeerd wachtwoord**: de post stopt, met een duidelijke melding, als de server het inloggen op alle verbindingen weigert
-   **Duidelijkere problemen**: een waarschuwing als de tijdelijke map wordt gesynchroniseerd (OneDrive en vergelijkbaar), een melding als de bronbestanden traag te lezen zijn en een duidelijke fout met de naam van een bestand of map die vóór de compressie is verplaatst (7-Zip zoekt die niet meer op alle schijven)
-   **Controle**: als de upload klaar is, vraagt ngPost de server naar elk artikel (STAT) en meldt of de post compleet is, ook op een server van een andere provider; ontbrekende artikelen worden vanzelf opnieuw gepost en de NZB wordt aangepast (standaard uit; Instellingen, Posts, of `--verify` op de opdrachtregel). De originele bestanden worden pas na de controle verwijderd of verplaatst
-   **Een post gaat verder waar hij gebleven was**: na een herstart, een crash of verloren verbindingen worden de al voorbereide archieven en par2-bestanden gebruikt en worden alleen de artikelen verstuurd die nog niet op de server staan
-   **Back-upservers**: een server gemarkeerd als "backup" wordt alleen gebruikt als alle andere verbindingen verloren gaan of worden geweigerd, zo gaat de post vanzelf door
-   **Beschikbaarheid van posts**: **Een NZB controleren** (pagina Geschiedenis of `--check`) toont per bestand hoeveel van een post nog op de servers staat; één keer per uur, als er niets wordt gepost, worden de oude posts uit de geschiedenis opnieuw gecontroleerd en krijgt u een melding als er een begint te verdwijnen (standaard uit; `--check_old`). Rechtermuisklik in de Geschiedenis: **Opnieuw posten**, **NFO-bestand opnieuw schrijven**, **Opnieuw controleren**; **Opnieuw controleren** werkt ook op meerdere geselecteerde posts, met één voortgangsvenster en één overzicht. Als de geschiedenis het wachtwoord van een post mist, wordt het uit de NZB gelezen

**Nieuw uiterlijk, Zoeken en NZB** (1.7)
-   **Nieuw uiterlijk**: een pagina **Start** met een gids voor de eerste keer, een zijbalk met markeringen, de snelzoeker **Ctrl+K** (een pagina, een post of een actie), filters op status in de pagina Posts en lichte animaties (uit te zetten)
-   **Zoeken op Usenet**: de pagina **Zoeken** gebruikt je indexers met de Newznab-API (de standaard van Sonarr, Radarr en SABnzbd): alle indexers samen, controle van de beschikbaarheid, geschiedenis en opgeslagen zoekopdrachten met een melding bij nieuwe resultaten
-   **Versturen naar SABnzbd of NZBGet**: vanuit Zoeken en na de post (kopie in een map, versturen naar een adres of een downloadprogramma, met nieuwe pogingen als het mislukt). De Geschiedenis toont **NZB verzonden**
-   **NZB-hulpmiddelen**: de inhoud van een NZB bekijken, titel en wachtwoord wijzigen, samenvoegen, splitsen, dubbele bestanden verwijderen en gedownloade bestanden controleren met een **SFV**-bestand. De NZB die je opent wordt nooit gewijzigd
-   **Voorbeeld voor het posten**: archieven, par2, Articles, tijdelijke ruimte en uploadtijd (`--dry_run` op de opdrachtregel), en een waarschuwing in het logboek als de tijdelijke map te klein kan zijn
-   **SFV-controlebestand** in de post, **NFO-bestand zonder reclame** en meer kant-en-klare profielen (Snel, Maximale bescherming, Verborgen naam, Archieven bewaren)
-   **NZB kopiëren** vanuit de pagina Posts, een NZB die op een willekeurige pagina wordt neergezet opent in de NZB-hulpmiddelen, en een **zoekopdracht naar newsgroups** op je server terwijl je typt

**Snel en onder controle**
-   **ParPar** (een veel snellere par2-generator) wordt meegeleverd voor Windows 64bit (v0.4.6, publiek domein) en automatisch gebruikt als `parpar.exe` in de ngPost-map staat. De 64bit par2cmdline is uit het pakket verwijderd, de 32bit-versie blijft voor Windows 32bit
-   **Snellere compressie op Windows**: de uitvoer van 7-Zip / rar wordt nu gelezen zodra die binnenkomt (een post van 115 MB wachtte eerst 200 s, nu 1 s)
-   **Snelheidslimiet**: een maximale uploadsnelheid in MB/s voor alle verbindingen en alle posts samen (Instellingen, Posts, Upload; `--max_speed` op de opdrachtregel), zodat de rest van uw verbinding bruikbaar blijft. Kan tijdens het posten worden gewijzigd
-   **Veel snellere codering**: de yEnc-codering en de CRC32 gebruiken de snelste instructies van de processor ([rapidyenc](https://github.com/animetosho/rapidyenc), publiek domein): 13 tot 27 keer sneller op één kern en ongeveer 65 % minder processorgebruik tijdens het posten
-   **Snelheidstest van een server** (pagina Servers of `--speed_test`): probeert 1, 2, 4, 8... verbindingen, meet snelheid en reactietijd, adviseert het aantal verbindingen en de artikelgrootte en past ze met één klik toe

**Beveiliging**
-   **Beveiligingsfix**: mogelijke heap-overflow in de yEnc-codeerbuffer (bij bepaalde gegevens kon de uitvoer groter zijn dan de buffer)
-   **Archiefwachtwoord niet meer op de opdrachtregel**: 7-Zip krijgt het via de standaardinvoer en rar via de omgevingsvariabele `RAR`, zodat het niet meer zichtbaar is in de proceslijst

**Pakketten en talen**
-   **Docker-image** van de opdrachtregelversie: ze bewaakt een map en post alles wat erin aankomt, met een sjabloon voor **Unraid** en een handleiding voor gebruik achter een VPN
-   **Windows-installatieprogramma** (64 bit en 32 bit, met **7-Zip inbegrepen**) en draagbare ZIP-pakketten, automatisch gebouwd op GitHub en gepubliceerd in de Releases (`ngPostDeluxe.exe`)
-   **Melding van een nieuwe versie**: één keer per dag vraagt het programma GitHub om de nieuwste versie en toont een knop "Versie X beschikbaar" in de zijbalk (er wordt niets gedownload; uit te zetten in de Instellingen)
-   **Help in 8 talen**, een knop **Feedback** in het Over-venster (opent een nieuw, al ingevuld GitHub-issue) en de meldingen in het diagnoserapport

**Instellingen en hulpmiddelen**
-   **Instellingen exporteren en importeren**: neem instellingen, profielen, meldingen en servers mee naar een andere computer (Instellingen, Geschiedenis en wachtrij; `--export_settings` en `--import_settings`). Wachtwoorden, tokens en mappen van de computer staan nooit in het bestand
-   **NZB_POST_CMD**: de plaatshouders mogen spaties bevatten (een pad zoals `C:\Mijn mappen\bestand.nzb` blijft ÉÉN argument) en het commando wordt op de achtergrond gestart (ngPost wacht er niet meer op, dus de exitcode wordt niet meer gelogd)
-   **RAR_EXTRA en PAR2_ARGS**: worden verwerkt met respect voor dubbele aanhalingstekens. 7-Zip wordt herkend aan de programmanaam en niet aan het hele pad
-   **Automatisch opslaan**: elke wijziging van de instellingen wordt automatisch opgeslagen (het vorige bestand blijft bewaard als `ngPost.conf.bak`)

De Windows-installatieprogramma's, de draagbare pakketten en de Docker-image staan bij [Releases](https://github.com/thenormal/ngPost-Deluxe/releases/latest). Op andere systemen bouw je het vanaf de broncode (zie hieronder).<br/>

De volledige lijst met wijzigingen per versie staat in de [release-notes](https://github.com/thenormal/ngPost-Deluxe/releases) en in de [roadmap](ROADMAP.md).

### Belangrijkste functies
-   **Usenet-poster voor de opdrachtregel en met een mooie GUI** voor binaire bestanden, ontwikkeld in **C++11/Qt5**
-   hij is ontworpen om **zo snel mogelijk** te zijn en ALLE belangrijke functies te bieden **om gegevens eenvoudig en veilig te posten**.
-   hij kan **comprimeren** (met je externe rar-programma) en vóór het posten **de par2-bestanden genereren**!
-   hij heeft een **wachtrij** om meerdere posts voor te bereiden (vooral in de GUI met tabbladen).
-   hij **pakt de volgende post in terwijl de huidige wordt geüpload** (compressie + par2-generatie)
-   hij kan posts **automatiseren** door **mappen te scannen** en elk bestand/elke map afzonderlijk te posten nadat ze zijn gecomprimeerd (eventueel met willekeurige archiefnaam en wachtwoord) en de par2 is gegenereerd!
-   hij kan **mappen bewaken en elk nieuw bestand/elke nieuwe map** afzonderlijk posten nadat ze zijn gecomprimeerd.
-   hij kan **bestanden/mappen automatisch verwijderen na het posten** (alleen bij bewaking in de GUI en met --auto en --monitor samen in de opdrachtregel)
-   hij kan na elke post **een COMMANDO of script uitvoeren** (zie NZB_POST_CMD in het configuratiebestand)
-   hij kan **de computer uitschakelen** als alle posts klaar zijn
-   **profielen** met opties, **NFO-bestand** met de media-informatie (MediaInfo), **controles voor het posten**, een waarschuwing voor wat al in de geschiedenis staat en **meldingen** (systeem, Discord, Telegram, webhook)
-   assistent **Begeleide post** en **Statistieken** van je uploads (grafieken, export als PDF, webpagina, CSV of PNG)
-   hij is **vertaald in het Chinees, Nederlands, Engels, Frans, Duits, Italiaans, Portugees en Spaans**.

### In deze fork gewijzigde configuratiesleutelwoorden
Het configuratiebestand werkt zoals in het oorspronkelijke project (standaard: **~/.ngPost** op Linux en Mac, **ngPost.conf** in de installatiemap op Windows). Hier staan alleen de sleutelwoorden waarvan het gedrag is veranderd:

- **NZB_POST_CMD**: commando dat na elke post wordt uitgevoerd. De plaatshouders mogen spaties bevatten en het commando draait op de achtergrond (de exitcode wordt niet gelogd)
- **RAR_EXTRA**: om het rar-commando aan te passen (je hoeft de 'a', '-idp' of '-r' niet op te geven). Niet nodig voor 7-zip, behalve als je het compressieniveau wilt wijzigen.
- **PAR2_PATH**: om de par2-generator te wijzigen en [Parpar](https://github.com/animetosho/ParPar) of [Multipar](http://hp.vector.co.jp/authors/VA021385/) te kunnen gebruiken. (par2cmdline is de standaard meegeleverde generator, ParPar wordt op Windows 64bit automatisch gebruikt als `parpar.exe` in de ngPost-map staat)
- **PAR2_ARGS**: om het par2-commando aan te passen, vooral als je een ander programma kiest dan de standaard par2cmdline
- **theme**: thema van de interface, `AUTO` (zoals Windows), `LIGHT` of `DARK`
- **history**: `ON` (standaard) of `OFF`, geschiedenis van de uploads op de pagina Geschiedenis. Zonder **POST_HISTORY** is het bestand `ngPost_history.csv` naast de configuratie. Aan het einde van elke regel komen nieuwe kolommen: status, aantal bestanden, duur en NZB-bestand; vanaf v1.4 ook de servers, de opties, hoe de post is gestart en de exacte grootte
- **move_posted**: map waarheen Auto Posting elk bestand of elke map verplaatst na het posten (naast elk item wordt een map met een naam als `Posted` gemaakt, een volledig pad wordt ongewijzigd gebruikt); ook `--move_posted`
- **warn_duplicates**: `ON` (standaard) of `OFF`, waarschuwt (GUI) of slaat over (opdrachtregel) wat al in de geschiedenis staat; `--allow_repost` post het toch
- **limit_speed** (`ON` / `OFF`) en **max_speed** (MB/s): maximale uploadsnelheid voor alle verbindingen samen, ook `--max_speed`; `max_speed` alleen schakelt de limiet in (handig met Docker)
- **gen_nfo**, **nfo_in_post**, **nfo_password**, **nfo_media** (`ON` / `OFF`), **mediainfo_path** en **nfo_text**: NFO-bestand naast het NZB-bestand, mee gepost met de bestanden, met het wachtwoord, met de MediaInfo-informatie; pad van MediaInfo; vrije tekst aan het eind
- **profile**: de in de GUI opgeslagen profielen met opties, één regel per profiel (beheer ze liever via het menu van Quick Post en Auto Posting dan met de hand)
- **quick_options**, **auto_options**, **quick_profile** en **auto_profile**: de opties en het profiel van Quick Post en Auto Posting bij het afsluiten van het programma, door het programma zelf geschreven (niet nodig om te bewerken)
- **check_updates**: `ON` (standaard) of `OFF`, één keer per dag zoekt de interface op GitHub naar een nieuwe versie (de opdrachtregel en Docker doen dat nooit)
- **notify_discord**, **notify_telegram_token**, **notify_telegram_chat**, **notify_webhook** en **notify_when** (`all_done` of `each`): meldingen wanneer de posts klaar zijn. Behandel de adressen en het token als wachtwoorden

### Compileren
#### Linux
Afhankelijkheden (Ubuntu / Debian):
```
sudo apt install build-essential qtbase5-dev qt5-qmake libssl-dev
```
Bouw de grafische versie, of alleen de opdrachtregelversie (de grafische Qt-bibliotheken zijn dan niet nodig):
```
# GUI
cd src && qmake ngPost.pro && make -j$(nproc)

# command line only, in its own folder
mkdir build-cmd && cd build-cmd && qmake ../src/ngPost_cmd.pro && make -j$(nproc)
```
Het uitvoerbare bestand **ngPost** staat daarna in de map waar je hebt gebouwd: kopieer het naar een map in je PATH.

#### Windows
Installeer [Qt 5.15](https://www.qt.io/download) met MinGW en open `src/ngPost.pro` in Qt Creator, of vanaf een Qt-opdrachtprompt: `mkdir build && cd build && qmake ../src/ngPost.pro CONFIG+=release && mingw32-make`. Het programma heet `ngPostDeluxe.exe`. Het installatieprogramma wordt gemaakt met [Inno Setup](https://jrsoftware.org/isinfo.php) (`installer/ngPostDeluxe.iss`); alle stappen van de officiële pakketten staan in `.github/workflows/build-windows.yml`.

#### Docker
Opdrachtregelversie in een container (zie [docker/README.md](docker/README.md)):
```
docker build -t ngpost-deluxe .
```

#### Andere systemen
Omdat het in C++/Qt is geschreven, kun je het op elk systeem bouwen en draaien (macOS, Android...): het makkelijkst is [Qt installeren](https://www.qt.io/download) en `src/ngPost.pro` in Qt Creator laden.

### Volledige documentatie
De opdrachtregelopties, de volledige lijst van configuratiesleutelwoorden en de installatiehandleidingen zijn die van het oorspronkelijke project: zie de [README van ngPost](https://github.com/mbruel/ngPost#readme). De installatiehandleidingen daar verwijzen naar de originele binaire bestanden, niet naar deze fork.

### FAQ

**Windows meldt "Windows heeft uw pc beschermd". Is het veilig?**<br/>
Het installatieprogramma is niet digitaal ondertekend (een handtekening kost geld), daarom waarschuwt SmartScreen voor elk onbekend programma. Klik op **Meer informatie** en dan op **Toch uitvoeren**. Het programma is open source en de pakketten worden automatisch uit deze repository gebouwd.

**Waar staan mijn instellingen en mijn geschiedenis?**<br/>
Met het installatieprogramma: in `%APPDATA%\ngPost Deluxe` (`ngPost.conf` en `ngPost_history.csv`). Met de draagbare versie: `ngPost.conf` naast het programma. Staat er een `ngPost.conf` naast `ngPostDeluxe.exe`, dan wordt die gebruikt in plaats van die in `%APPDATA%`. De geschiedenis kun je verplaatsen met `POST_HISTORY`.

**Hoe behoud ik de instellingen van het originele ngPost?**<br/>
Sluit ngPost Deluxe, kopieer je oude `ngPost.conf` naar `%APPDATA%\ngPost Deluxe` en verwijder, als er een regel `PAR2_PATH` in staat die naar een oude map wijst, die regel (het programma gebruikt dan zijn eigen ParPar). Je oude `ngPost_history.csv` wordt ook gelezen: kopieer het naast de configuratie, of behoud het pad in `POST_HISTORY`.

**Iets werkt niet (compressie, par2, upload…). Wat kan ik doen?**<br/>
Druk in het logboek op **Diagnostic report** en voeg het bestand toe aan een [issue](https://github.com/thenormal/ngPost-Deluxe/issues). Wachtwoorden, gebruikersnamen en bestandsnamen worden gemaskeerd en er wordt niets verzonden.

**Moet ik 7-Zip of rar installeren?**<br/>
Nee: 7-Zip zit in het installatieprogramma en in het draagbare pakket. In de instellingen kun je nog steeds een andere 7-Zip of WinRAR kiezen.

**Is de geschiedenis privé?**<br/>
Ze bevat de wachtwoorden van de archieven in leesbare tekst: houd `ngPost_history.csv` en `ngPost.conf` (met je serverlogin) privé en voeg ze niet toe aan een openbaar issue.

### Licentie
[**ngPost**](https://github.com/mbruel/ngPost) wordt uitgebracht onder de **GPL v3**-licentie (zie [LICENSE](LICENSE)). Copyright (C) 2020 Matthieu Bruel. ngPost Deluxe is een fork die door [thenormal](https://github.com/thenormal) wordt onderhouden.

### Vragen / Problemen / Verzoeken
- voor vragen over deze fork kun je contact opnemen met de beheerder op GitHub: [thenormal](https://github.com/thenormal)
- voor het originele programma kun je terecht bij het [oorspronkelijke project](https://github.com/mbruel/ngPost) en de auteur Matthieu Bruel

### Ondersteunde talen
Op dit moment is ngPost vertaald in het Chinees, Nederlands, Engels, Frans, Duits, Italiaans, Portugees en Spaans (de Italiaanse vertaling is in deze fork toegevoegd).<br/>
Als je ngPost in jouw taal wilt vertalen, is dat eenvoudig (daarvoor is er een handige GUI: QtLinguist). De vertaalbestanden staan in de map **src/lang**.

### Dankwoord
- Matthieu Bruel (mbruel) voor het maken van ngPost en het publiceren onder GPL v3
- Uukrull voor zijn intensieve tests en feedback en voor het bouwen van alle MacOS-pakketten.
- awsms voor zijn tests op een echte server met een verbinding van 10 Gb/s, die hebben geholpen om de uploadsnelheid van ngPost en de multithreading-ondersteuning te verbeteren
- animetosho voor de ontwikkeling van ParPar, de snelste par2-generator ooit!
- demanuel voor de ontwikkeling van NewsUP, dat mijn eerste poster was
- noobcoder1983, tensai en daarna yuppie voor de Duitse vertaling
- tiriclote voor de Spaanse vertaling
- hunesco voor de Portugese vertaling
- Peng voor de Chinese vertaling
- alle gebruikers van ngPost ;)

### Steun deze fork
ngPost Deluxe is gratis. Als je er iets aan hebt, kun je de ontwikkeling steunen op Ko-fi:<br/>
[![Ko-fi](https://img.shields.io/badge/Ko--fi-support%20ngPost%20Deluxe-FF5E5B?logo=ko-fi&logoColor=white)](https://ko-fi.com/thenormal)

### Steun de oorspronkelijke auteur
ngPost is gemaakt door Matthieu Bruel. Als je de app gebruikt en wilt bijdragen aan de inspanning, doe dat dan via het [oorspronkelijke project](https://github.com/mbruel/ngPost).
