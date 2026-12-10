# Novità

Un elenco breve di cosa è cambiato in ogni versione. La storia completa è nel changelog, nella pagina del progetto.

## Versione 1.7

- **Home**: la pagina con cui si apre il programma. I numeri del giorno, il grafico della velocità totale, gli avvisi (per esempio Articles mancanti, con i pulsanti per controllare di nuovo o postare di nuovo), i post in corso e gli ultimi post. Al primo avvio mostra tre passi per prepararsi. Vedi [Primi passi](01-first-steps.md).
- **Ricerca rapida (Ctrl+K)**: un'unica casella per andare a una pagina, a un post, alla Cronologia o a un'azione.
- **Cerca**: trova i post su Usenet con i tuoi indexer, invia il loro NZB a SABnzbd o NZBGet, oppure salvalo. Puoi salvare una ricerca e ricevere un avviso quando compaiono nuovi post. Vedi [Cerca](08b-search.md).
- **Strumenti NZB**: guarda cosa c'è dentro un NZB, cambia il suo titolo o la sua password, uniscilo, dividilo e togli i file che sono doppi. Vedi [Strumenti NZB](09c-nzb-tools.md).
- **File di controllo SFV**: la nuova opzione **Aggiungi al post un file di controllo SFV** (Impostazioni > File NZB) aggiunge al post il CRC32 di ogni file, e la scheda **Verifica** degli Strumenti NZB controlla quello che hai scaricato. Vedi [File NZB](09-nzb-files.md) e [Strumenti NZB](09c-nzb-tools.md).
- **Anteprima e avviso di spazio**: il link **Anteprima** in Quick Post mostra com'è il post (archivi, par2, Articles, spazio temporaneo, tempo di upload) prima di pubblicare; `--dry_run` fa lo stesso da riga di comando. Se la cartella temporanea potrebbe essere troppo piccola, un avviso viene scritto nel log del post, anche per Guided Post, Auto Posting e riga di comando. Vedi [Quick Post](04-quick-post.md).
- **Copia NZB** nella pagina Post: copia il file NZB di un post per incollarlo in una cartella, una mail o una chat; **Apri cartella NZB** ora seleziona il file su Windows. Vedi [Coda](05-queue.md).
- **I file NZB si aprono negli Strumenti NZB**: **Vedi contenuto** nella pagina Ricerca, un NZB trascinato su una pagina o un NZB aperto con ngPost. Vedi [Ricerca](08b-search.md).
- **Piccole correzioni**: la rotellina del mouse su un campo numerico o un elenco non selezionato ora fa scorrere la pagina invece di cambiare il valore; il filtro scelto nella pagina Posts resta anche dopo il riavvio; in Auto Posting l'elenco vuoto dei file e i numeri della scheda Archivio non sono più tagliati nelle finestre piccole.
- **Più profili pronti**: oltre a Consigliato, quattro nuovi nel menu Profilo: Veloce, Massima protezione, Nome nascosto senza password e Tieni gli archivi. Vedi [Quick Post](04-quick-post.md).
- **Dopo il post**: quando un post è completo, il suo NZB può essere copiato in una cartella, inviato a un indirizzo o inviato a SABnzbd o NZBGet. Nella Cronologia la colonna **NZB inviato** mostra com'è andata. Vedi [File NZB](09-nzb-files.md).
- **Ricerca dei newsgroup sul server**: mentre scrivi in una casella dei newsgroup, il primo server attivo suggerisce i gruppi che corrispondono.
- **Area di notifica**: un'icona con la velocità e un menu, e i post possono continuare quando la finestra è chiusa. Un clic su una notifica apre quel post.
- **Pagina Post e log**: filtri per stato, i server di ogni post, e un log con filtri e un pulsante per copiarlo in una segnalazione.
- **Animazioni leggere** (puoi ridurle nelle Impostazioni), un tema chiaro per i nuovi utenti, e l'interfaccia e la Guida in 8 lingue.

## Versioni precedenti

- **1.6**: verifica dei post, un post che riprende da dove si era fermato, Controlla un NZB, disponibilità dei vecchi post, server di riserva, prova di velocità di un server, codifica molto più veloce.
- **1.5**: un elenco unico di tutti i post con un log per ciascuno, priorità e pausa, profili completi, newsgroup preferiti, file NFO in sei stili, più notifiche, esportazione e importazione delle impostazioni.
- **1.4**: Post guidato, Statistiche, limite di banda.
- **1.3**: Post automatico ridisegnato, profili, controlli prima di postare, file NFO con MediaInfo, notifiche, Guida in 8 lingue.
- **1.2 e precedenti**: Articles falliti recuperati con Riposta i mancanti, una coda che sopravvive al riavvio, pagina Cronologia, pagina Server con Prova connessione, la nuova interfaccia con temi chiaro e scuro.
