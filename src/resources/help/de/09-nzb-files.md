# NZB-Dateien

Eine NZB-Datei listet die Artikel eines Posts auf. Jeder, der sie hat, kann den Post aus dem Usenet herunterladen.

## Wo sie gespeichert wird

Der Ordner wird unter **Einstellungen**, Kategorie **NZB-Dateien** festgelegt. Die Datei erhält den Namen des Posts (die erste Datei oder der erste Ordner).

## Verwendung

- Geben Sie sie zusammen mit dem Passwort des Archivs weiter, falls Sie eines festgelegt haben.
- Ein Download-Programm (ein Newsreader) öffnet sie und lädt die Dateien herunter.
- Mit Verschleierung ist die NZB der **einzige** Weg, Ihren Post zu finden: Bewahren Sie eine Kopie auf.

## Nach dem Post

In den **Einstellungen**, Kategorie **NZB-Dateien**, Karte **Nach dem Post**, kann die NZB auch an andere Ziele gehen, sobald der Post **vollständig** ist (nach seiner Prüfung, falls aktiv). Die NZB-Datei bleibt immer im Ordner der NZB-Dateien.

- **In den Ordner kopieren**: zum Beispiel der überwachte Ordner von SABnzbd oder NZBGet.
- **An die Adresse senden**: HTTP oder HTTPS (die Datei wird in einem Formular gesendet, Feld `file`) oder FTP (sie wird in den Ordner der Adresse gelegt).
- **Senden an**: ein Download-Programm der Seite **Server** (SABnzbd oder NZBGet), mit seiner **Kategorie** (leer: die des Programms).

Die NZB eines Posts mit fehlenden Articles wird **nicht** gesendet: Sie wird gesendet, sobald diese erneut gepostet wurden. Ein fehlgeschlagenes Senden wird nach 30 Sekunden, 2 Minuten und 10 Minuten wiederholt, danach erhalten Sie eine Benachrichtigung (*Post hat Fehler*). In der Befehlszeile gelten dieselben Einstellungen, und das Programm wartet vor dem Beenden auf das Senden (`--nzb_upload_url` und `--nzb_post_cmd` folgen derselben Regel).

## Eine NZB prüfen

In der Kommandozeile prüft `--check`, ob die Artikel einer NZB noch auf dem Server verfügbar sind.

Im **Verlauf** mit der rechten Maustaste auf einen Post klicken und **Erneut prüfen** wählen: dieselbe Prüfung, mit den Servern, die mit **zum Prüfen verwenden** markiert sind (oder den aktivierten Servern); das Ergebnis kommt in die Spalte **Geprüft**. Sind mehrere Posts ausgewählt (Umschalt oder Strg), mit der rechten Maustaste auf einen davon klicken: **Erneut prüfen** prüft sie nacheinander, mit einem Fenster (*Post 3 von 20*, mit **Stopp**) und einer Zusammenfassung am Ende; das Ergebnis jedes Posts steht in seiner Spalte **Geprüft**. Vor der Anfrage an den Server wird nicht gewartet: Lassen Sie neue Posts sich auf den Servern verbreiten, bevor Sie beginnen.

Auf der Seite **Verlauf** öffnet die Schaltfläche **Eine NZB prüfen...** (oder eine auf die Seite gezogene NZB-Datei) ein Fenster, das jede NZB prüft, ob Ihre oder nicht: wie viele Artikel noch da sind, Datei für Datei. **Schnelle Prüfung** fragt nur 200 über den Post verteilte Artikel: viel schneller, der Prozentsatz ist dann eine Schätzung.

## Verlauf

Die Seite **Verlauf** listet Ihre früheren Uploads auf (Datum, Name, Größe, Geschwindigkeit, Archiv, Passwort, Gruppen). Sie können den Verlauf in den Einstellungen abschalten. Das Passwort wird im Klartext gespeichert. **Passwörter anzeigen** zeigt sie in der Spalte **Passwort**; ein Post ohne Passwort zeigt dort *-*. Doppelklicken Sie auf ein Passwort, um es zu kopieren. Bei Posts ohne Archiv, die vor 1.7.3 gemacht wurden (ihre Zeile hat kein Passwort), wird das Passwort aus der NZB des Posts gelesen, wenn die Datei noch vorhanden ist.

Die Ansicht **Statistiken** dieser Seite (der Umschalter neben **Liste**) macht aus dem Verlauf Summen und Diagramme: siehe [Statistiken](09b-statistics.md).

Die Spalte **NZB gesendet** zeigt, was nach dem Post geschehen ist: *OK* (jedes Ziel hat die NZB erhalten), *failed* (ein Senden ist auch nach dem letzten Versuch fehlgeschlagen), *not sent* (der Post war nicht vollständig) oder *-* (nichts zu senden, oder ein älterer Post). Rechtsklick auf einen Post und **NZB erneut senden** wählen, um die Datei dieser Zeile an die in den Einstellungen gewählten Ziele zu senden (nicht verfügbar, wenn die Datei nicht mehr existiert oder kein Ziel gewählt ist).

Die Spalte **Geprüft** zeigt das Ergebnis der [Prüfung](07-failed-articles.md) jedes Posts: OK, die Zahl der fehlenden Artikel oder nicht geprüft (*-* für einen Post, der nicht geprüft wurde). Rechtsklick auf einen Post für weitere Aktionen: Passwort, Namen oder Archivnamen kopieren, den NZB-Ordner öffnen, **Erneut posten** (seine Dateien kommen in Quick Post, bereit zum Posten), **NFO-Datei erneut schreiben** (neben der NZB, mit dem jetzt gewählten Stil) und **Erneut prüfen**. Posts von vor Version 1.6 kennen ihre Dateien nicht: Erneut posten und NFO-Datei erneut schreiben sind für sie nicht verfügbar.

### Posts, die schon im Verlauf stehen

Bevor ein Post startet, sucht ngPost im Verlauf nach einem erfolgreichen Post mit demselben NZB-Namen und derselben Gesamtgröße der Dateien. In **Quick Post** fragt ein Fenster, ob er erneut gepostet werden soll (**Trotzdem posten** oder **Abbrechen**). In **Auto Posting** und in der Kommandozeile wird der Post übersprungen und eine Zeile im Protokoll sagt das. Um ihn dennoch erneut zu posten, verwenden Sie die Option `--allow_repost` oder schalten Sie die Warnung unter **Einstellungen**, Kategorie **Verlauf und Warteschlange** (Karte Verlauf der Uploads) ab. Die Prüfung setzt voraus, dass der Verlauf aktiv ist, und sie betrachtet nur Name und Größe: Ein umbenannter Ordner wird nicht erkannt.

## Verfügbarkeit der alten Posts

Schalten Sie in **Einstellungen**, Kategorie **Verlauf und Warteschlange**, Karte **Verfügbarkeit der alten Posts**, **Von Zeit zu Zeit prüfen, ob die alten Posts noch auf den Servern sind** ein. Einmal pro Stunde, wenn nichts gepostet wird, prüft ngPost bis zu 10 Posts des Verlaufs, die seit 7 Tagen (änderbar) nicht geprüft wurden, mit einer Stichprobe von je 200 Artikeln (0: alle), mit den Servern, die mit **zum Prüfen verwenden** markiert sind (sonst den aktivierten Servern). Das Ergebnis kommt in die Spalten **Geprüft** und **Letzte Prüfung** des Verlaufs. Ein Post, der zu verschwinden beginnt oder weitere Artikel verliert, wird ins Log geschrieben und gemeldet, wenn die Benachrichtigungen bei Fehlern an sind. Die Prüfung stoppt, sobald ein Post beginnt. **Jetzt prüfen** prüft sofort alle Posts des Verlaufs.

Das funktioniert, solange das Fenster offen ist, oder mit überwachten Ordnern (Docker). In der Kommandozeile prüft `--check_old` die fälligen Posts einmal und beendet sich (für eine geplante Aufgabe).

## NFO-Datei

Eine NFO ist eine kleine Textdatei, die den Post beschreibt: seinen Namen, das Datum, die Dateien mit ihren Größen, wie er vorbereitet wurde (Archiv und par2) und einen Text von Ihnen. Aktivieren Sie sie in der Karte **NFO-Datei** von Quick Post oder Auto Posting (es ist dieselbe Karte: Die Einstellungen werden gemeinsam genutzt).

- **NFO-Datei neben die NZB schreiben**: `name.nfo` wird im selben Ordner wie `name.nzb` gespeichert.
- **NFO-Datei auch mit den Dateien posten**: Sie wird mit dem Post hochgeladen und erscheint in der NZB.
- **Medieninformationen einbeziehen (MediaInfo)**: standardmäßig aktiv. Für Video- und Audiodateien listet die NFO die Dauer, das Video (Format, Größe, Bildrate, HDR), die Audiospuren (Sprache, Format, Kanäle, Bitrate) und die Untertitel auf. Höchstens 20 Dateien werden beschrieben (die übrigen werden gezählt) und das Lesen stoppt nach 20 Sekunden. Es nutzt das kostenlose Programm MediaInfo: Es ist im Windows-Installationsprogramm und im Docker-Image enthalten; unter Linux und macOS installieren Sie das Paket `mediainfo` oder wählen das Programm in den Einstellungen. Ohne MediaInfo hat die NFO einfach keinen Medienabschnitt.
- **Passwort des Archivs schreiben**: standardmäßig aus. In einer geposteten NFO kann das Passwort von jedem gelesen werden, der den Post herunterlädt.
- **Stil** (Schaltfläche **Vorschau...**): das Aussehen der Datei. **Scene** (Standard) hat ein großes Banner und dekorierte Abschnitte, **Clean** ist schlicht und modern, **Box** setzt alles in einen Rahmen, **Elegant** ist zentriert, **Retro** nutzt schattierte Balken und **Classic** ist das einfache Format der älteren Versionen. Die Vorschau zeigt einen Beispiel-Post und folgt Ihrer Wahl. Wenn die Symbole in dem Programm, mit dem Sie die NFO öffnen, falsch aussehen, aktivieren Sie **Nur ASCII-Zeichen**. In der Befehlszeile: `--nfo_style name` und `--nfo_ascii`. **Banner mit dem Namen des Programms anzeigen** und **Namen des Programms anzeigen** schalten getrennt den großen Titel oben und den Namen des Programms (die Zeile am Ende und die Zeile *Posted with*) aus. Beide sind standardmäßig an; sind beide aus, nennt die NFO das Programm nicht. In der Kommandozeile: `--no_nfo_banner` und `--no_nfo_credit`.
- **Am Ende angefügter Text**: Notizen, Links, alles, was Sie sagen möchten. Derselbe Text wird für alle Posts verwendet.

Wenn die Dateinamen verborgen sind (Verschleierung der Artikel oder der Dateinamen), listet die geposte NFO keine Dateinamen und keine Medieninformationen auf, und die Datei selbst erhält einen zufälligen Namen. In der Kommandozeile verwenden Sie `--gen_nfo`, `--nfo_in_post`, `--nfo_password` und `--nfo_text file.txt`, dazu `--no_nfo_media` und `--mediainfo_path Pfad`.

## SFV-Prüfdatei

Eine SFV-Datei ist eine kleine Liste mit der CRC32-Prüfsumme jeder Datei des Posts. Wer den Post herunterlädt, kann damit – mit einem Programm wie QuickSFV, cksfv oder der Prüfung seines Downloaders – feststellen, ob jede Datei genau die gepostete ist. Sie dient nur der Prüfung: Zum Reparieren braucht man die par2-Dateien.

Aktivieren Sie sie unter **Einstellungen > NZB-Dateien**: **SFV-Prüfdatei zum Post hinzufügen** (standardmäßig aus).

- Die Datei heißt wie der Post (`name.sfv`). Sie listet die geposteten Dateien auf (die Archive, wenn Sie komprimieren), aber nicht die par2-Dateien und nicht die NFO.
- Sie wird mit den Dateien gepostet und erscheint daher in der NZB; eine Kopie wird neben der NZB gespeichert.
- Sind die Dateinamen verborgen (Verschleierung), wird sie **nicht** gepostet, weil sie die Namen zeigen würde: Nur die Kopie neben der NZB wird geschrieben, mit den echten Namen.
- Die CRC32-Prüfsummen werden vor dem Upload berechnet, nachdem Archive und par2-Dateien erstellt wurden. Dabei werden die Dateien einmal mehr gelesen; bei einem sehr großen Post beginnt der Upload daher nach einer kurzen Wartezeit (das Fenster bleibt bedienbar, und **Stopp** funktioniert).

In der Kommandozeile verwenden Sie `--gen_sfv`.
