# Primi passi

Questa pagina ti accompagna dall'installazione al tuo primo post.

## Cosa ti serve

- Un account presso un **provider Usenet** (nome host, porta, nome utente e password).
- I file o le cartelle che vuoi postare.
- Facoltativamente, i programmi per comprimere (**7-Zip** o **RAR**) e per creare i file par2 (**ParPar** o **par2**). L'installer per Windows include già 7-Zip e ParPar.

## Il tuo primo post

Finché non sono impostati un server e un newsgroup, una barra blu in alto in Quick Post e in Post automatico ti dice cosa manca, con un pulsante che apre la pagina giusta. Scompare da sola.

1. Apri **Server**, aggiungi il tuo provider e premi **Prova connessione**. Vedi [Server e connessioni](02-servers.md).
2. Apri **Impostazioni**, categoria **Post**, scheda **Newsgroup**, e aggiungi almeno un newsgroup. Vedi [Newsgroup](03-newsgroups.md).
3. Apri **Quick Post**, premi **Seleziona file** (oppure trascina file e cartelle nella finestra).
4. Scegli le opzioni che vuoi (compressione, par2, password) e premi **Posta i file**.
5. Segui l'avanzamento in basso nella finestra e nel log. Alla fine il **file NZB** viene salvato e mostrato nel log.

Il file NZB è la "mappa" del tuo post: senza di esso nessuno può trovare gli articoli, soprattutto se usi l'offuscamento. Conservalo con cura.

## Dove si trova cosa

La barra a sinistra ha un'icona per ogni pagina (un numero mostra i post in corso, o i post nuovi delle ricerche salvate):

- **Home**: la pagina con cui si apre il programma. I numeri del giorno, il grafico della velocità totale, gli avvisi (per esempio Articles mancanti, con i pulsanti **Controlla di nuovo** e **Posta di nuovo**), i post in corso e gli ultimi post. Finché non sono impostati un server e un newsgroup mostra invece tre passi (aggiungi il server, scegli un newsgroup, posta) e un pulsante per importare una configurazione esistente. In **Impostazioni** puoi scegliere di aprire invece su **Post** (**Apri sempre la Home**).
- **Post guidato**: rispondi a poche domande e il post viene preparato per te. Vedi [Post guidato](01b-guided-post.md).
- **Quick Post**: posta subito file e cartelle.
- **Auto Posting**: scansiona o controlla delle cartelle.
- **Post**: i post in corso, con filtri per stato.
- **Cerca**: trova post su Usenet con i tuoi indexer. Vedi [Cerca](08b-search.md).
- **Strumenti NZB**: vedi, unisci, dividi e pulisci i file NZB. Vedi [Strumenti NZB](09c-nzb-tools.md).
- **Server**: i tuoi provider Usenet, gli indexer e i programmi di download.
- **Impostazioni**: opzioni di base del programma, in cinque categorie (Generale, Post, File NZB, Notifiche, Cronologia e coda).
- **Cronologia**: tutto ciò che hai postato, con le sue [statistiche](09b-statistics.md).
- **Guida**: questa sezione.

Puoi trascinare file e cartelle su qualsiasi pagina per postarli.

## Ricerca rapida

**Ctrl+K** (o il pulsante **Vai a...** in alto nella barra a sinistra) apre una finestra per saltare a una pagina, a un post, alla Cronologia o a un'azione: scrivi qualche lettera e premi Invio. Cerca in tutta la Cronologia; quando i risultati sono più delle righe, l'ultima riga li apre tutti nella pagina Cronologia.

## Aspetto e area di notifica

In **Impostazioni**, categoria **Generale**, puoi scegliere il tema (chiaro, scuro o **Segui Windows**), **Riduci le animazioni**, e mostrare un'icona nell'**area di notifica** con la velocità e un menu (Apri, **Metti tutto in pausa**, Esci). Con **Quando la finestra viene chiusa, continua nell'area di notifica** i post vanno avanti dopo che hai chiuso la finestra. Un clic sulla notifica di un post lo apre. Se avvii di nuovo ngPost mentre è già in esecuzione (nascosto nell'area di notifica, per esempio), la finestra in esecuzione torna in primo piano e la nuova copia si chiude; un file `.nzb` che le dai viene aperto negli Strumenti NZB.

## Nuove versioni

Una volta al giorno, all'avvio del programma, ngPost Deluxe chiede a GitHub se esiste una versione più recente (GitHub vede solo il tuo indirizzo IP). Se c'è, in fondo alla barra a sinistra compare il pulsante **Version X available**: cliccalo per aprire la pagina della release. Niente viene scaricato o installato da solo, e le release candidate non vengono mai segnalate.

Per disattivarlo, togli la spunta a **Cerca una nuova versione all'avvio del programma** in **Impostazioni**, categoria **Generale**, scheda **Interfaccia**. La versione da riga di comando e l'immagine Docker non fanno mai questo controllo.

## Cambiare computer o condividere una configurazione

In **Impostazioni**, categoria **Cronologia e coda**, scheda **Esporta e importa le impostazioni**, **Esporta le impostazioni...** scrive un file di testo con le impostazioni del programma, i profili, i newsgroup preferiti, le notifiche scelte e, se vuoi, i server. **Importa le impostazioni...** legge questo file su un altro computer e mostra cosa contiene prima di cambiare qualcosa.

Il file non contiene mai una password, un token, l'indirizzo di una notifica, la password fissa degli archivi o una cartella del computer. I server importati restano spenti finché non scrivi la password in **Server**. I server che hai già non vengono toccati e un profilo con lo stesso nome resta quello attuale, a meno che tu non chieda di sostituirlo. La vecchia configurazione viene conservata accanto alla nuova (`.before-import`) e ngPost si riavvia per usare le nuove impostazioni.

Da riga di comando: `--export_settings file` e `--import_settings file` (poi il programma esce).

Avanti: [Server e connessioni](02-servers.md).
