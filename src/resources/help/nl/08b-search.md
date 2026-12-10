# Zoeken

De pagina **Zoeken** vindt posts die anderen op Usenet hebben geplaatst en maakt hun NZB-bestand klaar. ngPost zoekt en bereidt alleen de NZB voor: hij **downloadt niet**. Het downloaden doet uw downloadprogramma (SABnzbd of NZBGet).

## Wat u nodig hebt

- Een account bij een **indexer** met de **Newznab-API** (de standaard die ook Sonarr, Radarr en SABnzbd gebruiken). Het adres en uw **API-sleutel** staan in uw profiel bij de indexer.
- Om de NZB-bestanden te verzenden: SABnzbd of NZBGet, op deze computer, op een NAS of op een server.

Beide stelt u in op de pagina **Servers**: de kaart **Indexers (pagina Zoeken)** en de kaart **Downloadprogramma's (pagina Zoeken)**. Vul het adres in (en de API-sleutel, of gebruikersnaam en wachtwoord) en druk op **Verbinding testen**. Begint een adres met `http://` en staat het niet in uw lokale netwerk, dan reist de sleutel of het wachtwoord onversleuteld: gebruik `https://` als dat kan.

Zolang er geen indexer is, toont de pagina Zoeken een knop **Een indexer toevoegen**.

## Zoeken

1. Schrijf een deel van de naam, of kies alleen een **Categorie**.
2. Kies **Alle indexers** of één indexer en druk op **Zoeken**. Bij meerdere indexers worden de resultaten samengevoegd en komt dezelfde post maar één keer voor.
3. De tabel is op elke kolom te sorteren. **Meer resultaten** vraagt de volgende op.

Het aantal verzoeken dat vandaag nog over is (bij de laatste zoekopdracht) wordt getoond als de indexer het meldt: gratis accounts hebben er weinig.

### Filters

De knop **Filters** bevat de grootte (**Grootte vanaf**, tot), de **Leeftijd tot** in dagen, de **Nieuwsgroep** en het aantal **Bestanden minstens**. Ze worden met de volgende zoekopdracht meegestuurd (een indexer die ze kent geeft minder resultaten) en verbergen meteen de resultaten die niet passen. Een post wordt niet verborgen om een gegeven dat zijn indexer niet levert. **Filters wissen** haalt ze weg.

## Na het vinden van een post

Selecteer een of meer posts en kies dan:

- **Verzenden naar SABnzbd / NZBGet**: ngPost verstuurt het NZB-bestand zelf, zodat de API-sleutel van de indexer in ngPost blijft. Het downloadprogramma downloadt de posts.
- **Inhoud bekijken**: slaat het NZB-bestand op en opent het op de pagina [NZB-hulpmiddelen](09c-nzb-tools.md), om bestanden, groottes en wachtwoord te zien vóór het downloaden.
- **NZB opslaan**: de bestanden worden opgeslagen in de getoonde map (**Wijzigen...** om een andere te kiezen). Met **Openen na het opslaan** openen ze met het programma van uw computer voor `.nzb`-bestanden.
- **Beschikbaarheid controleren...**: vóór het downloaden wordt aan uw servers (pagina Servers) gevraagd of de Articles er nog zijn. De indexer telt dit als een download.

## Opgeslagen zoekopdrachten

**Deze zoekopdracht opslaan** bewaart de tekst, de indexer, de categorie en de filters. Een opgeslagen zoekopdracht wordt om de paar uur opnieuw gecontroleerd **zolang het programma openstaat** (standaard elke 6 uur, van 1 tot 24: **Opgeslagen zoekopdrachten controleren elke**). Elke controle kost **één verzoek per indexer**. Verschijnen er nieuwe posts, dan krijgt u een melding en een getal naast Zoeken in de linkerbalk; de nieuwe posts staan vet („Nieuw sinds de vorige keer”). Er wordt niets vanzelf gedownload of verzonden: dat is het werk van Sonarr en Radarr.

Open, **Nu controleren**, hernoem of verwijder een opgeslagen zoekopdracht via de lijst **Opgeslagen zoekopdrachten**.

## Geschiedenis van de zoekopdrachten

De laatste 50 zoekopdrachten worden tijdens het typen voorgesteld. In **Instellingen** kunt u dit uitzetten en de lijst wissen. Ze staan in een eigen bestand (`ngPost_search_history.json`) dat nooit met de instellingen wordt geëxporteerd.

Zie ook [NZB-bestanden](09-nzb-files.md) en [NZB-hulpmiddelen](09c-nzb-tools.md).
