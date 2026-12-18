# Aggiornamento del firmware dell'asciugatore via Wi-Fi

[English](remote-firmware-update.md) · **Italiano**

Dalla R6 l'ESP aggiorna il firmware dell'asciugatore tramite i fili UART che già usa. Non servono SWD, NRST né altri fili aggiuntivi, e funziona anche un isolatore UART unidirezionale. Il primo aggiornamento su un asciugatore reale, da R7 a R8 il 17 dicembre 2026, è durato 8 minuti e 20 secondi e ha conservato le impostazioni; R9 e R10 sono seguiti allo stesso modo. Mancanza di corrente e trasferimenti danneggiati sono provati solo nell'emulatore.

## Uso

Guida passo passo con foto: [installation.it.md](installation.it.md).

1. Installa una volta il pacchetto R6 o successivo da microSD. Il firmware più vecchio non può ricevere aggiornamenti via UART, e il pacchetto su microSD resta la via di recupero.
2. Installa il firmware ESPHome che contiene il componente di aggiornamento. Vedi [configurazione di ESPHome](../esphome/README.it.md).
3. Sull'asciugatore, attiva Settings > Experimental > UART e conferma il riavvio. Controlla che Allow remote start, nella stessa pagina, sia attivo. Un'installazione da microSD può azzerare l'impostazione UART.
4. Prova il percorso una volta, sotto controllo: premi **Reinstall dryer firmware** in Home Assistant. Rinvia la versione inclusa anche se l'asciugatore ce l'ha già. Il numero di build non può dimostrare questa installazione; lo schermo deve restare spento per circa 15 secondi.
5. Per una build più recente, apri **Dryer firmware** e premi Install. Calcola circa 8 minuti.

L'immagine dell'asciugatore fa parte del firmware ESPHome. Per una release successiva dell'asciugatore, premi prima Update in ESPHome Device Builder; poi l'entità Update propone la nuova build dell'asciugatore. Non si installa nulla in automatico e dopo un aggiornamento non parte nessun ciclo di asciugatura.

**Da dove arrivano gli aggiornamenti.** Home Assistant prende il firmware dell'asciugatore da questo repository, [MzTechnology97/elegoo-h1-ht-custom-firmware](https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware): i file delle schede caricano `h1ht_updater`, con dentro `firmware.ota`, dal branch `feature/esphome-remote`. Ogni release sostituisce quel file, quindi la prossima Install in Device Builder porta la nuova build dell'asciugatore. La stessa build è anche nella [pagina Releases](https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware/releases): il pacchetto per la microSD, l'immagine `.ota` e il `.bin`, con i loro SHA-256.

L'asciugatore accetta un aggiornamento solo a riposo, con l'avvio da remoto consentito, un sensore del riscaldatore valido e un riscaldatore a 50 °C o meno, perché durante l'installazione la ventola si ferma.

## Come funziona

| Flash | Uso |
| --- | --- |
| `0x08000000`, 32 KB | Loader originale da microSD, mai scritto |
| `0x08008000`, 2 KB | Blocco di avvio, mai scritto da un aggiornamento via UART |
| `0x08008800`, fino a `0x08047000` | Applicazione |
| `0x08047000`, 4 KB | Giornale delle impostazioni, mai scritto da un aggiornamento |
| `0x08048000`, 224 KB | Area di appoggio per l'immagine compressa |

1. L'applicazione in esecuzione cancella l'area di appoggio e vi memorizza l'immagine compressa con LZ4. Il firmware installato non cambia, quindi questa fase può fallire o interrompersi in qualsiasi momento.
2. Con INSTALL l'asciugatore controlla il CRC-32 dell'intestazione e dei dati compressi, segna l'immagine come confermata, salva le impostazioni e si riavvia.
3. Il blocco di avvio decomprime l'immagine sopra l'applicazione, ne controlla il CRC-32 e la segna come completata. Le uscite restano nello stato di reset e lo schermo resta spento per circa 15 secondi.
4. Se manca la corrente durante la fase 3, il blocco di avvio riprende la decompressione alla prossima accensione.

L'applicazione non compressa non entra due volte nella flash, quindi non c'è un ritorno automatico alla versione precedente. Se una release installata correttamente ma difettosa non parte, ripristina l'asciugatore da microSD.

### Immagine

`make release` scrive `esphome/components/h1ht_updater/firmware.ota`: dieci parole a 32 bit little-endian (magic con scheda e formato, byte compressi, CRC dei dati compressi, byte dell'immagine, CRC dell'immagine, build, CRC dell'intestazione, conferma, avvio, completamento), poi un blocco LZ4. Le ultime tre parole nel file valgono `0xFFFFFFFF`; le programma l'asciugatore. Il numero di build è il numero della release, R14 = 14. Aumentalo in `firmware/version.hpp` a ogni release.

### Protocollo

| Riga | Significato |
| --- | --- |
| `@<id>,UPDATE,<total bytes>*<CRC16>` | Apre una sessione e cancella l'area di appoggio |
| `#<offset>,<base64 of up to 192 bytes>*<CRC16>` | Un blocco |
| `@<id>,INSTALL,0*<CRC16>` | Controlla, conferma e riavvia |
| `%<status>,<next offset>*<CRC16>` | Risposta dell'asciugatore: 0 ricezione, 1 installazione, 2 immagine rifiutata |

Un UPDATE rifiutato viene segnalato nella telemetria con il solito `ack_code`. La telemetria si ferma durante una sessione. La risposta indica sempre il prossimo offset richiesto, quindi blocchi persi, danneggiati o ripetuti si correggono da soli. Una sessione termina dopo 10 secondi di silenzio o con STOP. La telemetria riporta la build installata come `fw_build`.

### Fiducia

L'immagine non è firmata. Arriva all'asciugatore solo dentro il firmware ESPHome, protetto dalla password OTA di ESPHome e dall'API cifrata, e compilato da questo repository. I CRC rilevano i danni, non le manomissioni: chiunque possa flashare l'ESP o raggiungere i fili UART può installare un firmware sull'asciugatore. Tieni entrambi lontani da reti non fidate.

### Perché non SWD

Il progetto precedente usava l'ESP come programmatore SWD. Richiede un filo NRST, un isolatore bidirezionale e blocca il controller mentre le sue uscite possono essere attive. Il percorso UART evita tutti e tre i problemi. SWD resta il modo per riparare il loader o il blocco di avvio.

## Verifica

Superato via software:

- Blocco di avvio: installazione, ripresa dopo cinque interruzioni di corrente, immagini danneggiate, non confermate e vuote.
- Lato asciugatore: rifiuto senza permesso, con riscaldatore caldo o con dimensione errata; sessione abbandonata; STOP; blocchi danneggiati, ripetuti e anticipati; trasferimento e installazione completi.
- Il vero componente ESPHome contro il firmware dell'asciugatore emulato, comprese risposte perse, fino alla nuova build riportata nella telemetria.

Fatto su un asciugatore reale: la prima installazione da microSD, l'avvio tramite il blocco di avvio e aggiornamenti completi con il carico reale del Wi-Fi e la UART software del D1 Mini (da R7 a R10), con le impostazioni conservate.

Ancora da verificare sull'hardware:

- [ ] Il loader originale da microSD funziona ancora dopo un aggiornamento Wi-Fi.
- [ ] Interruzioni di corrente durante il trasferimento e durante l'installazione.
- [ ] Uscite di riscaldatore, ventola e motore mentre gira il blocco di avvio.
- [ ] Ripristino da microSD dopo un aggiornamento Wi-Fi.
