# Fehlgeschlagene Artikel und erneutes Posten

Bei einem Upload können einige Artikel fehlschlagen (eine Verbindung bricht ab, der Server lehnt sie ab). ngPost versucht jeden Artikel mehrmals. Schlagen einige weiterhin fehl, endet der Post in Orange und das Protokoll sagt, wie viele Artikel fehlgeschlagen sind.

## Fehlende Artikel erneut posten

Wenn Artikel fehlgeschlagen sind, wählen Sie den Post auf der Seite **Posts**: die Schaltfläche **Fehlende Artikel erneut posten** postet **nur diese Artikel** erneut und korrigiert die NZB-Datei. Sie müssen nicht den ganzen Post noch einmal senden.

Das erneute Posten erscheint als neue Zeile in der Liste; endet es ohne Fehler, fehlt nichts mehr.

## Prüfung der Posts

In **Einstellungen**, Kategorie **Posts**, Karte **Prüfung der Posts**, schalten Sie **Jeden Post prüfen** ein. Nach dem Upload fragt ngPost den Server nach jedem Artikel (das geht schnell: nichts wird heruntergeladen). Der Post zeigt **Prüfung** auf der Seite **Posts**, und der Verlauf erhält das Ergebnis in der Spalte **Geprüft**. Währenddessen zählen die Leiste unten im Fenster und die Zeile des Posts die geprüften Artikel (zum Beispiel *Prüfung 120/308*); während der Wartezeit vor der Prüfung bewegt sich die Leiste ohne Prozentangabe.

- **Welcher Server**: die Server, die unter **Server** mit **zum Prüfen verwenden** markiert sind. Ein Server eines anderen Anbieters zeigt, dass sich der Post wirklich verbreitet hat; er kann deaktiviert sein, um nur zum Prüfen zu dienen. Ist kein Server markiert, werden die Server des Posts gefragt.
- **Wartezeit und Versuche**: ein neuer Post kann etwas Zeit brauchen, bis er einen anderen Server erreicht. ngPost wartet vor der Prüfung (standardmäßig 30 Sekunden) und sucht die fehlenden Artikel erneut (standardmäßig 3 Versuche), bevor sie als fehlend gelten.
- **Fehlendes erneut posten**: standardmäßig an. Die fehlenden Artikel werden automatisch erneut gepostet und die NZB wird korrigiert, wie mit der Schaltfläche oben. Der Verlauf zeigt dann *OK (n erneut gepostet)*.
- Die Originaldateien werden (Option von Auto Posting) erst nach der Prüfung gelöscht oder verschoben, und nur wenn nichts fehlt.
- Ein Artikel, der nicht geprüft werden konnte (Server aus, keine Antwort), wird als **nicht geprüft** angezeigt, nie als OK. **Stoppen** auf der Seite **Posts** stoppt die Prüfung: der Post bleibt hochgeladen.

## Tipps

- Wenn viele Artikel fehlschlagen, liegt die Ursache meist an der Verbindung. Verringern Sie die Anzahl der Verbindungen oder prüfen Sie die Limits des Anbieters.
- Wenn immer wieder dieselben Artikel fehlschlagen, prüfen Sie Ihr Konto und die Newsgroups.
- Die Anzahl der Wiederholungsversuche lässt sich mit der Option `--retry` (Standard 5) oder in der Konfigurationsdatei einstellen.

Siehe [Server und Verbindungen](02-servers.md).
