# Fork MzTechnology97 — piano di sviluppo

[English](ROADMAP.md) · **Italiano**

Stato: 2026-12-18. Obiettivo: ELEGOO H1 HT, SPA001-MB V1.2, GD32F303VET6; ESP8266 Wemos D1 Mini preferito per la prima installazione, ESP32-C3 supportato a sua volta. Questo è un fork sperimentale, non un prodotto certificato per la sicurezza.

## Stato e fonte di verità

- **Pubblicato:** codice committato su `feature/esphome-remote`, l'unico ramo di questo fork; non è una versione stabile da elettrodomestico.
- **WIP:** modifiche locali o implementazione parziale; non pronto per l'installazione.
- **Pianificato:** solo specifica.
- **Validato:** distinguere test unitari, emulatore, validazione YAML, build e test su hardware reale. Primi risultati fisici: [prove su un asciugatore reale](installation.it.md#prima-prova-reale). L'updater ha portato un asciugatore reale da R7 a R10 via Wi-Fi.
- La base è la Beta 0.21 originale. Mantenere l'attribuzione all'originale e la licenza MIT. Non confondere le versioni originali con le build del fork.

## Tappe

| Revisione | Ambito | Stato |
| --- | --- | --- |
| R1 | Telemetria/controllo UART con CRC, API nativa ESPHome, ESP32-C3 e D1 Mini | Pubblicato: e07114b, 81861b5 |
| R2 | Protocollo 2, priorità di stop, permesso locale, programmi atomici, parametri ventola/rotazione, umidità/energia/diagnostica, YAML comune | Pubblicato: 1ed8c3a |
| R3 | Permesso persistente, rotazione disattivata di default, interruttore indipendente, ripristino del ciclo interrotto, display economy | Pubblicato; build pulita, test unitari e dell'emulatore superati; validazione fisica in attesa |
| R4 | Climate, gestione dei profili con nome, scatola nera, rifiniture di diagnostica/energia | Climate implementato, test software superati; il resto è pianificato |
| R5 | Asciugatura adattiva, programmazione e notifiche | Pianificato |
| R6 | Aggiornamento del firmware GD32 sulla UART esistente, entità Update di Home Assistant | Implementato; test dell'emulatore e test software end-to-end superati; validazione fisica in attesa |
| R7 | Nessun limite da remoto, mantenimento in stampa, conservazione intelligente, stato Wi-Fi sul display | Implementato; test software superati; prima prova fisica fatta, qualifica in attesa |
| R8 | Modifica di temperatura e durata durante un ciclo, sblocco della temperatura mantenuto dopo un riavvio | Installato su un asciugatore reale; le nuove funzioni richiedono ancora una prova fisica |
| R9 | Velocità fissa della ventola durante un ciclo | Funziona su un asciugatore reale: circa 7000 giri/min al 100%, camera a circa 67 °C con obiettivo di 90 °C |
| R10 | Prese d'aria a intervalli durante l'asciugatura | Funziona su un asciugatore reale: camera più calda di soli 0,6 °C circa; effetto sull'asciugatura non misurato |
| R11 | La pagina About cita l'autore originale e questo fork; documentazione in inglese e italiano | Test software superati; installato sull'asciugatore via Wi-Fi tramite il D1 Mini il 18 dicembre 2026 (circa 8 minuti, impostazioni conservate) |
| R12 | 13 materiali predefiniti in più: PLA-CF, PETG-CF, PCTG, PVB, HIPS, PBT, ABS-GF, ASA-CF, PC-ABS, PET-CF, PA6-CF, PA12-CF, PPA-CF; modalità dell'asciugatore come preset della scheda Dryer; entità duplicate tolte | Test software superati; installato sull'asciugatore via Wi-Fi tramite il D1 Mini il 18 dicembre 2026 (circa 8 minuti, impostazioni conservate) |
| R13 | Smart storage per materiale: livello di umidità, tempo e temperatura di ogni materiale; select in Home Assistant con Off, By material e livelli fissi | Test software superati; installato sull'asciugatore via Wi-Fi tramite il D1 Mini il 18 dicembre 2026 (circa 11 minuti, impostazioni conservate); By material attivato, nessun avvio automatico ancora visto |
| R14 | Fine a umidità per materiale: ogni preset predefinito si ferma dopo almeno 4 ore al suo livello di umidità, altrimenti dopo 8 ore; il livello compare sulle schede dei preset. Home Assistant: scheda dell'asciugatore per il Marketplace di Home Assistant (HACS) e package della stampante collegata | Test software superati; pubblicata come release su GitHub; installata sull'asciugatore via Wi-Fi tramite il D1 Mini il 18 dicembre 2026 (circa 8 minuti, impostazioni conservate); un ciclo che si ferma al suo livello di umidità non è ancora stato visto |
| Scheda 1.2.1 | Scheda dell'asciugatore per Home Assistant: asciugatore vettoriale animato (la bobina gira con la rotazione attiva, dettagli arancioni durante il riscaldamento), stato, pulsanti della fase attuale, programma, stampante collegata, aggiornamento dell'asciugatore; installata dal Marketplace di Home Assistant (HACS), con un pulsante My Home Assistant da un clic nel README e nella guida della scheda | Pubblicata come [card-1.2.1](https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware/releases/tag/card-1.2.1); installata dal Marketplace il 18 dicembre 2026; animazioni viste su un asciugatore vero durante un'asciugatura con rotazione continua; il pulsante apre la pagina della scheda nel Marketplace di un Home Assistant vero |
| R15 | Correzioni dalla [revisione di R14](REVIEW-2026-12-18.it.md): una riga seriale lunga rimasta da un aggiornamento finito non può più uscire dallo storico dei messaggi; accendere Smart storage da Home Assistant richiede Consenti avvio remoto, come un avvio remoto (spegnerlo è sempre possibile); controllo completo del file di aggiornamento prima della build del D1; controlli più severi della telemetria nel gateway | Test software superati (build ARM, unitari, touchscreen, emulatore, gateway, ESPHome); pubblicata come release su GitHub; installata sull'asciugatore via Wi-Fi tramite il D1 Mini il 19 dicembre 2026 (circa 8 minuti, impostazioni conservate); il consenso per Smart storage non è ancora stato provato sull'asciugatore |
| R16 | Integrazione con PrintBuddy e flussi avanzati opzionali | Pianificato |

I numeri sono tappe proposte, non date di rilascio. Le dipendenze e i test hardware hanno la precedenza.

## R1 — base di partenza (pubblicato)

- [x] UART bidirezionale su PA13/PA14, 9600 8N1; framing CRC16, ID, conferme, timeout, deduplicazione dell'ultimo ID.
- [x] Avvio, pausa, ripresa, stop; temperatura obiettivo, durata, obiettivo/mantenimento RH, indice del profilo, modalità di rotazione.
- [x] Temperature reali, umidità, ventola, riscaldatore, coperchio, stati/guasti delle prese d'aria, fase e tempo rimanente.
- [x] API nativa ESPHome cifrata, Wi-Fi, OTA ESP; configurazioni per le schede ESP32-C3 e D1 Mini.
- [x] Build ARM ed ESP iniziali, test del parser e dell'emulatore riportati come riusciti a R1.
- [ ] Validazione fisica di UART, alimentazione, isolamento, carico Wi-Fi e sicurezza.

## R2 — robustezza e telemetria (pubblicato)

- [x] Priorità allo STOP; nessuna cancellazione da remoto dei guasti termici.
- [x] Autorizzazione locale dal touchscreen per l'avvio da remoto (R2 solo in RAM).
- [x] Rilevamento del protocollo 2; azione PROGRAM atomica dell'API nativa; rilettura dello stato non ottimistica.
- [x] Duty manuale della ventola solo da fermo/in pausa normale; velocità e cicli di rotazione; nomi dei materiali e slot salvati numerati.
- [x] Contatori UART di invalidi/persi/overflow/interruzioni TX; conteggio telemetria non valida, RSSI e uptime dell'ESP.
- [x] Punto di rugiada, umidità assoluta, tempo all'obiettivo; potenza nominale del PTC e stima dell'energia solo in RAM.
- [x] YAML locale comune condiviso da entrambe le schede.
- [x] Build ARM, test unitari/emulatore, entrambe le configurazioni YAML validate. Compilazione ESP lasciata di proposito a Home Assistant per R2 e successive.
- [ ] Validare su un apparecchio reale le letture dei sensori, gli interblocchi e la sincronizzazione.

## R3 — comportamento richiesto dall'utente (pubblicato, sperimentale)

- [x] Implementato: il permesso di avvio da remoto, salvato nel journal, sopravvive a riavvio di ESP/GD32, interruzione di corrente, STOP e guasto; il blocco di sicurezza resta indipendente.
- [x] Implementato: la rotazione è disattivata di default, inclusa la migrazione della vecchia configurazione; interruttore HA separato, ricorda la preferenza intervallo/continuo, OFF con STOP/completamento normale.
- [x] Implementato: un vero reset all'accensione riprende il ciclo a tempo interrotto salvato anche con avvio da fermo su Off o con un altro preset di avvio; il tempo senza alimentazione non viene contato; conserva il conto alla rovescia e i controlli sicuri di sensori/coperchio.
- [x] Implementato: protocollo 3 e compatibilità del gateway con il protocollo 2; test unitari e validazione della configurazione YAML.
- [x] Una ricostruzione ARM pulita in una cartella di build separata ha corretto le precedenti regressioni dell'emulatore; la suite completa di emulazione hardware è passata, compresi il salvataggio dei profili e la ventola manuale.
- [ ] Verificare sul dispositivo la persistenza dei checkpoint, i tagli di corrente, le cause di reset, l'esclusione di pausa manuale/guasto/non-stop, il comportamento da fermo e la rotazione dal vivo.
- [ ] Preferenze di rotazione per materiale (opzionali, separate dall'attivazione esplicita); l'implementazione attuale salva modalità/velocità/cicli globali, non la rotazione dei singoli profili.
- [x] I test unitari verificano che i cicli fermati con avvio da fermo su Off non ripartano automaticamente. Mantenere l'impostazione separata dell'avvio da fermo dell'originale; lasciarla su Off per il solo ripristino.
- [ ] Validazione fisica del taglio di corrente dopo STOP e completamento.

### Display economy (R3 pubblicato)

- [x] Implementato: modalità di risparmio della retroilluminazione salvata nel journal, disattivata di default; Settings > Screen timeout e interruttore HA Display economy.
- [x] Implementato: DISPLAY 0/1 e telemetria CRC disp_econ/backlight, rilevamento delle capacità, rilettura dello stato reale; vale per D1 Mini ed ESP32-C3.
- [x] Implementato: il tocco riaccende lo schermo per 30 secondi; il primo tocco viene consumato; avvio, conto alla rovescia, coperchio/guasto, errori di archiviazione e diagnostica mantengono la priorità di schermo acceso già esistente.
- [x] Build ARM pulita, test su host (persistenza, tocco/priorità degli avvisi, parser), suite completa dell'emulatore e entrambe le configurazioni YAML validate. Superato anche un test aggiuntivo PD13 dell'emulatore per la modalità economy: sospensione, risveglio per guasto, conferma e 30 secondi di inattività.
- [ ] Verificare sulla scheda reale che la retroilluminazione sia sul ramo a 3,3 V e misurare corrente/temperatura del regolatore e tensione transitoria sotto carico Wi-Fi. Non dare per scontato che spegnere la retroilluminazione lasci abbastanza margine di corrente.
- [ ] Ottimizzazione opzionale successiva: validare sospensione/risveglio dell'LCD e ridisegno specifici del controller, evitare il rendering inutile mentre è spento senza ritardare il ciclo di sicurezza. L'implementazione attuale spegne solo la retroilluminazione LED; logica LCD e touch restano alimentati.

## R4 — Home Assistant più ricco e diagnostica (in corso)

- [x] Entità Climate nativa (solo ESPHome, nessun nuovo firmware dell'asciugatore necessario; provata contro l'asciugatore emulato) che rappresenta setpoint, temperatura reale e attività dell'asciugatore; nessun anello di riscaldamento indipendente, nessun avvio implicito dal cambio di setpoint, avvio/arresto espliciti e protetti.
- [ ] Elencare/creare/modificare/eliminare profili con nome via UART; ID degli slot stabili, nomi limitati, aggiornamenti atomici, intervalli validati, nessuna modifica imprevista del ciclo attivo. Le preferenze di rotazione per materiale, se presenti, non devono mai aggirare l'attivazione globale.
- [ ] Scatola nera del firmware: anello di eventi limitato, sequenza/uptime/causa del reset, istantanee dei guasti, esiti dei comandi remoti, avvio/fine/ripristino del ciclo, deduplicazione. Riutilizzare il journal dei guasti esistente; calcolare la durata della flash. Lettura paginata degli eventi tramite ESPHome.
- [ ] Contatori di funzionamento: riscaldatore, ventola, motore della bobina, prese d'aria; conteggi di reset/ripristino; esporre diagnostica e notifiche di guasto in HA.
- [ ] Migliorare la persistenza e la gestione del reset della stima dell'energia; distinguere la stima dalla potenza misurata, misuratore di potenza esterno opzionale.
- [ ] Migliorare la gestione delle entità non aggiornate e la segnalazione di capacità/versione del protocollo; ID dei comandi robusti tra le riconnessioni, semantica esplicita delle conferme.

## R5 — modalità di asciugatura (pianificato)

- [ ] Asciugatura adattiva: usare gli andamenti di RH/umidità assoluta/punto di rugiada e la qualifica della temperatura, esposizione minima e massima specifica per materiale, validità dei sensori, stato della ventilazione; le letture dell'aria non misurano direttamente l'umidità della bobina.
- [x] Modalità di mantenimento: implementata in R7 come mantenimento in stampa e conservazione intelligente.
- [ ] Notifiche HA e flussi programmati/di preriscaldamento con autorizzazione locale; nessun avvio alla semplice riconnessione. Validare separatamente prima di abilitare l'automazione senza supervisione.

## R6 — aggiornamento GD32 via Wi-Fi (implementato, sperimentale)

Vedi [aggiornamento remoto](remote-firmware-update.it.md) e [integrazione con Home Assistant](home-assistant.it.md). L'aggiornamento usa i fili UART esistenti al posto di SWD e NRST; i motivi sono nel primo documento.

- [x] R6.1 blocco di avvio permanente da 2 KB: decomprime un'immagine confermata, riprende dopo un'interruzione di corrente, non viene mai riscritto via UART. Loader e journal sono fuori da ogni intervallo di scrittura.
- [x] R6.2 immagine: LZ4, magic di scheda e formato, numero di build, CRC-32; `make release` la colloca nel componente ESPHome. Nessuna firma, perché l'immagine viaggia solo dentro il firmware ESPHome.
- [x] R6.3 ricevitore dell'asciugatore: fermo sulla Home, permesso locale, sensore valido e riscaldatore a 50 °C o meno; timeout e STOP.
- [x] R6.4 componente ESPHome `h1ht_updater` con entità Update separata, avanzamento, installazione manuale, motivo del blocco ed esito.
- [x] R6.5 iniezione di guasti in emulazione: tagli di corrente durante la decompressione, immagini corrotte e incomplete, blocchi persi e danneggiati, trasferimento abbandonato.
- [x] I file YAML delle schede caricano la configurazione condivisa da GitHub, quindi a Home Assistant basta un file. Non falliscono più la compilazione con le versioni attuali di ESPHome (il valore locale `rh` nascondeva il sensore `rh`).
- [x] Test dell'interfaccia adattati ai default di rotazione di R3; fallivano da R3.
- [x] Pulsante **Reinstall dryer firmware**, per provare o riparare il percorso di aggiornamento senza una build più recente.
- [ ] R6.6 qualifica hardware supervisionata: vedi l'elenco nel documento sull'aggiornamento. Mai installare o avviare il calore in automatico dopo un aggiornamento.

## R7 — controllo remoto completo e conservazione (implementato, sperimentale)

Comportamento: [integrazione con Home Assistant](home-assistant.it.md).

- [x] Ogni funzione del display disponibile da remoto, fino a 100 °C; protezioni fisiche e conferma locale dei guasti mantenute.
- [x] Mantenimento in stampa per materiale, fino all'arresto.
- [x] Conservazione intelligente: cicli automatici limitati quando l'umidità della camera sale.
- [x] Pagine del display per entrambi, icona Wi-Fi e pagina del modulo Wi-Fi.
- [x] Test unitari, del display e dell'emulatore; vera configurazione ESPHome provata contro l'asciugatore emulato.
- [x] Prima prova sull'apparecchio: installazione da microSD, telemetria, avvio da remoto, pagina Wi-Fi e i primi minuti a 85 °C.
- [ ] Prove supervisionate sull'apparecchio: oltre 85 °C, mantenimento lungo, soglie di conservazione e letture reali di umidità.

## R16 — PrintBuddy (pianificato)

- [ ] Esporre a PrintBuddy uno stato stabile dell'asciugatore, associare materiali e prontezza, notifiche, programmi approvati dall'utente.
- [ ] Integrazione/API locale opzionale; mantenere autonoma la sicurezza del GD32 ed evitare di creare una seconda fonte di verità per il controllo.
- [ ] Valutare contributi all'originale dove opportuno.

## Regole di sviluppo e rilascio

Compilare il GD32 sul PC di sviluppo Windows/WSL, eseguire `make test package`, eseguire i test hardware Unicorn con ELF/nm corrispondenti e validare entrambe le configurazioni YAML di ESPHome. Il proprietario compila e flasha ESPHome da Home Assistant Device Builder; non generare binari ESP se non richiesto esplicitamente. Usare segreti fittizi solo per la validazione; non committare mai segreti Wi-Fi/API/OTA né chiavi di firma. Pubblicare le modifiche sul ramo feature fino alla revisione. Una build riuscita non è una qualifica hardware. Nessun flash né operazione sull'apparecchio come parte degli aggiornamenti della documentazione.
