# Suche

Die Seite **Suche** findet Posts, die andere Personen im Usenet veröffentlicht haben, und bereitet deren NZB-Datei vor. ngPost sucht und bereitet nur die NZB vor: Es **lädt nichts herunter**. Den Download übernimmt Ihr Download-Programm (SABnzbd oder NZBGet).

## Was Sie brauchen

- Ein Konto bei einem **Indexer** mit **Newznab-API** (der Standard, den auch Sonarr, Radarr und SABnzbd verwenden). Seine Adresse und Ihr **API-Schlüssel** stehen in Ihrem Profil beim Indexer.
- Zum Senden der NZB-Dateien: SABnzbd oder NZBGet, auf diesem Computer, auf einem NAS oder auf einem Server.

Beides stellen Sie auf der Seite **Server** ein: die Karte **Indexer (Seite Suche)** und die Karte **Download-Programme (Seite Suche)**. Tragen Sie die Adresse ein (und den API-Schlüssel, oder Benutzername und Passwort) und drücken Sie **Verbindung testen**. Beginnt eine Adresse mit `http://` und liegt nicht in Ihrem lokalen Netz, wird der Schlüssel oder das Passwort im Klartext übertragen: Verwenden Sie `https://`, wenn möglich.

Solange es keinen Indexer gibt, zeigt die Seite Suche eine Schaltfläche **Indexer hinzufügen**.

## Suchen

1. Schreiben Sie einen Teil des Namens, oder wählen Sie nur eine **Kategorie**.
2. Wählen Sie **Alle Indexer** oder einen einzelnen und drücken Sie **Suchen**. Bei mehreren Indexern werden die Ergebnisse zusammengeführt, und derselbe Post erscheint nur einmal.
3. Die Tabelle lässt sich nach jeder Spalte sortieren. **Mehr Ergebnisse** fragt die nächsten ab.

Die Zahl der heute noch übrigen Anfragen (bei der letzten Suche) wird angezeigt, wenn der Indexer sie mitteilt: Kostenlose Konten haben nur wenige.

### Filter

Die Schaltfläche **Filter** enthält die Größe (**Größe ab**, bis), das **Alter bis** in Tagen, die **Newsgroup** und die Zahl **Dateien mindestens**. Sie werden mit der nächsten Suche gesendet (ein Indexer, der sie kennt, liefert weniger Ergebnisse) und blenden sofort die nicht passenden Ergebnisse aus. Ein Post wird nicht ausgeblendet, wenn sein Indexer eine Angabe nicht liefert. **Filter zurücksetzen** entfernt sie.

## Nach dem Fund

Wählen Sie einen oder mehrere Posts aus und dann:

- **Senden an SABnzbd / NZBGet**: ngPost sendet die NZB-Datei selbst, damit der API-Schlüssel des Indexers in ngPost bleibt. Das Download-Programm lädt die Posts herunter.
- **Inhalt ansehen**: speichert die NZB-Datei und öffnet sie auf der Seite [NZB-Werkzeuge](09c-nzb-tools.md), um Dateien, Größen und Passwort vor dem Download zu sehen.
- **NZB speichern**: Die Dateien werden im angezeigten Ordner gespeichert (**Ändern...**, um einen anderen zu wählen). Mit **Nach dem Speichern öffnen** werden sie mit dem Programm Ihres Computers für `.nzb`-Dateien geöffnet.
- **Verfügbarkeit prüfen...**: Vor dem Download werden Ihre Server (Seite Server) gefragt, ob die Articles noch da sind. Der Indexer zählt das als Download.

## Gespeicherte Suchen

**Diese Suche speichern** behält Text, Indexer, Kategorie und Filter. Eine gespeicherte Suche wird alle paar Stunden erneut geprüft, **solange das Programm geöffnet ist** (standardmäßig alle 6 Stunden, von 1 bis 24: **Gespeicherte Suchen prüfen alle**). Jede Prüfung kostet **eine Anfrage pro Indexer**. Erscheinen neue Posts, erhalten Sie einen Hinweis und eine Zahl neben Suche in der linken Leiste; die neuen Posts sind fett („Neu seit dem letzten Mal“). Nichts wird von selbst heruntergeladen oder gesendet: Das ist die Aufgabe von Sonarr und Radarr.

Öffnen, **Jetzt prüfen**, umbenennen oder entfernen Sie eine gespeicherte Suche in der Liste **Gespeicherte Suchen**.

## Verlauf der Suchen

Die letzten 50 Suchen werden beim Tippen vorgeschlagen. In den **Einstellungen** können Sie das ausschalten und die Liste leeren. Sie werden in einer eigenen Datei gespeichert (`ngPost_search_history.json`), die nie mit den Einstellungen exportiert wird.

Siehe auch [NZB-Dateien](09-nzb-files.md) und [NZB-Werkzeuge](09c-nzb-tools.md).
