# Strumenti NZB

La pagina **Strumenti NZB** lavora sui file NZB: vedere cosa contengono, cambiare titolo e password, unirli, dividerli e togliere i file doppi.

Scegli i file NZB con **Aggiungi file NZB...** oppure trascinali sulla pagina. L'NZB che apri **non viene mai modificato**: ogni risultato è un **nuovo file accanto all'originale**, e un file esistente non viene mai sovrascritto (al nome si aggiunge un numero). Un file NZB trascinato su un'altra pagina del programma (non su Quick Post, Guided Post e Cronologia, che lo usano a modo loro), o aperto con ngPost (doppio clic, **Apri con**), si apre anche qui.

## Contenuto

I file dell'NZB con la loro dimensione e il numero di Articles; sopra la tabella ci sono il titolo, la password e i newsgroup.

## Titolo e password

Il titolo e la password sono scritti nell'intestazione dell'NZB. Cambiali, oppure lascia vuoto un campo per toglierlo, e premi **Salva come nuovo NZB**: il file è `nome_edited.nzb`.

## Unisci

**Unisci i file NZB dell'elenco** mette tutti i file NZB dell'elenco in uno solo: `nome_merged.nzb`. Il titolo e la password sono quelli del primo. **Togli i file che sono doppi** (attivo di base) tiene un solo file tra quelli identici.

## Dividi

**Dividi l'NZB selezionato** lo taglia in più file NZB: `nome_part1.nzb`, `nome_part2.nzb`... Scegli un numero massimo di file in una parte, una dimensione massima, o tutti e due: una parte si chiude appena si raggiunge un limite. Un file non viene mai tagliato. La finestra dice quanti file NZB otterrai, e il titolo di ogni parte riceve *(part 1/3)*.

## File doppi

**Trova** cerca nell'NZB selezionato i file che sono doppi: stesso nome e stessi Articles. Con **Anche i file con lo stesso nome e la stessa dimensione ma altri Articles** trova anche un file che è stato postato di nuovo. Il primo file di ogni gruppo viene tenuto; spunta quelli che vuoi togliere e premi **Salva senza i file spuntati**: `nome_nodup.nzb`.

## Verifica

**Verifica** controlla i file che hai scaricato con il file SFV del post (vedi [File NZB](09-nzb-files.md)). Scegli il file SFV con **Scegli SFV...** o trascinalo sulla pagina, controlla la cartella con i file scaricati (per impostazione predefinita è la cartella del file SFV, cambiala con **Scegli cartella...**) e premi **Verifica i file**.

Il CRC32 di ogni file viene calcolato e confrontato con il file SFV. La tabella mostra per ogni file **OK**, **Diverso** (il file è danneggiato o incompleto: appoggia il mouse per vedere il CRC32 atteso e quello trovato) o **Mancante**. Alla fine una riga dice quanti file sono corretti. **Ferma** interrompe il controllo. Non viene cambiato nulla; per riparare un file diverso servono i file par2. Un nome di file nel file SFV che cerca di uscire dalla cartella non viene mai letto.

## Da sapere

- Dopo ogni modifica i numeri nei subject (`[1/10]`, `[2/10]`...) vengono riscritti, così SABnzbd e NZBGet mostrano il conteggio giusto.
- Per controllare che gli Articles di un NZB siano ancora sul server, vedi [File NZB](09-nzb-files.md).
