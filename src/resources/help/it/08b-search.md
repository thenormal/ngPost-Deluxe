# Cerca

La pagina **Cerca** trova i post che altre persone hanno inviato su Usenet e prepara il loro file NZB. ngPost cerca e prepara soltanto l'NZB: **non** scarica. Il download lo fa il tuo programma di download (SABnzbd o NZBGet).

## Cosa serve

- Un account su un **indexer** che ha la **API Newznab** (lo standard usato anche da Sonarr, Radarr e SABnzbd). Il suo indirizzo e la tua **chiave API** sono nel tuo profilo sull'indexer.
- Per inviare i file NZB: SABnzbd o NZBGet, su questo computer, su un NAS o su un server.

Si impostano tutti e due nella pagina **Server**: la scheda **Indexer (pagina Cerca)** e la scheda **Programmi di download (pagina Cerca)**. Scrivi l'indirizzo (e la chiave API, oppure nome utente e password) e premi **Prova connessione**. Se un indirizzo inizia con `http://` e non è nella tua rete locale, la chiave o la password viaggia in chiaro: usa `https://` se puoi.

Finché non c'è un indexer, la pagina Cerca mostra il pulsante **Aggiungi un indexer**.

## Cercare

1. Scrivi una parte del nome, oppure scegli solo una **Categoria**.
2. Scegli **Tutti gli indexer** o uno solo, e premi **Cerca**. Con più indexer i risultati vengono uniti e lo stesso post compare una volta sola.
3. La tabella si ordina con qualsiasi colonna. **Altri risultati** chiede i successivi.

Il numero di richieste rimaste per oggi (all'ultima ricerca) è mostrato quando l'indexer lo comunica: gli account gratuiti ne hanno poche.

### Filtri

Il pulsante **Filtri** contiene la dimensione (**Dimensione da**, fino a), l'**Età fino a** in giorni, il **Newsgroup** e il numero di **File almeno**. Vengono inviati con la ricerca successiva (un indexer che li conosce restituisce meno risultati) e nascondono subito i risultati che non corrispondono. Un post non viene nascosto per un'informazione che il suo indexer non fornisce. **Azzera i filtri** li toglie.

## Dopo aver trovato un post

Seleziona uno o più post, poi:

- **Invia a SABnzbd / NZBGet**: ngPost invia lui stesso il file NZB, così la chiave API dell'indexer resta in ngPost. Il programma di download scarica i post.
- **Vedi contenuto**: salva il file NZB e lo apre nella pagina [Strumenti NZB](09c-nzb-tools.md), per vedere file, dimensioni e password prima di scaricare.
- **Salva l'NZB**: i file vengono salvati nella cartella indicata (**Cambia...** per sceglierne un'altra). Con **Apri dopo il salvataggio** si aprono con il programma del tuo computer per i file `.nzb`.
- **Controlla disponibilità...**: prima di scaricare, i tuoi server (pagina Server) vengono interrogati per sapere se gli Articles ci sono ancora. L'indexer lo conta come un download.

## Ricerche salvate

**Salva questa ricerca** conserva il testo, l'indexer, la categoria e i filtri. Una ricerca salvata viene ricontrollata ogni poche ore **finché il programma è aperto** (ogni 6 ore di base, da 1 a 24: **Controlla le ricerche salvate ogni**). Ogni controllo costa **una richiesta su ogni indexer**. Quando compaiono post nuovi ricevi un avviso e un numero accanto a Cerca nella barra a sinistra; i post nuovi sono in grassetto ("Nuovi dall'ultima volta"). Non viene scaricato né inviato nulla da solo: quello è il lavoro di Sonarr e Radarr.

Apri, **Controlla ora**, rinomina o rimuovi una ricerca salvata dall'elenco **Ricerche salvate**.

## Cronologia delle ricerche

Le ultime 50 ricerche vengono suggerite mentre scrivi. In **Impostazioni** puoi disattivarle e svuotare l'elenco. Sono salvate in un file a parte (`ngPost_search_history.json`) che non viene mai esportato con le impostazioni.

Vedi anche [File NZB](09-nzb-files.md) e [Strumenti NZB](09c-nzb-tools.md).
