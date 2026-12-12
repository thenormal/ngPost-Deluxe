# Articoli falliti e riposting

Durante un upload alcuni articoli possono fallire (una connessione cade, il server li rifiuta). ngPost prova più volte ogni articolo. Se alcuni falliscono ancora, il post termina in arancione e il log dice quanti articoli sono falliti.

## Riposta gli articoli mancanti

Quando alcuni articoli sono falliti, seleziona il post nella pagina **Post**: il pulsante **Ripubblica gli articoli mancanti** posta di nuovo **solo quegli articoli** e corregge il file NZB. Non serve inviare di nuovo tutto il post.

La ripubblicazione compare come una nuova riga nella lista; se finisce senza errori, non manca più nulla.

## Verifica dei post

In **Impostazioni**, categoria **Post**, scheda **Verifica dei post**, attiva **Verifica ogni post**. Finito l'upload, ngPost chiede al server ogni articolo (è veloce: non si scarica nulla). Il post mostra **In verifica** nella pagina **Post** e la Cronologia riceve il risultato nella colonna **Verificato**. Mentre è in corso, la barra in fondo alla finestra e la riga del post contano gli articoli controllati (per esempio *Verifica 120/308*); durante l'attesa prima del controllo la barra si muove senza percentuale.

- **Quale server**: i server segnati **usa per verificare** in **Server**. Un server di un altro provider mostra che il post si è davvero diffuso; può essere disattivato, per usarlo solo per verificare. Se nessun server è segnato, vengono interrogati i server del post.
- **Attesa e tentativi**: un nuovo post può impiegare un po' di tempo per arrivare a un altro server. ngPost aspetta prima di controllare (30 secondi di base) e cerca di nuovo gli articoli mancanti (3 tentativi di base) prima di dichiararli mancanti.
- **Riposta ciò che manca**: attivo di base. Gli articoli mancanti vengono ripostati da soli e l'NZB viene corretto, come con il pulsante qui sopra. La Cronologia mostra poi *OK (n ripostati)*.
- I file originali vengono eliminati o spostati (opzione di Post automatico) solo dopo la verifica, e solo se non manca nulla.
- Un articolo che non è stato possibile controllare (server spento, nessuna risposta) risulta **non controllato**, mai OK. **Ferma** nella pagina **Post** ferma la verifica: il post resta caricato.

## Consigli

- Se falliscono molti articoli, la causa è di solito la connessione. Riduci il numero di connessioni, oppure controlla i limiti del provider.
- Se gli stessi articoli falliscono ancora e ancora, controlla il tuo account e i newsgroup.
- Il numero di tentativi si imposta con l'opzione `--retry` (predefinito 5) o nel file di configurazione.

Vedi [Server e connessioni](02-servers.md).
