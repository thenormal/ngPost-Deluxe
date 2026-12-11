# Erste Schritte

Diese Seite führt Sie von der frischen Installation bis zu Ihrem ersten Post.

## Was Sie brauchen

- Ein Konto bei einem **Usenet-Anbieter** (Hostname, Port, Benutzername und Passwort).
- Die Dateien oder Ordner, die Sie posten möchten.
- Optional die Programme zum Komprimieren (**7-Zip** oder **RAR**) und zum Erstellen von par2-Dateien (**ParPar** oder **par2**). Das Windows-Installationsprogramm enthält 7-Zip und ParPar bereits.

## Ihr erster Post

Solange kein Server und keine Newsgroup eingestellt sind, zeigt Ihnen eine blaue Leiste oben in Quick Post und Auto Posting, was fehlt, mit einer Schaltfläche, die die richtige Seite öffnet. Sie verschwindet von selbst.

1. Öffnen Sie **Server**, fügen Sie Ihren Anbieter hinzu und klicken Sie auf **Verbindung testen**. Siehe [Server und Verbindungen](02-servers.md).
2. Öffnen Sie **Einstellungen**, Kategorie **Posts**, Karte **Newsgroups**, und fügen Sie mindestens eine Newsgroup hinzu. Siehe [Newsgroups](03-newsgroups.md).
3. Öffnen Sie **Quick Post** und klicken Sie auf **Dateien auswählen** (oder ziehen Sie Dateien und Ordner in das Fenster).
4. Wählen Sie die gewünschten Optionen (Komprimierung, par2, Passwort) und klicken Sie auf **Post Dateien**.
5. Verfolgen Sie den Fortschritt am unteren Fensterrand und im Protokoll. Am Ende wird die **NZB-Datei** gespeichert und im Protokoll angezeigt.

Die NZB-Datei ist die „Karte“ Ihres Posts: Ohne sie kann niemand die Artikel finden, besonders wenn Sie Verschleierung verwenden. Bewahren Sie sie gut auf.

## Wo was ist

Die linke Leiste hat für jede Seite ein Symbol (eine Zahl zeigt die laufenden Posts oder die neuen Posts der gespeicherten Suchen):

- **Startseite**: die Seite, mit der sich das Programm öffnet. Die Zahlen des Tages, die Grafik der Gesamtgeschwindigkeit, die Hinweise (zum Beispiel fehlende Articles, mit den Schaltflächen **Erneut prüfen** und **Erneut posten**), die laufenden Posts und die letzten Posts. Solange kein Server und keine Newsgroup eingestellt sind, zeigt sie stattdessen drei Schritte (Server hinzufügen, Newsgroup wählen, posten) und eine Schaltfläche zum Importieren einer vorhandenen Konfiguration. In den **Einstellungen** können Sie wählen, stattdessen mit **Posts** zu starten (**Immer mit der Startseite starten**).
- **Geführter Post**: Beantworten Sie ein paar Fragen, und der Post wird für Sie vorbereitet. Siehe [Geführter Post](01b-guided-post.md).
- **Quick Post**: Dateien und Ordner sofort posten.
- **Auto Posting**: Ordner durchsuchen oder überwachen.
- **Posts**: die laufenden Posts, mit Filtern nach Status.
- **Suche**: Posts im Usenet mit Ihren Indexern finden. Siehe [Suche](08b-search.md).
- **NZB-Werkzeuge**: NZB-Dateien ansehen, zusammenführen, aufteilen und bereinigen. Siehe [NZB-Werkzeuge](09c-nzb-tools.md).
- **Server**: Ihre Usenet-Anbieter, Indexer und Download-Programme.
- **Einstellungen**: Standardoptionen des Programms, in fünf Kategorien (Allgemein, Posts, NZB-Dateien, Benachrichtigungen, Verlauf und Warteschlange).
- **Verlauf**: alles, was Sie gepostet haben, mit seinen [Statistiken](09b-statistics.md).
- **Hilfe**: dieser Bereich.

Sie können Dateien und Ordner auf jede Seite ziehen, um sie zu posten.

## Schnellsuche

**Strg+K** (oder die Schaltfläche **Gehe zu...** oben in der linken Leiste) öffnet ein Fenster, um zu einer Seite, einem Post, dem Verlauf oder einer Aktion zu springen: Tippen Sie ein paar Buchstaben und drücken Sie die Eingabetaste. Sie durchsucht den gesamten Verlauf; gibt es mehr Treffer als Zeilen, öffnet die letzte Zeile alle auf der Seite Verlauf.

## Aussehen und Infobereich

In den **Einstellungen**, Kategorie **Allgemein**, können Sie das Design wählen (hell, dunkel oder **Windows folgen**), **Animationen reduzieren** und ein Symbol im **Infobereich** mit der Geschwindigkeit und einem Menü anzeigen (Öffnen, **Alle pausieren**, Beenden). Mit **Beim Schließen des Fensters im Infobereich weiterlaufen** laufen die Posts nach dem Schließen des Fensters weiter. Ein Klick auf die Benachrichtigung eines Posts öffnet ihn. Wenn Sie ngPost erneut starten, während es schon läuft (zum Beispiel versteckt im Benachrichtigungsbereich), kommt das laufende Fenster nach vorn und die neue Kopie schließt sich; eine ihr übergebene `.nzb`-Datei wird in den NZB-Werkzeugen geöffnet.

## Neue Versionen

Einmal am Tag, beim Start des Programms, fragt ngPost Deluxe bei GitHub nach, ob es eine neuere Version gibt (GitHub sieht nur Ihre IP-Adresse). Falls ja, erscheint unten in der linken Leiste eine Schaltfläche **Version X available**: Klicken Sie darauf, um die Seite der Version zu öffnen. Nichts wird von selbst heruntergeladen oder installiert, und Release Candidates werden nie angekündigt.

Zum Abschalten entfernen Sie das Häkchen bei **Beim Programmstart nach einer neuen Version suchen** unter **Einstellungen**, Kategorie **Allgemein**, Karte **Oberfläche**. Die Kommandozeilenversion und das Docker-Image prüfen nie.

## Computer wechseln oder eine Konfiguration teilen

Unter **Einstellungen**, Kategorie **Verlauf und Warteschlange**, Karte **Einstellungen exportieren und importieren**, schreibt **Einstellungen exportieren...** eine Textdatei mit den Einstellungen des Programms, den Profilen, den bevorzugten Newsgroups, den gewählten Benachrichtigungen und, wenn Sie möchten, den Servern. **Einstellungen importieren...** liest diese Datei auf einem anderen Computer und zeigt den Inhalt, bevor etwas geändert wird.

Die Datei enthält nie ein Passwort, einen Token, die Adresse einer Benachrichtigung, das feste Archivpasswort oder einen Ordner des Computers. Importierte Server bleiben ausgeschaltet, bis Sie ihr Passwort unter **Server** eingeben. Server, die Sie schon haben, werden nicht verändert, und ein Profil mit gleichem Namen bleibt erhalten, außer Sie wählen das Ersetzen. Die alte Konfiguration bleibt neben der neuen erhalten (`.before-import`), und ngPost startet neu, um die neuen Einstellungen zu verwenden.

Auf der Kommandozeile: `--export_settings Datei` und `--import_settings Datei` (danach beendet sich das Programm).

Weiter: [Server und Verbindungen](02-servers.md).
