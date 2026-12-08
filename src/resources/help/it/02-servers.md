# Server e connessioni

Un server è il tuo provider Usenet. Puoi inserirne diversi: i post vengono caricati su tutti i server abilitati.

## Campi

- **Host** e **Porta**: li fornisce il tuo provider. Le porte più comuni sono 563 (o 443) con SSL e 119 senza.
- **SSL**: usalo sempre quando il provider lo offre. Cifra la connessione.
- **Nome utente** e **Password**: il tuo account.
- **Connessioni**: quante connessioni vengono aperte in parallelo. Più connessioni possono essere più veloci, ma il provider ha un limite (spesso da 20 a 50). Superarlo causa errori.
- **usa per verificare**: il server viene interrogato per [verificare i post](07-failed-articles.md) e controllare i file NZB. Scegli un server di un altro provider; disattivalo se deve solo verificare (così non viene usato per l'upload).
- **di riserva**: il server non viene usato all'inizio di un post. Se le connessioni agli altri server cadono o vengono rifiutate, il post continua da solo su di lui. Con più server di riserva, vengono usati uno dopo l'altro, nell'ordine della lista (la priorità).

## Prova connessione

Premi **Prova connessione** prima di postare. Il test si collega, fa il login e ti dice se l'host, la porta, l'impostazione SSL o le credenziali sono sbagliati.

## Test di velocità

**Test di velocità...** misura la velocità di upload del server: vengono postati articoli di dati casuali in `alt.binaries.test` (il gruppo fatto per le prove) con 1, 2, 4, 8... connessioni, fino al massimo che scegli, pochi secondi ciascuno (al massimo 50 MB ciascuno). Misura anche il tempo di connessione e l'andata e ritorno. Conta nella tua quota se il tuo abbonamento ne ha una.

Il consiglio: il **numero di connessioni** è il più piccolo che raggiunge il 90 % della velocità migliore (più connessioni non vanno più veloci e caricano il server), la **dimensione degli articoli** sale oltre 700 KiB solo quando l'andata e ritorno è lunga (al massimo 900 KiB, sotto il limite di 1 MB di alcuni provider). **Applica il consiglio** cambia il server e la dimensione degli articoli nelle impostazioni. Se il server rifiuta connessioni, il test si ferma lì: è il limite del tuo provider.

## Indexer e programmi di download

La pagina Server ha altre due schede per la pagina [Cerca](08b-search.md): **Indexer (pagina Cerca)**, con l'indirizzo e la chiave API dei tuoi indexer Newznab, e **Programmi di download (pagina Cerca)**, con SABnzbd o NZBGet (indirizzo e chiave API, oppure nome utente e password). **Prova connessione** li controlla. Gli stessi programmi di download possono ricevere l'NZB di ogni post, vedi **Dopo il post** in [File NZB](09-nzb-files.md).

## Errori comuni

- *Impossibile connettersi*: host o porta sbagliati, internet assente, oppure un firewall o una VPN blocca la connessione.
- *Autenticazione non riuscita*: nome utente o password sbagliati. Riprova poche volte: i provider possono bloccare temporaneamente un account dopo molti login falliti.
- *Troppe connessioni*: riduci il numero di connessioni.

Vedi anche [Problemi comuni](12-problems.md).
