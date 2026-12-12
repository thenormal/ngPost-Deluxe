# Mislukte artikelen en opnieuw posten

Tijdens een upload kunnen sommige artikelen mislukken (een verbinding valt weg, de server weigert ze). ngPost probeert elk artikel meerdere keren. Als sommige blijven mislukken, eindigt de post in oranje en vermeldt het logboek hoeveel artikelen zijn mislukt.

## Ontbrekende artikelen opnieuw posten

Als er artikelen zijn mislukt, selecteer je de post op de pagina **Posts**: de knop **Ontbrekende artikelen opnieuw posten** post **alleen die artikelen** opnieuw en herstelt het NZB-bestand. Je hoeft niet de hele post opnieuw te versturen.

Het opnieuw posten verschijnt als een nieuwe regel in de lijst; eindigt het zonder fouten, dan ontbreekt er niets meer.

## Controle van de posts

Zet in **Instellingen**, categorie **Posts**, kaart **Controle van de posts**, **Elke post controleren** aan. Na de upload vraagt ngPost de server naar elk artikel (dat gaat snel: er wordt niets gedownload). De post toont **Controle** op de pagina **Posts** en de Geschiedenis krijgt het resultaat in de kolom **Gecontroleerd**. Ondertussen tellen de balk onderaan het venster en de regel van de post de gecontroleerde artikelen (bijvoorbeeld *Controle 120/308*); tijdens het wachten vóór de controle beweegt de balk zonder percentage.

- **Welke server**: de servers die bij **Servers** zijn aangevinkt met **gebruiken om te controleren**. Een server van een andere provider laat zien dat de post zich echt verspreid heeft; hij mag uitgeschakeld zijn, om alleen te controleren. Is er geen server aangevinkt, dan worden de servers van de post gevraagd.
- **Wachten en pogingen**: een nieuwe post kan even nodig hebben om een andere server te bereiken. ngPost wacht vóór de controle (standaard 30 seconden) en zoekt de ontbrekende artikelen opnieuw (standaard 3 pogingen) voordat ze als ontbrekend gelden.
- **Opnieuw posten wat ontbreekt**: standaard aan. De ontbrekende artikelen worden automatisch opnieuw gepost en de NZB wordt gecorrigeerd, zoals met de knop hierboven. De Geschiedenis toont dan *OK (n opnieuw gepost)*.
- De originele bestanden worden (optie van Auto Posting) pas na de controle verwijderd of verplaatst, en alleen als er niets ontbreekt.
- Een artikel dat niet kon worden gecontroleerd (server uit, geen antwoord) wordt getoond als **niet gecontroleerd**, nooit als OK. **Stoppen** op de pagina **Posts** stopt de controle: de post blijft geüpload.

## Tips

- Als veel artikelen mislukken, is de oorzaak meestal de verbinding. Verlaag het aantal verbindingen, of controleer de limieten van de provider.
- Als dezelfde artikelen steeds opnieuw mislukken, controleer dan uw account en de nieuwsgroepen.
- Het aantal pogingen kan worden ingesteld met de optie `--retry` (standaard 5) of in het configuratiebestand.

Zie [Servers en verbindingen](02-servers.md).
