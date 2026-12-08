# Servers en verbindingen

Een server is uw Usenet-provider. U kunt er meerdere invoeren: de posts worden naar alle ingeschakelde servers geüpload.

## Velden

- **Host** en **Poort**: opgegeven door uw provider. De gebruikelijke poorten zijn 563 (of 443) met SSL en 119 zonder.
- **SSL**: gebruik het altijd als uw provider het aanbiedt. Het versleutelt de verbinding.
- **Gebruikersnaam** en **Wachtwoord**: uw account.
- **Verbindingen**: hoeveel verbindingen er parallel worden geopend. Meer verbindingen kunnen sneller zijn, maar uw provider heeft een limiet (vaak 20 tot 50). Wordt die overschreden, dan geeft dat fouten.
- **gebruiken om te controleren**: de server wordt gevraagd om [de posts te controleren](07-failed-articles.md) en NZB-bestanden te controleren. Kies een server van een andere provider; schakel hem uit als hij alleen moet controleren (dan wordt hij niet gebruikt om te uploaden).
- **reserve**: de server wordt niet gebruikt aan het begin van een post. Als de verbindingen met de andere servers verbroken of geweigerd worden, gaat de post er automatisch op verder. Meerdere reserveservers worden na elkaar gebruikt, in de volgorde van de lijst (de prioriteit).

## Verbinding testen

Klik op **Verbinding testen** voordat u post. De test maakt verbinding en logt in, en vertelt u of de host, de poort, de SSL-instelling of de inloggegevens onjuist zijn.

## Snelheidstest

**Snelheidstest...** meet de uploadsnelheid van de server: artikelen met willekeurige gegevens worden gepost in `alt.binaries.test` (de groep voor tests) met 1, 2, 4, 8... verbindingen, tot het gekozen maximum, telkens een paar seconden (telkens hooguit 50 MB). Hij meet ook de verbindingstijd en de tijd heen en terug. Dat telt mee in uw quotum als uw abonnement er een heeft.

Het advies: het **aantal verbindingen** is het kleinste dat 90 % van de beste snelheid haalt (meer verbindingen gaan niet sneller en belasten de server), de **artikelgrootte** gaat alleen boven 700 KiB als de tijd heen en terug lang is (hooguit 900 KiB, onder de limiet van 1 MB van sommige providers). **Advies toepassen** wijzigt de server en de artikelgrootte in de instellingen. Als de server verbindingen weigert, stopt de test daar: dat is de limiet van uw provider.

## Indexers en downloadprogramma's

De pagina Servers heeft nog twee kaarten voor de pagina [Zoeken](08b-search.md): **Indexers (pagina Zoeken)**, met het adres en de API-sleutel van uw Newznab-indexers, en **Downloadprogramma's (pagina Zoeken)**, met SABnzbd of NZBGet (adres en API-sleutel, of gebruikersnaam en wachtwoord). **Verbinding testen** controleert ze. Dezelfde downloadprogramma's kunnen de NZB van elke post ontvangen, zie **Na de post** in [NZB-bestanden](09-nzb-files.md).

## Veelvoorkomende fouten

- *Kan geen verbinding maken*: onjuiste host of poort, geen internet, of een firewall of VPN blokkeert de verbinding.
- *Authenticatie mislukt*: onjuiste gebruikersnaam of onjuist wachtwoord. Probeer het maar een paar keer opnieuw: providers kunnen een account tijdelijk blokkeren na veel mislukte aanmeldingen.
- *Te veel verbindingen*: verlaag het aantal verbindingen.

Zie ook [Veelvoorkomende problemen](12-problems.md).
