# Newsgroups

Newsgroups sind die Orte im Usenet, an denen Ihre Artikel gepostet werden. Sie werden unter **Einstellungen**, Kategorie **Posts**, Karte **Newsgroups** festgelegt.

## Das Gruppenfeld

Jede Newsgroup ist ein kleiner „Chip“:

- Geben Sie einen Namen ein und drücken Sie **Eingabe**, **Tab**, Komma oder Leerzeichen, um ihn hinzuzufügen.
- Während der Eingabe wird eine kurze Liste gängiger Gruppen vorgeschlagen.
- Klicken Sie auf das **×** eines Chips, oder drücken Sie **Rücktaste** im leeren Feld, um ihn zu entfernen.
- Ein ungültiger Name (zum Beispiel ohne Punkt) wird rot angezeigt.

Ein gültiger Name besteht aus Kleinbuchstaben, Ziffern, `+`, `_` oder `-`, durch Punkte getrennt, zum Beispiel `alt.binaries.test`.

## Suche auf dem Server

Während Sie in ein Gruppenfeld tippen, fragt ngPost nach mindestens 3 Buchstaben und einer kurzen Pause Ihren **ersten aktiven Server** (keinen Reserveserver) nur nach den Gruppen, die Ihren Text enthalten (`LIST ACTIVE *text*`). Die ganze Liste des Servers wird nie heruntergeladen. Die gefundenen Gruppen (höchstens 50) werden den Vorschlägen hinzugefügt, neben den Favoriten und den üblichen Gruppen. Gesendet werden nur die Buchstaben und Zeichen eines Gruppennamens.

Erlaubt der Server den Befehl nicht, sagt eine Meldung das einmal, und dieser Server wird bis zum Neustart des Programms nicht mehr gefragt. Nach einem Verbindungs- oder Anmeldefehler wird er eine Minute lang nicht mehr gefragt. Die anderen Vorschläge funktionieren weiter.

## Favoriten

Klicken Sie auf den Stern eines Chips, um die Gruppe zum Favoriten zu machen (erneut klicken entfernt ihn). Die Favoriten stehen in jedem Gruppenfeld zuerst in den Vorschlägen. Die Stern-Schaltfläche rechts im Feld listet sie auf: Ein Klick fügt eine Gruppe hinzu oder entfernt sie. Sie werden in der Konfigurationsdatei gespeichert (Schlüssel `favorite_groups`).

## Die Gruppen eines einzelnen Posts

Quick Post und Auto-Posting haben ein eigenes Feld **Newsgroups**. Leer zeigt es die Gruppen der Einstellungen, die dann verwendet werden. Füllen Sie es aus, um in anderen Gruppen zu posten, ohne die Einstellungen zu ändern; ein Profil kann diese Gruppen speichern. Das Menü "Wohin die Posts gehen" der Einstellungen gilt auch für sie.

## Prüfungen vor dem Posten

ngPost startet keinen Post, wenn keine Newsgroup vorhanden ist oder eine davon ungültig ist. Die Meldung fordert Sie auf, sie in den Einstellungen zu korrigieren.

## Wohin die Posts gehen

Wenn Sie mehrere Gruppen haben, legt das Menü neben dem Feld fest, wohin jeder Artikel geht:

- **Alle Gruppen in jedem Post** (Standard): Jeder Artikel wird in alle Gruppen gepostet.
- **Eine zufällige Gruppe für jeden Post**: Jeder Post geht in eine zufällig gewählte Gruppe der Liste.
- **Eine zufällige Gruppe für jede Datei**: Jede Datei geht in eine zufällige Gruppe. Dafür ist die Option **Artikel verschleiern** (unter Datenschutz) nötig.

Verwenden Sie zum Lernen eine Testgruppe wie `alt.binaries.test`. Für echte Posts nutzen Sie die Gruppen, die Ihr Anbieter und die Community erwarten.
