# NZB-Werkzeuge

Die Seite **NZB-Werkzeuge** arbeitet mit NZB-Dateien: Inhalt ansehen, Titel und Passwort ändern, zusammenführen, aufteilen und doppelte Dateien entfernen.

Wählen Sie die NZB-Dateien mit **NZB-Dateien hinzufügen...** oder ziehen Sie sie auf die Seite. Die geöffnete NZB wird **nie verändert**: Jedes Ergebnis ist eine **neue Datei neben dem Original**, und eine vorhandene Datei wird nie überschrieben (dem Namen wird eine Zahl angehängt).

## Inhalt

Die Dateien der NZB mit Größe und Zahl der Articles; über der Tabelle stehen Titel, Passwort und Newsgroups.

## Titel und Passwort

Titel und Passwort stehen im Kopf der NZB. Ändern Sie sie, oder lassen Sie ein Feld leer, um es zu entfernen, und drücken Sie **Als neue NZB speichern**: Die Datei heißt `name_edited.nzb`.

## Zusammenführen

**NZB-Dateien der Liste zusammenführen** fasst alle NZB-Dateien der Liste in einer zusammen: `name_merged.nzb`. Titel und Passwort stammen von der ersten. **Doppelte Dateien entfernen** (standardmäßig an) behält von identischen Dateien nur eine.

## Aufteilen

**Ausgewählte NZB aufteilen** schneidet sie in mehrere NZB-Dateien: `name_part1.nzb`, `name_part2.nzb`... Wählen Sie eine Höchstzahl an Dateien pro Teil, eine Höchstgröße oder beides: Ein Teil wird geschlossen, sobald eine Grenze erreicht ist. Eine Datei wird nie zerschnitten. Das Fenster sagt, wie viele NZB-Dateien Sie erhalten, und der Titel jedes Teils bekommt *(part 1/3)*.

## Doppelte Dateien

**Suchen** sucht in der ausgewählten NZB nach Dateien, die doppelt vorkommen: gleicher Name und gleiche Articles. Mit **Auch Dateien mit gleichem Namen und gleicher Größe, aber anderen Articles** findet es auch eine Datei, die erneut gepostet wurde. Die erste Datei jeder Gruppe bleibt erhalten; haken Sie die zu entfernenden an und drücken Sie **Ohne die angehakten Dateien speichern**: `name_nodup.nzb`.

## Gut zu wissen

- Nach jeder Änderung werden die Nummern in den Betreffzeilen (`[1/10]`, `[2/10]`...) neu geschrieben, damit SABnzbd und NZBGet die richtige Anzahl anzeigen.
- Um zu prüfen, ob die Articles einer NZB noch auf dem Server sind, siehe [NZB-Dateien](09-nzb-files.md).
