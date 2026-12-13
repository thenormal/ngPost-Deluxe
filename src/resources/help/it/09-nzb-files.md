# File NZB

Un file NZB elenca gli articoli di un post. Chiunque lo abbia può scaricare il post da Usenet.

## Dove viene salvato

La cartella si imposta in **Impostazioni**, categoria **File NZB**. Il file prende il nome del post (il primo file o la prima cartella).

## Come usarlo

- Condividilo insieme alla password dell'archivio, se ne hai impostata una.
- Un programma di download (un newsreader) lo apre e scarica i file.
- Con l'offuscamento l'NZB è l'**unico** modo per trovare il tuo post: conservane una copia.

## Dopo il post

In **Impostazioni**, categoria **File NZB**, scheda **Dopo il post**, l'NZB può andare anche in altre destinazioni, appena il post è **completo** (dopo la sua verifica, se è attiva). Il file NZB resta sempre nella cartella dei file NZB.

- **Copialo nella cartella**: per esempio la cartella controllata di SABnzbd o NZBGet.
- **Invialo all'indirizzo**: HTTP o HTTPS (il file viene inviato in un modulo, campo `file`) oppure FTP (viene messo nella cartella dell'indirizzo).
- **Invialo a**: un programma di download della pagina **Server** (SABnzbd o NZBGet), con la sua **Categoria** (vuota: quella del programma).

L'NZB di un post con Articles mancanti **non** viene inviato: viene inviato quando sono stati postati di nuovo. Un invio che fallisce viene riprovato dopo 30 secondi, 2 minuti e 10 minuti, poi ricevi una notifica (*il post ha errori*). Da riga di comando valgono le stesse impostazioni e il programma aspetta gli invii prima di uscire (`--nzb_upload_url` e `--nzb_post_cmd` seguono la stessa regola).

## Controllare un NZB

Da riga di comando, `--check` verifica che gli articoli di un NZB siano ancora disponibili sul server.

Nella **Cronologia**, clic destro su un post e scegli **Controlla di nuovo**: lo stesso controllo, con i server segnati **usa per verificare** (o i server attivi); il risultato va nella colonna **Verificato**. Con più post selezionati (Maiusc o Ctrl), clic destro su uno di essi: **Controlla di nuovo** li controlla uno dopo l'altro, con una sola finestra (*Post 3 di 20*, con **Stop**) e un solo riepilogo alla fine; il risultato di ogni post va nella sua colonna **Verificato**. Non c'è attesa prima di interrogare il server: lascia che i post nuovi si diffondano sui server prima di iniziare.

Nella pagina **Cronologia**, il pulsante **Controlla un NZB...** (o un file NZB trascinato sulla pagina) apre una finestra che controlla qualsiasi NZB, tuo o no: quanti articoli ci sono ancora, file per file. **Controllo rapido** chiede solo 200 articoli distribuiti sul post: molto più veloce, la percentuale è allora una stima.

## Cronologia

La pagina **Cronologia** elenca i tuoi upload passati (data, nome, dimensione, velocità, archivio, password, gruppi). Puoi disattivare la cronologia nelle Impostazioni. La password è salvata in chiaro. **Mostra password** le mostra nella colonna **Password**; un post senza password lì mostra *-*. Doppio clic su una password per copiarla. Per i post fatti senza archivio prima della 1.7.3 (la loro riga non ha la password), la password viene letta dall'NZB del post, se il file c'è ancora.

La vista **Statistiche** di questa pagina (il selettore accanto a **Elenco**) trasforma la cronologia in totali e grafici: vedi [Statistiche](09b-statistics.md).

La colonna **NZB inviato** mostra cosa è successo dopo il post: *OK* (ogni destinazione ha ricevuto l'NZB), *failed* (un invio è fallito anche dopo l'ultimo tentativo), *not sent* (il post non era completo) oppure *-* (niente da inviare, o un post più vecchio). Clic destro su un post e scegli **Invia di nuovo l'NZB** per inviare il file di quella riga alle destinazioni scelte nelle Impostazioni (non è disponibile se il file non c'è più o se non è scelta nessuna destinazione).

La colonna **Verificato** mostra il risultato della [verifica](07-failed-articles.md) di ogni post: OK, il numero di articoli mancanti, oppure non controllato (*-* per un post che non è stato verificato). Clic destro su un post per altre azioni: copia la password, il nome o il nome dell'archivio, apri la cartella dell'NZB, **Posta di nuovo** (i suoi file vanno in Quick Post, pronti per essere postati), **Scrivi di nuovo il file NFO** (accanto all'NZB, con lo stile scelto ora) e **Controlla di nuovo**. I post fatti prima della versione 1.6 non ricordano i loro file: Posta di nuovo e Scrivi di nuovo il file NFO non sono disponibili per loro.

### Post già presenti nella cronologia

Prima che un post parta, ngPost cerca nella cronologia un post riuscito con lo stesso nome NZB e la stessa dimensione totale dei file. In **Quick Post** una finestra chiede se postarlo di nuovo (**Pubblica comunque** o **Annulla**). In **Post automatico** e da riga di comando il post viene saltato e una riga nel log lo segnala. Per postarlo comunque, usa l'opzione `--allow_repost` oppure disattiva l'avviso in **Impostazioni**, categoria **Cronologia e coda** (scheda Cronologia degli upload). Il controllo richiede che la cronologia sia attiva e guarda solo il nome e la dimensione: una cartella rinominata non viene riconosciuta.

## Disponibilità dei vecchi post

In **Impostazioni**, categoria **Cronologia e coda**, scheda **Disponibilità dei vecchi post**, attiva **Ricontrolla ogni tanto che i vecchi post siano ancora sui server**. Una volta all'ora, quando non si sta postando nulla, ngPost ricontrolla fino a 10 post della Cronologia non controllati da 7 giorni (modificabile), con un campione di 200 articoli ciascuno (0: tutti), usando i server segnati **usa per verificare** (altrimenti i server attivi). Il risultato va nelle colonne **Verificato** e **Ultimo controllo** della Cronologia. Un post che inizia a sparire, o perde altri articoli, viene scritto nel log e notificato se le notifiche degli errori sono attive. Il controllo si ferma appena parte un post. **Controlla ora** controlla subito tutti i post della Cronologia.

Funziona mentre la finestra è aperta, o con le cartelle monitorate (Docker). Da riga di comando, `--check_old` controlla una volta i post dovuti ed esce (per un'operazione pianificata).

## File NFO

Un NFO è un piccolo file di testo che descrive il post: il nome, la data, i file con le loro dimensioni, come è stato preparato (archivio e par2) e un testo tuo. Attivalo nella scheda **File NFO** di Quick Post o di Post automatico (è la stessa scheda: le impostazioni sono condivise).

- **Scrivi un file NFO accanto all'nzb**: `nome.nfo` viene salvato nella stessa cartella di `nome.nzb`.
- **Posta il file NFO insieme ai file**: viene caricato con il post e compare nell'NZB.
- **Includi le informazioni multimediali (MediaInfo)**: attivo per impostazione predefinita. Per i file video e audio l'NFO elenca la durata, il video (formato, dimensioni, frame rate, HDR), le tracce audio (lingua, formato, canali, bit rate) e i sottotitoli. Vengono descritti al massimo 20 file (gli altri vengono contati) e la lettura si ferma dopo 20 secondi. Usa il programma gratuito MediaInfo: è incluso nell'installer per Windows e nell'immagine Docker; su Linux e macOS installa il pacchetto `mediainfo`, oppure scegli il programma nelle Impostazioni. Senza MediaInfo l'NFO semplicemente non ha la sezione multimediale.
- **Scrivi la password dell'archivio**: disattivato per impostazione predefinita. In un NFO postato la password può essere letta da chiunque scarichi il post.
- **Stile** (pulsante **Anteprima...**): l'aspetto del file. **Scene** (predefinito) ha un grande banner e sezioni decorate, **Clean** è semplice e moderno, **Box** mette tutto in una cornice, **Elegant** è centrato, **Retro** usa barre sfumate e **Classic** è il formato semplice delle versioni precedenti. L'anteprima mostra un post di esempio e segue le tue scelte. Se i simboli appaiono sbagliati nel programma con cui apri l'NFO, spunta **Solo caratteri ASCII**. Da riga di comando: `--nfo_style nome` e `--nfo_ascii`. **Mostra il banner con il nome del programma** e **Mostra il nome del programma** disattivano, separatamente, il grande titolo in cima e il nome del programma (la riga alla fine e la riga *Posted with*). Sono entrambe attive di base; con entrambe disattivate l'NFO non nomina il programma. Da riga di comando: `--no_nfo_banner` e `--no_nfo_credit`.
- **Testo aggiunto alla fine**: note, link, qualsiasi cosa tu voglia dire. Lo stesso testo viene usato per tutti i post.

Quando i nomi dei file sono nascosti (offuscamento degli articoli o dei nomi dei file), l'NFO che viene postato non elenca alcun nome di file né informazioni multimediali, e il file stesso riceve un nome casuale. Da riga di comando usa `--gen_nfo`, `--nfo_in_post`, `--nfo_password` e `--nfo_text file.txt`, più `--no_nfo_media` e `--mediainfo_path percorso`.

## File di controllo SFV

Un file SFV è un piccolo elenco con il CRC32 di ogni file del post. Chi scarica il post può usarlo, con un programma come QuickSFV, cksfv o il controllo del proprio downloader, per vedere se ogni file è esattamente quello che è stato postato. Serve solo a controllare: per riparare servono i file par2.

Si attiva in **Impostazioni > File NZB**: **Aggiungi al post un file di controllo SFV** (disattivato per impostazione predefinita).

- Il file ha il nome del post (`nome.sfv`). Elenca i file postati (gli archivi se comprimi), ma non i file par2 e non l'NFO.
- Viene postato insieme ai file, quindi compare nell'NZB, e una copia viene salvata accanto all'NZB.
- Quando i nomi dei file sono nascosti (offuscamento), **non** viene postato, perché li mostrerebbe: viene scritta solo la copia accanto all'NZB, con i nomi veri.
- I CRC32 vengono calcolati prima dell'invio, dopo che archivi e file par2 sono stati creati. Questo legge i file una volta in più, quindi con un post molto grande l'invio parte dopo una breve attesa (la finestra resta utilizzabile e **Stop** funziona).

Da riga di comando usa `--gen_sfv`.
