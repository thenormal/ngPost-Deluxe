# Kommandozeile

Das Programm kann auch ohne Fenster laufen, für einen Server, ein NAS oder ein Skript. Die Kommandozeilenversion ist dasselbe Programm ohne das Fenster gebaut (oder das Docker-Image).

## Beispiele

Zwei Elemente posten, mit Komprimierung, zufälligem Namen und Passwort und par2:

    ngPost -i /tmp/file1 -i /tmp/folder1 -o /nzb/myPost.nzb --compress --gen_name --gen_pass --gen_par2

Jedes Element eines Ordners posten, je ein Post:

    ngPost --auto /data/folder1 --compress --gen_par2 --gen_name --gen_pass --rar_size 42

Einen Ordner überwachen und die Dateien nach dem Posten in einen Ordner „Posted“ verschieben:

    ngPost --monitor /data/folder1 --compress --gen_par2 --gen_name --gen_pass --move_posted Posted

`--move_posted` akzeptiert einen Namen wie `Posted` (der Ordner wird neben jeder Datei oder jedem Ordner angelegt) oder einen vollständigen Pfad. Verwenden Sie stattdessen `--rm_posted`, um die Dateien nach dem Posten zu löschen. Beide gelten nur, wenn alles fehlerfrei gepostet wurde.

## Nützliche Optionen

- `-c` Konfigurationsdatei (sonst `$HOME/.ngPost`)
- `-g` Newsgroups, durch Kommas getrennt
- `-o` NZB-Ausgabedatei
- `-S` Server in einer Zeichenkette
- `--disp_progress` BAR oder FILES
- `--resume_queue` nicht beendete Posts erneut posten
- `--allow_repost` Dateien, die schon im Verlauf stehen, erneut posten (standardmäßig werden sie übersprungen)
- `--verify` nach dem Upload prüfen, ob die Artikel des Posts auf dem Server sind, und Fehlendes erneut posten; wie die Schlüssel `verify_posts`, `verify_wait`, `verify_tries` und `verify_repost` der Konfigurationsdatei
- `--check datei.nzb` prüfen, ob die Artikel einer NZB auf dem Server sind (Server mit `nzbCheck = true`, sonst die aktivierten Server); der Exit-Code ist die Zahl der fehlenden oder nicht geprüften Artikel
- `--check_old` prüfen, ob die alten Posts des Verlaufs noch auf den Servern sind (die seit `check_old_days` Tagen nicht geprüften, je `check_old_sample` Artikel), dann beenden; der Exit-Code ist die Zahl der Posts mit fehlenden Artikeln. Die Schlüssel `check_old_posts`, `check_old_days` und `check_old_sample` der Konfigurationsdatei stellen die regelmäßige Prüfung ein
- `--dry_run` zeigt, wie der Post der `-i`-Dateien aussehen würde (Archive, par2, Articles, Größe des Uploads, temporärer Speicherplatz, Upload-Dauer), und beendet sich dann, ohne sich mit den Servern zu verbinden und ohne zu posten
- `--speed_test` Geschwindigkeitstest jedes aktivierten Servers (bis zu seinen Verbindungen), dann die Empfehlung: Zahl der Verbindungen und Artikelgröße
- `--max_speed MB/s` begrenzt die Upload-Geschwindigkeit für alle Verbindungen zusammen (0: keine Begrenzung); entspricht den Schlüsseln `limit_speed` und `max_speed` der Konfigurationsdatei
- `--gen_nfo` eine NFO-Datei neben die NZB schreiben; `--nfo_in_post` sie auch posten; `--nfo_password` das Passwort des Archivs hineinschreiben; `--nfo_text file.txt` einen Text am Ende anfügen; `--no_nfo_media` die Medieninformationen (MediaInfo) weglassen; `--mediainfo_path Pfad` das MediaInfo-Programm wählen; `--nfo_style name` das Aussehen wählen (classic, clean, box, scene, elegant, retro); `--nfo_ascii` nur ASCII-Zeichen; `--no_nfo_banner` lässt den Banner mit dem Namen des Programms weg; `--no_nfo_credit` lässt den Namen des Programms weg
- `--gen_sfv` dem Post eine SFV-Prüfdatei (die CRC32-Prüfsumme jeder Datei) hinzufügen und eine Kopie neben die nzb schreiben
- `--notify_discord URL`, `--notify_telegram_token T` mit `--notify_telegram_chat ID`, `--notify_webhook URL` und `--notify_when each|all_done`: Benachrichtigungen am Ende der Posts (siehe [Fortschritt und Protokoll](06-progress-and-log.md))
- `--notify_slack URL`, `--notify_ntfy URL`, `--notify_gotify_url URL` mit `--notify_gotify_token T`, `--notify_pushover_token T` mit `--notify_pushover_user K`, `--notify_email_host`, `--notify_email_port`, `--notify_email_security starttls|ssl|none`, `--notify_email_user`, `--notify_email_pass`, `--notify_email_from`, `--notify_email_to`: die anderen Kanäle
- `--export_settings Datei` schreibt Einstellungen, Profile, Benachrichtigungen und Server (nie die Passwörter) in eine Datei; `--import_settings Datei` fügt eine solche Datei der Konfiguration hinzu (die alte bleibt als `.before-import`); beide beenden sich ohne zu posten
- `--help` die vollständige Liste

Siehe [Auto Posting](08-auto-posting.md).
