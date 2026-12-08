# Nieuwsgroepen

Nieuwsgroepen zijn de plaatsen op Usenet waar uw artikelen worden gepost. Ze worden ingesteld bij **Instellingen**, categorie **Posts**, kaart **Nieuwsgroepen**.

## Het groepenvak

Elke nieuwsgroep is een klein "chipje":

- Typ een naam en druk op **Enter**, **Tab**, komma of spatie om die toe te voegen.
- Tijdens het typen wordt een korte lijst met veelgebruikte groepen voorgesteld.
- Klik op de **×** van een chipje, of druk op **Backspace** in het lege vak, om het te verwijderen.
- Een ongeldige naam (bijvoorbeeld zonder punt) wordt rood getoond.

Een geldige naam bestaat uit kleine letters, cijfers, `+`, `_` of `-`, gescheiden door punten, bijvoorbeeld `alt.binaries.test`.

## Zoeken op de server

Terwijl u in een groepenvak typt, vraagt ngPost na minstens 3 letters en een korte pauze uw **eerste actieve server** (geen reserveserver) alleen om de groepen die uw tekst bevatten (`LIST ACTIVE *tekst*`). De hele lijst van de server wordt nooit gedownload. De gevonden groepen (maximaal 50) worden aan de suggesties toegevoegd, naast de favorieten en de gebruikelijke groepen. Alleen de letters en tekens van een groepsnaam gaan naar de server.

Staat de server het commando niet toe, dan zegt een melding dat één keer en wordt die server niet meer gevraagd tot het programma opnieuw start. Na een verbindings- of aanmeldfout wordt hij een minuut lang niet meer gevraagd. De andere suggesties blijven werken.

## Favorieten

Klik op de ster van een groep om er een favoriet van te maken (nog een klik haalt hem weg). De favorieten staan in elk groepenvak als eerste in de suggesties. De sterknop rechts in het vak toont ze: klik op een groep om hem aan het vak toe te voegen of eruit te halen. Ze worden opgeslagen in het configuratiebestand (sleutel `favorite_groups`).

## De groepen van één post

Quick Post en automatisch posten hebben hun eigen vak **Nieuwsgroepen**. Leeg toont het de groepen van de Instellingen, en die worden gebruikt. Vul het in om in andere groepen te posten zonder de Instellingen te veranderen; een profiel kan deze groepen bewaren. Het menu "Waar de posts naartoe gaan" van de Instellingen geldt ook voor hen.

## Controles vóór het posten

ngPost start geen post als er geen nieuwsgroep is, of als een ervan ongeldig is. Het bericht zegt dat u ze in de Instellingen moet herstellen.

## Waar de posts naartoe gaan

Als u meerdere groepen hebt, bepaalt het menu naast het vak waar elk artikel naartoe gaat:

- **Alle groepen in elke post** (standaard): elk artikel wordt in alle groepen gepost.
- **Eén willekeurige groep voor elke post**: elke post gaat naar één groep uit de lijst, willekeurig gekozen.
- **Eén willekeurige groep voor elk bestand**: elk bestand gaat naar een willekeurige groep. Hiervoor is de optie **artikelen versluieren** nodig (bij Privacy).

Gebruik een testgroep zoals `alt.binaries.test` terwijl u leert. Gebruik voor echte posts de groepen die uw provider en de community verwachten.
