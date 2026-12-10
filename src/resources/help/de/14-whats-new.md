# Neuigkeiten

Eine kurze Liste dessen, was sich in jeder Version geändert hat. Die ganze Geschichte steht im Changelog auf der Projektseite.

## Version 1.7

- **Startseite**: die Seite, mit der sich das Programm öffnet. Die Zahlen des Tages, das Diagramm der Gesamtgeschwindigkeit, die Hinweise (zum Beispiel fehlende Artikel, mit den Schaltflächen zum erneuten Prüfen oder erneuten Posten), die laufenden Posts und die letzten Posts. Beim ersten Start zeigt sie drei Schritte zur Einrichtung. Siehe [Erste Schritte](01-first-steps.md).
- **Schnellsuche (Strg+K)**: ein Feld, um zu einer Seite, einem Post, dem Verlauf oder einer Aktion zu springen.
- **Suche**: Finden Sie Posts auf Usenet mit Ihren Indexern, senden Sie ihre NZB an SABnzbd oder NZBGet oder speichern Sie sie. Sie können eine Suche speichern und werden benachrichtigt, wenn neue Posts erscheinen. Siehe [Suche](08b-search.md).
- **NZB-Werkzeuge**: Sehen Sie, was in einer NZB steckt, ändern Sie Titel oder Passwort, führen Sie NZBs zusammen, teilen Sie sie auf und entfernen Sie doppelte Dateien. Siehe [NZB-Werkzeuge](09c-nzb-tools.md).
- **SFV-Prüfdatei**: Die neue Option **SFV-Prüfdatei zum Post hinzufügen** (Einstellungen > NZB-Dateien) fügt dem Post die CRC32-Prüfsumme jeder Datei hinzu, und der Reiter **Prüfen** der NZB-Werkzeuge kontrolliert, was Sie heruntergeladen haben. Siehe [NZB-Dateien](09-nzb-files.md) und [NZB-Werkzeuge](09c-nzb-tools.md).
- **Vorschau und Platzwarnung**: Der Link **Vorschau** im Quick Post zeigt vor dem Posten, wie der Post aussehen wird (Archive, par2, Articles, temporärer Speicherplatz, Upload-Dauer); `--dry_run` macht dasselbe auf der Kommandozeile. Wenn der temporäre Ordner zu klein sein könnte, steht eine Warnung im Log des Posts, auch bei Guided Post, Auto Posting und Kommandozeile. Siehe [Quick Post](04-quick-post.md).
- **NZB kopieren** auf der Seite Posts: kopiert die NZB-Datei eines Posts, um sie in einen Ordner, eine Mail oder einen Chat einzufügen; **NZB-Ordner öffnen** markiert die Datei jetzt unter Windows. Siehe [Warteschlange](05-queue.md).
- **NZB-Dateien öffnen sich in den NZB-Werkzeugen**: **Inhalt ansehen** auf der Seite Suche, eine auf eine Seite gezogene NZB-Datei oder eine mit ngPost geöffnete NZB-Datei. Siehe [Suche](08b-search.md).
- **Kleine Korrekturen**: Das Mausrad über einem nicht ausgewählten Zahlenfeld oder einer Liste scrollt jetzt die Seite, statt den Wert zu ändern; der auf der Seite Posts gewählte Filter bleibt nach dem Neustart erhalten; in Auto Posting werden die leere Dateiliste und die Zahlen der Karte Archiv in kleinen Fenstern nicht mehr abgeschnitten.
- **Mehr fertige Profile**: neben Empfohlen vier neue im Menü Profil: Schnell, Maximaler Schutz, Versteckter Name ohne Passwort und Archive behalten. Siehe [Quick Post](04-quick-post.md).
- **Nach dem Post**: Sobald ein Post vollständig ist, kann seine NZB in einen Ordner kopiert, an eine Adresse gesendet oder an SABnzbd oder NZBGet gesendet werden. Im Verlauf zeigt die Spalte **NZB gesendet**, wie es lief. Siehe [NZB-Dateien](09-nzb-files.md).
- **Suche nach Newsgroups auf dem Server**: Während Sie in ein Newsgroup-Feld tippen, schlägt der erste aktive Server die passenden Gruppen vor.
- **Infobereich**: ein Symbol mit der Geschwindigkeit und einem Menü; die Posts können weiterlaufen, wenn das Fenster geschlossen ist. Ein Klick auf eine Benachrichtigung öffnet diesen Post.
- **Seite Posts und Protokoll**: Filter nach Status, die Server jedes Posts und ein Protokoll mit Filtern und einer Schaltfläche, um es für eine Meldung zu kopieren.
- **Leichte Animationen** (in den Einstellungen reduzierbar), ein helles Design für neue Nutzer sowie die Oberfläche und die Hilfe in 8 Sprachen.

## Frühere Versionen

- **1.6**: Prüfung der Posts, ein Post, der dort weitermacht, wo er aufgehört hat, Eine NZB prüfen, Verfügbarkeit alter Posts, Ersatzserver, Geschwindigkeitstest eines Servers, viel schnellere Kodierung.
- **1.5**: eine Liste aller Posts mit je einem Protokoll, Priorität und Pause, vollständige Profile, bevorzugte Newsgroups, NFO-Datei in sechs Stilen, mehr Benachrichtigungen, Export und Import der Einstellungen.
- **1.4**: Geführter Post, Statistik, Bandbreitenbegrenzung.
- **1.3**: neu gestaltetes Auto Posting, Profile, Prüfungen vor dem Posten, NFO-Datei mit MediaInfo, Benachrichtigungen, Hilfe in 8 Sprachen.
- **1.2 und früher**: fehlgeschlagene Artikel mit Fehlende erneut posten wiederhergestellt, eine Warteschlange, die einen Neustart übersteht, Seite Verlauf, Seite Server mit Verbindung testen, die neue Oberfläche mit hellem und dunklem Design.
