# Server und Verbindungen

Ein Server ist Ihr Usenet-Anbieter. Sie können mehrere eintragen: Die Posts werden auf alle aktivierten Server hochgeladen.

## Felder

- **Host** und **Port**: von Ihrem Anbieter angegeben. Üblich sind die Ports 563 (oder 443) mit SSL und 119 ohne.
- **SSL**: Verwenden Sie es immer, wenn Ihr Anbieter es anbietet. Es verschlüsselt die Verbindung.
- **Benutzername** und **Passwort**: Ihr Konto.
- **Verbindungen**: wie viele Verbindungen parallel geöffnet werden. Mehr Verbindungen können schneller sein, aber Ihr Anbieter hat ein Limit (oft 20 bis 50). Wird es überschritten, gibt es Fehler.
- **zum Prüfen verwenden**: der Server wird gefragt, um [die Posts zu prüfen](07-failed-articles.md) und NZB-Dateien zu kontrollieren. Wählen Sie einen Server eines anderen Anbieters; deaktivieren Sie ihn, wenn er nur prüfen soll (dann wird er nicht für den Upload verwendet).
- **Ersatz**: der Server wird am Anfang eines Posts nicht verwendet. Wenn die Verbindungen zu den anderen Servern verloren gehen oder abgelehnt werden, geht der Post automatisch auf ihm weiter. Mehrere Ersatzserver werden nacheinander verwendet, in der Reihenfolge der Liste (die Priorität).

## Verbindung testen

Klicken Sie vor dem Posten auf **Verbindung testen**. Der Test verbindet sich und meldet sich an und sagt Ihnen, ob Host, Port, SSL-Einstellung oder Zugangsdaten falsch sind.

## Geschwindigkeitstest

**Geschwindigkeitstest...** misst die Upload-Geschwindigkeit des Servers: Artikel mit Zufallsdaten werden in `alt.binaries.test` (der Gruppe für Tests) mit 1, 2, 4, 8... Verbindungen gepostet, bis zum gewählten Maximum, je einige Sekunden (je höchstens 50 MB). Er misst auch die Verbindungszeit und die Umlaufzeit. Das zählt zu Ihrem Kontingent, falls Ihr Tarif eines hat.

Die Empfehlung: die **Zahl der Verbindungen** ist die kleinste, die 90 % der besten Geschwindigkeit erreicht (mehr Verbindungen sind nicht schneller und belasten den Server), die **Artikelgröße** steigt nur bei langer Umlaufzeit über 700 KiB (höchstens 900 KiB, unter der 1-MB-Grenze mancher Anbieter). **Empfehlung übernehmen** ändert den Server und die Artikelgröße der Einstellungen. Lehnt der Server Verbindungen ab, stoppt der Test dort: das ist die Grenze Ihres Anbieters.

## Indexer und Download-Programme

Die Seite Server hat zwei weitere Karten für die Seite [Suche](08b-search.md): **Indexer (Seite Suche)** mit Adresse und API-Schlüssel Ihrer Newznab-Indexer und **Download-Programme (Seite Suche)** mit SABnzbd oder NZBGet (Adresse und API-Schlüssel, oder Benutzername und Passwort). **Verbindung testen** prüft sie. Dieselben Download-Programme können die NZB jedes Posts erhalten, siehe **Nach dem Post** in [NZB-Dateien](09-nzb-files.md).

## Häufige Fehler

- *Verbindung nicht möglich*: falscher Host oder Port, kein Internet, oder eine Firewall oder ein VPN blockiert die Verbindung.
- *Authentifizierung fehlgeschlagen*: falscher Benutzername oder falsches Passwort. Versuchen Sie es nur wenige Male erneut: Anbieter können ein Konto nach vielen fehlgeschlagenen Anmeldungen vorübergehend sperren.
- *Zu viele Verbindungen*: Verringern Sie die Anzahl der Verbindungen.

Siehe auch [Häufige Probleme](12-problems.md).
