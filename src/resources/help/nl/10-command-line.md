# Opdrachtregel

Het programma kan ook zonder venster draaien, voor een server, een NAS of een script. De opdrachtregelversie is hetzelfde programma zonder het venster gebouwd (of de Docker-image).

## Voorbeelden

Twee items posten met compressie, willekeurige naam en wachtwoord, en par2:

    ngPost -i /tmp/file1 -i /tmp/folder1 -o /nzb/myPost.nzb --compress --gen_name --gen_pass --gen_par2

Elk item van een map posten, elk als aparte post:

    ngPost --auto /data/folder1 --compress --gen_par2 --gen_name --gen_pass --rar_size 42

Een map bewaken en de bestanden na het posten naar een map "Posted" verplaatsen:

    ngPost --monitor /data/folder1 --compress --gen_par2 --gen_name --gen_pass --move_posted Posted

`--move_posted` accepteert een naam zoals `Posted` (de map wordt naast elk bestand of elke map aangemaakt) of een volledig pad. Gebruik in plaats daarvan `--rm_posted` om de bestanden na het posten te verwijderen. Beide gelden alleen als alles zonder fouten is gepost.

## Nuttige opties

- `-c` configuratiebestand (anders `$HOME/.ngPost`)
- `-g` nieuwsgroepen, gescheiden door komma's
- `-o` NZB-uitvoerbestand
- `-S` server in één tekenreeks
- `--disp_progress` BAR of FILES
- `--resume_queue` posts die niet klaar waren opnieuw posten
- `--allow_repost` bestanden die al in de geschiedenis staan opnieuw posten (standaard worden ze overgeslagen)
- `--verify` na de upload controleren of de artikelen van de post op de server staan en opnieuw posten wat ontbreekt; hetzelfde als de sleutels `verify_posts`, `verify_wait`, `verify_tries` en `verify_repost` van het configuratiebestand
- `--check bestand.nzb` controleren of de artikelen van een NZB op de server staan (servers met `nzbCheck = true`, anders de ingeschakelde servers); de exitcode is het aantal ontbrekende of niet gecontroleerde artikelen
- `--check_old` opnieuw controleren of de oude posts van de geschiedenis nog op de servers staan (die sinds `check_old_days` dagen niet gecontroleerd zijn, `check_old_sample` artikelen per post), daarna afsluiten; de exitcode is het aantal posts met ontbrekende artikelen. De sleutels `check_old_posts`, `check_old_days` en `check_old_sample` van het configuratiebestand stellen de regelmatige controle in
- `--dry_run` toont hoe de post van de `-i`-bestanden zou zijn (archieven, par2, Articles, grootte van de upload, tijdelijke ruimte, uploadtijd) en sluit dan af, zonder verbinding met de servers en zonder te posten
- `--speed_test` snelheidstest van elke ingeschakelde server (tot zijn verbindingen), daarna het advies: aantal verbindingen en artikelgrootte
- `--max_speed MB/s` beperkt de uploadsnelheid voor alle verbindingen samen (0: geen limiet); gelijk aan de sleutels `limit_speed` en `max_speed` van het configuratiebestand
- `--gen_nfo` een NFO-bestand naast de nzb schrijven; `--nfo_in_post` het ook posten; `--nfo_password` het wachtwoord van het archief erin schrijven; `--nfo_text file.txt` een tekst aan het eind toevoegen; `--no_nfo_media` de media-informatie (MediaInfo) weglaten; `--mediainfo_path pad` het MediaInfo-programma kiezen; `--nfo_style naam` het uiterlijk kiezen (classic, clean, box, scene, elegant, retro); `--nfo_ascii` alleen ASCII-tekens; `--no_nfo_banner` laat de banner met de naam van het programma weg; `--no_nfo_credit` laat de naam van het programma weg
- `--gen_sfv` een SFV-controlebestand (de CRC32 van elk bestand) aan de post toevoegen en een kopie naast de nzb schrijven
- `--notify_discord URL`, `--notify_telegram_token T` met `--notify_telegram_chat ID`, `--notify_webhook URL` en `--notify_when each|all_done`: meldingen aan het einde van de posts (zie [Voortgang en logboek](06-progress-and-log.md))
- `--notify_slack URL`, `--notify_ntfy URL`, `--notify_gotify_url URL` met `--notify_gotify_token T`, `--notify_pushover_token T` met `--notify_pushover_user K`, `--notify_email_host`, `--notify_email_port`, `--notify_email_security starttls|ssl|none`, `--notify_email_user`, `--notify_email_pass`, `--notify_email_from`, `--notify_email_to`: de andere kanalen
- `--export_settings bestand` schrijft instellingen, profielen, meldingen en servers (nooit de wachtwoorden) in een bestand; `--import_settings bestand` voegt zo'n bestand toe aan de configuratie (de oude blijft als `.before-import`); beide stoppen zonder te posten
- `--help` de volledige lijst

Zie [Auto Posting](08-auto-posting.md).
