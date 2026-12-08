# Newsgroup

I newsgroup sono i luoghi di Usenet in cui vengono postati i tuoi articoli. Si impostano in **Impostazioni**, categoria **Post**, scheda **Newsgroup**.

## Il riquadro dei gruppi

Ogni newsgroup è una piccola "etichetta":

- Scrivi un nome e premi **Invio**, **Tab**, virgola o spazio per aggiungerlo.
- Mentre scrivi, viene suggerita una breve lista di gruppi comuni.
- Clicca sulla **×** di un'etichetta, oppure premi **Backspace** nel riquadro vuoto, per rimuoverla.
- Un nome non valido (per esempio senza un punto) è mostrato in rosso.

Un nome valido ha lettere minuscole, cifre, `+`, `_` o `-`, separate da punti, per esempio `alt.binaries.test`.

## Ricerca sul server

Mentre scrivi in una casella dei gruppi, dopo almeno 3 lettere e una breve pausa, ngPost chiede al tuo **primo server attivo** (non uno di riserva) solo i gruppi che contengono quello che hai scritto (`LIST ACTIVE *testo*`). L'elenco intero del server non viene mai scaricato. I gruppi trovati (50 al massimo) si aggiungono ai suggerimenti, accanto ai preferiti e ai gruppi più usati. Al server vanno solo le lettere e i segni di un nome di gruppo.

Se il server non permette il comando, un messaggio lo dice una volta e quel server non viene più interrogato fino al riavvio del programma. Dopo un errore di connessione o di login non viene più interrogato per un minuto. Gli altri suggerimenti continuano a funzionare.

## Preferiti

Clicca la stella di un gruppo per renderlo preferito (clicca di nuovo per toglierlo). I preferiti compaiono per primi nei suggerimenti, in ogni riquadro dei gruppi. Il pulsante con la stella a destra del riquadro li elenca: cliccane uno per aggiungerlo al riquadro o per toglierlo. Sono salvati nel file di configurazione (chiave `favorite_groups`).

## I gruppi di un solo post

Quick Post e Post automatico hanno il loro riquadro **Newsgroup**. Se è vuoto mostra i gruppi delle Impostazioni, che vengono usati. Riempilo per postare in altri gruppi senza cambiare le Impostazioni; un profilo può ricordare questi gruppi. Il menu "Dove vanno i post" delle Impostazioni vale anche per loro.

## Controlli prima di postare

ngPost non avvia un post se non c'è alcun newsgroup, o se uno di essi non è valido. Il messaggio ti dice di correggerli in Impostazioni.

## Dove vanno i post

Quando hai più gruppi, il menu accanto al riquadro sceglie dove va ogni articolo:

- **Tutti i gruppi in ogni post** (predefinito): ogni articolo viene postato in tutti i gruppi.
- **Un gruppo casuale per ogni post**: ogni post va in un gruppo della lista, scelto a caso.
- **Un gruppo casuale per ogni file**: ogni file va in un gruppo scelto a caso. Richiede l'opzione **offuscamento degli articoli** (in Privacy).

Usa un gruppo di prova come `alt.binaries.test` mentre impari. Per i post veri usa i gruppi che il tuo provider e la comunità si aspettano.
