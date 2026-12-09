# Riga di comando

Il programma può funzionare anche senza finestra, per un server, un NAS o uno script. La versione da riga di comando è lo stesso programma compilato senza la finestra (oppure l'immagine Docker).

## Esempi

Posta due elementi con compressione, nome e password casuali e par2:

    ngPost -i /tmp/file1 -i /tmp/folder1 -o /nzb/myPost.nzb --compress --gen_name --gen_pass --gen_par2

Posta ogni elemento di una cartella, un post ciascuno:

    ngPost --auto /data/folder1 --compress --gen_par2 --gen_name --gen_pass --rar_size 42

Controlla una cartella e sposta i file in una cartella "Posted" una volta postati:

    ngPost --monitor /data/folder1 --compress --gen_par2 --gen_name --gen_pass --move_posted Posted

`--move_posted` accetta un nome come `Posted` (la cartella viene creata accanto a ogni file o cartella) oppure un percorso completo. Usa invece `--rm_posted` per eliminare i file una volta postati. Entrambe si applicano solo quando tutto è stato postato senza errori.

## Opzioni utili

- `-c` file di configurazione (altrimenti `$HOME/.ngPost`)
- `-g` newsgroup, separati da virgole
- `-o` file NZB di output
- `-S` server in una sola stringa
- `--disp_progress` BAR o FILES
- `--resume_queue` posta di nuovo i post non terminati
- `--allow_repost` posta di nuovo i file che sono già nella cronologia (per impostazione predefinita vengono saltati)
- `--verify` finito l'upload, controlla che gli articoli del post siano sul server e riposta ciò che manca; come le chiavi `verify_posts`, `verify_wait`, `verify_tries` e `verify_repost` del file di configurazione
- `--check file.nzb` controlla che gli articoli di un NZB siano sul server (server con `nzbCheck = true`, altrimenti i server attivi); il codice di uscita è il numero di articoli mancanti o non controllati
- `--check_old` ricontrolla che i vecchi post della cronologia siano ancora sui server (quelli non controllati da `check_old_days` giorni, `check_old_sample` articoli ciascuno), poi esce; il codice di uscita è il numero di post con articoli mancanti. Le chiavi `check_old_posts`, `check_old_days` e `check_old_sample` del file di configurazione impostano il controllo periodico
- `--dry_run` mostra come sarebbe il post dei file `-i` (archivi, par2, Articles, dimensione da caricare, spazio temporaneo, tempo di upload), poi esce, senza collegarsi ai server e senza pubblicare
- `--speed_test` test di velocità di ogni server attivo (fino alle sue connessioni), poi il consiglio: numero di connessioni e dimensione degli articoli
- `--max_speed MB/s` limita la velocità di upload, per tutte le connessioni insieme (0: nessun limite); equivale alle chiavi `limit_speed` e `max_speed` del file di configurazione
- `--gen_nfo` scrive un file NFO accanto all'nzb; `--nfo_in_post` lo posta anche; `--nfo_password` vi scrive la password dell'archivio; `--nfo_text file.txt` aggiunge un testo alla fine; `--no_nfo_media` esclude le informazioni multimediali (MediaInfo); `--mediainfo_path percorso` sceglie il programma MediaInfo; `--nfo_style nome` sceglie l'aspetto (classic, clean, box, scene, elegant, retro); `--nfo_ascii` solo caratteri ASCII; `--no_nfo_banner` esclude il banner con il nome del programma; `--no_nfo_credit` esclude il nome del programma
- `--gen_sfv` aggiunge al post un file di controllo SFV (il CRC32 di ogni file) e ne scrive una copia accanto all'nzb
- `--notify_discord URL`, `--notify_telegram_token T` con `--notify_telegram_chat ID`, `--notify_webhook URL` e `--notify_when each|all_done`: notifiche alla fine dei post (vedi [Avanzamento e log](06-progress-and-log.md))
- `--notify_slack URL`, `--notify_ntfy URL`, `--notify_gotify_url URL` con `--notify_gotify_token T`, `--notify_pushover_token T` con `--notify_pushover_user K`, `--notify_email_host`, `--notify_email_port`, `--notify_email_security starttls|ssl|none`, `--notify_email_user`, `--notify_email_pass`, `--notify_email_from`, `--notify_email_to`: gli altri canali
- `--export_settings file` scrive le impostazioni, i profili, le notifiche e i server (mai le password) in un file; `--import_settings file` aggiunge questo file alla configurazione (la vecchia resta come `.before-import`); entrambi escono senza pubblicare
- `--help` l'elenco completo

Vedi [Post automatico](08-auto-posting.md).
