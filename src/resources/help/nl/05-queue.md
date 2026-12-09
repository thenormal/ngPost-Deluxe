# Wachtrij en hervatten

## De wachtrij

Als je meerdere releases post, wachten ze op hun beurt op de pagina **Posts** en worden ze na elkaar geüpload. De knop **pauze** onderaan het venster stopt de lopende upload en start hem weer.

## Volgorde, prioriteit en pauze

Op de pagina **Posts** staan de wachtende posts in de volgorde waarin ze starten, met hun plaats: *Wachtend (1)* is de volgende. Selecteer een post om hem te wijzigen met de knoppen bovenaan of met een rechtsklik:

- **Prioriteit**: **Hoog**, **Normaal** (standaard) of **Laag**. Een post met een hogere prioriteit gaat voor de posts met een lagere; de post die geüpload wordt, onderbreekt hij niet.
- **Pijlen**: een wachtende post omhoog, omlaag, bovenaan of onderaan de wachtrij zetten. Je kunt hem ook met de muis slepen. Een post die je verplaatst blijft waar je hem zet, wat zijn prioriteit ook is.
- **Pauze** / **Hervatten**: een gepauzeerde wachtende post blijft in de wachtrij en de volgende posts gaan voor. De post die geüpload wordt stopt met verzenden en houdt zijn plaats: de andere posts wachten tot je hem hervat, want de posts worden één voor één geüpload. Wordt hij nog gecomprimeerd, dan pauzeert hij zodra zijn upload begint.
- **Gepauzeerd toevoegen**, naast **Post Bestanden** in Quick Post en naast **Lijst posten** in Auto Posting: de posts komen in de wachtrij zonder te starten. Hervat ze wanneer je wilt.
- **NZB kopiëren** kopieert het NZB-bestand van de geselecteerde post: plak het (Ctrl+V) in een map, een mail of een chat; het pad wordt ook als tekst gekopieerd. **NZB-map openen** (ook met een dubbelklik op de post) opent de map, in Windows met het NZB-bestand geselecteerd.

Terwijl een post geüpload wordt, kan de volgende al gecomprimeerd worden (*Wordt voorbereid (1)*, daarna *Klaar om te starten (1)*). Die post blijft eerst: hij kan niet gepauzeerd of verplaatst worden en niets kan ervoor. Annuleren kan wel.

## Opgeslagen wachtrij

Standaard worden de posts die niet klaar zijn opgeslagen. Als u ngPost sluit, of de computer stopt, toont bij de volgende start een venster hoeveel posts niet klaar waren:

- **Hervatten**: ze worden opnieuw gestart. Een post die werd verstuurd **gaat verder waar hij stopte**: de eerder voorbereide archieven en par2 worden opnieuw gebruikt en alleen de artikelen die nog niet op de server stonden worden verstuurd (hooguit de laatste 30 seconden versturen worden overgedaan). Als die bestanden verwijderd of gewijzigd zijn, begint hij opnieuw vanaf het begin.
- **Verwerpen**: ze worden verwijderd.
- **Later beslissen**: ze blijven opgeslagen en worden bij de volgende start opnieuw aangeboden.

De hervatte posts verschijnen op de pagina **Posts**.

## Goed om te weten

- De volgorde, de prioriteit en de pauze van elke post worden met de wachtrij opgeslagen: na een herstart komen de posts terug zoals je ze liet. Op de opdrachtregel worden ook de gepauzeerde posts gepost.
- De opgeslagen wachtrij bevat ook het wachtwoord van elk archief, in leesbare tekst, net als de Geschiedenis. U kunt hem uitschakelen bij **Instellingen**, categorie **Geschiedenis en wachtrij**, kaart **Wachtrij van de posts**: dit verwijdert ook de opgeslagen wachtrij.
- Gebruik op de opdrachtregel `--resume_queue`.
