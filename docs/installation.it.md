# Installazione: firmware, D1 Mini e Home Assistant

[English](installation.md) · **Italiano**

Dettagli tecnici dell'aggiornamento: [remote-firmware-update.it.md](remote-firmware-update.it.md).

**Stato:** su un asciugatore vero funzionano l'installazione da microSD, il collegamento del D1 Mini, i dati in Home Assistant e gli aggiornamenti via Wi-Fi ([risultati](#prima-prova-reale)). Sul tuo, la fase 4 serve a verificarlo.

## In breve

- La **prima** installazione si fa per forza da microSD: il firmware originale non sa ricevere aggiornamenti dal D1 Mini.
- Poi si aggiorna da Home Assistant, in circa 8 minuti, senza aprire nulla.
- La microSD resta il modo per recuperare l'asciugatore se una versione non parte. Non esiste il ritorno automatico alla versione precedente.

## Cosa serve

- [ ] Chiave a brugola da 2,5 mm.
- [ ] microSD SDHC da 4 a 32 GB, formattata FAT32. Nella prova una da 2 GB è stata ignorata, una da 32 GB ha funzionato.
- [ ] Un Wemos D1 Mini (ESP8266) già attivo in Home Assistant con [elegoo-h1-ht-d1-mini.yaml](../esphome/elegoo-h1-ht-d1-mini.yaml). Vedi la [configurazione ESPHome](../esphome/README.it.md).
- [ ] Multimetro, 4 fili corti con connettore femmina da 2,54 mm, 2 resistenze da 1 kΩ, condensatori da 470 µF e 100 nF.
- [ ] Il pacchetto `ELEGOO_H1_HT_Beta_0.21_Remote-R15.zip`. Si scarica dalla [pagina Releases](https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware/releases), oppure si crea con `make package` (vedi il [README](../README.it.md#compilare-dal-sorgente)) e finisce in `firmware/build/`.
- [ ] Il pacchetto originale ELEGOO v1.2.5, da tenere per tornare indietro: [guida ELEGOO](https://wiki.elegoo.com/en/filament-dryer/h1-ht/firmware-update-guide).

## Fase 1: prima installazione da microSD

1. Sul display, in **Settings > About**, controlla che ci sia **v1.2.5**. Se è diversa, installa prima quella.
2. Copia `ELEGOO_DryerBox.bin` dal pacchetto nella cartella principale della microSD vuota. Non rinominarlo.
3. Togli la bobina, spegni e **stacca la spina**.
4. Appoggia l'asciugatore su un fianco, togli le quattro viti del coperchio inferiore e solleva piano la parte davanti del vassoio interno. Lo slot è in alto, dietro il display. Attento ai cavi.
5. Inserisci la microSD con i contatti verso il display, fino al clic. Richiudi.
6. Rimettilo in piedi e accendi. L'aggiornamento parte da solo: **non spegnere e non togliere la scheda** finché non si riavvia.
7. In **Settings > About** deve comparire **Beta 0.21-R15**, con entrambi gli autori.

L'installazione da microSD può cancellare impostazioni e profili: segnati prima quelli che ti servono.

![Pagina About](images/about.png)

## Fase 2: collegamento del D1 Mini

Va riaperto comunque per togliere la microSD: collega i fili in questa occasione, sempre **con la spina staccata**. Il D1 Mini prende dati e alimentazione dal connettore a 6 pin in alto a sinistra della scheda SPA001-MB V1.2.

**Prima di montarlo**, aggiorna il D1 Mini da ESPHome: deve già contenere il pulsante **Reinstall dryer firmware**.

![Schema dei collegamenti](images/d1-mini-wiring.svg)

Un montaggio reale, con D1 Mini V4. I colori sono quelli di questo montaggio: rosso 3V3, nero GND, bianco CLK, verde DIO.

| Collegamenti | Connettore sulla scheda |
| --- | --- |
| ![D1 Mini collegato](images/d1-mini-connections.jpg) | ![Fili sul connettore](images/d1-mini-header.jpg) |
| **Biadesivo sul retro** | **In posizione** |
| ![Biadesivo sul retro del D1 Mini](images/d1-mini-tape.jpg) | ![D1 Mini fissato alla parete](images/d1-mini-mounted.jpg) |

Nelle foto mancano ancora il condensatore e l'isolamento dei pin liberi: aggiungili.

### Pin del connettore

Scheda vista con la scritta "SPA001-MB V1.2" dritta, connettore in alto a sinistra:

| | Sinistra | Centro | Destra |
| --- | --- | --- | --- |
| Fila verso il bordo | 5 = RST | 3 = CLK | 1 = DIO |
| Fila verso il processore | 6 = GND | 4 = GND | 2 = 3V3 |

La disposizione è letta dalle scritte in una foto: **confermala con il multimetro** (continuità, spina staccata) prima di collegare.

- [ ] I due GND, 4 e 6, suonano tra loro. È la prova di quale sia la fila giusta.
- [ ] Il pin 2 suona con la linguetta larga del regolatore `AMS1117-3.3`.
- [ ] Il pin 2 **non** suona con GND.

### Fili

| Connettore | D1 Mini |
| --- | --- |
| 2 = 3V3 | **3V3** (mai 5V) |
| 4 = GND | G |
| 3 = CLK (l'asciugatore trasmette) | D1 (GPIO5), con una resistenza da 1 kΩ in serie |
| 1 = DIO (l'asciugatore riceve) | D2 (GPIO4), con una resistenza da 1 kΩ in serie |
| 5 = RST, 6 = GND | **liberi** |

- Sulla saldatura o sul connettore vicino al D1 Mini: condensatore da 470 µF (6,3 V o più) tra 3V3 e G, rispettando la polarità, più uno da 100 nF. Assorbono i picchi del Wi-Fi.
- Le resistenze limitano la corrente se i due fili dei dati vengono scambiati.
- Fili corti, sotto i 15 cm.
- Isola il D1 Mini (guaina o scatolina) e fissalo lontano da riscaldatore, ventola e cavi di rete.

### Regole di sicurezza

- **Mai collegare la USB del D1 Mini finché è attaccato all'asciugatore.** Le due alimentazioni si scontrerebbero e la massa dell'asciugatore potrebbe non essere isolata dalla rete. Per usare la USB stacca prima il connettore.
- Con questo montaggio l'isolatore non serve, perché il D1 Mini comunica solo via Wi-Fi e resta chiuso dentro. Serve invece se lo alimenti da un'altra fonte o lo colleghi a un computer.
- Richiudi il coperchio prima di ridare corrente. Non toccare la scheda con la spina inserita.

### I 3,3 V bastano?

Probabilmente sì, ma **non è misurato**. Il D1 Mini consuma in media circa 80 mA, con picchi brevi di 300-400 mA. L'`AMS1117-3.3` è dato per circa 1 A, ma alimenta anche processore e display, e non sappiamo quanto assorbano. Se non bastassero, l'asciugatore o il D1 Mini si riavvierebbero da soli: la fase 3 lo controlla prima di usare il calore.

Facoltativo: il D1 Mini può misurare da solo i 3,3 V. Aggiungi questo sotto `sensor:` nel tuo YAML, senza collegare nulla al pin A0:

```yaml
  - platform: adc
    pin: VCC
    name: "Tensione 3,3 V"
    update_interval: 10s
```

La misura è indicativa e non vede i cali più brevi.

## Fase 3: attivazione sul display

1. **Settings > Experimental > UART**: attiva e conferma il riavvio.
2. Nella stessa pagina controlla che **Allow remote start** sia attivo (da R7 lo è già in partenza).
3. In Home Assistant controlla:
   - [ ] **Dryer UART online** acceso;
   - [ ] temperatura e umidità credibili;
   - [ ] **Dryer firmware** con versione installata **R15**;
   - [ ] **ESP invalid telemetry frames** che non cresce di continuo;
   - [ ] sul display, in basso a sinistra, l'icona Wi-Fi è verde acqua. Toccala per vedere rete, indirizzo IP e segnale.

| Sul display | Su un asciugatore vero |
| --- | --- |
| ![Impostazioni sperimentali](images/experimental.png) | ![Pagina Wi-Fi module](images/wifi-module-page.jpg) |

Se non arriva nulla, vedi la [tabella dei problemi](#se-qualcosa-va-storto). Poi lascia tutto acceso **30 minuti senza avviare cicli** e controlla l'alimentazione:

- [ ] **ESP uptime** cresce senza mai ripartire da zero;
- [ ] il display non si riavvia e non sfarfalla;
- [ ] se hai aggiunto la misura, la tensione resta tra 3,2 e 3,4 V.

Se uno di questi controlli fallisce non passare alla fase 4: vedi la tabella dei problemi.

## Fase 4: prova dell'aggiornamento remoto

Se l'asciugatore ha una versione precedente, Home Assistant propone **R15**: usa il pulsante **Installa** di **Dryer firmware** al posto di quello del punto 2. Con R15 già installato Home Assistant propone solo versioni più nuove. Per provare il percorso senza aspettarne una c'è il pulsante **Reinstall dryer firmware**, che rimanda la stessa versione.

Resta accanto all'asciugatore, con la spina raggiungibile e la camera vuota.

1. Asciugatore fermo e freddo (riscaldatore sotto 50 °C).
2. In Home Assistant, nella pagina del dispositivo Elegoo-H1-HT, premi **Reinstall dryer firmware**.
3. **Dryer firmware status** mostra "Sending firmware to the dryer". Dura circa 8 minuti; in questa fase il firmware installato non viene toccato.
4. Poi "Dryer is installing the firmware": lo schermo resta **spento per circa 15 secondi**. Non togliere corrente.
5. L'asciugatore riparte e lo stato diventa "Dryer firmware updated".

Controlla dopo il riavvio:

- [ ] lo schermo si è davvero spento e riacceso (la versione è la stessa, quindi è la prova che ha installato);
- [ ] **Settings > About** mostra Beta 0.21-R15;
- [ ] UART, Allow remote start e profili sono rimasti;
- [ ] nessun ciclo è partito e il riscaldatore è spento.

Solo dopo questa prova considera affidabile l'aggiornamento remoto.

## Fase 5: prova delle funzioni

Sempre accanto all'asciugatore, in quest'ordine:

1. Un ciclo normale a 50 °C, avviato e fermato da Home Assistant.
2. **Mantenimento stampa** (Print maintenance) per almeno un'ora: controlla che la bobina non si ammorbidisca.
3. Un ciclo a 90 °C, senza bobina. Non salire oltre: a circa 95 °C sembra scattare il termostato del riscaldatore. Se senti odori o vedi parti che si deformano, ferma e stacca la spina.
4. Per ultima la **conservazione intelligente** (Smart storage). Scalda da sola, anche quando non ci sei: attivala solo se le prove precedenti sono andate bene. Guarda l'umidità che il sensore segna a bobina asciutta e imposta una soglia più alta.

## Prima prova reale

17 dicembre 2026, da R7 a R10 con D1 Mini V4. Sono prove brevi: non dimostrano che l'asciugatore possa funzionare senza sorveglianza.

| Prova | Risultato |
| --- | --- |
| Installazione da microSD | Riuscita con una scheda da 32 GB; una da 2 GB è stata ignorata |
| Dati in Home Assistant | Temperature, umidità, ventola, sportello e prese d'aria ricevuti |
| Avvio da Home Assistant | Riuscito, ciclo continuo a 55 °C |
| Riscaldamento a 85 °C | Primi 6 minuti e mezzo: riscaldatore al massimo a 85,3 °C, camera da 36 a 56 °C, umidità dal 23% al 12,5%, nessun errore |
| Alimentazione dai 3,3 V | Nessun riavvio spontaneo del D1 Mini in circa 30 minuti (tre periodi da 8, 9 e 14), anche con il riscaldatore acceso |
| Target a 100 °C | Non raggiunto: per due volte il riscaldatore è arrivato a circa 95 °C e poi è sceso, la prima fino a 77 °C, con il calore ancora richiesto. Probabilmente scatta il suo termostato: **resta a 90 °C o meno** |
| Aggiornamento via Wi-Fi da R7 a R8 | Riuscito in 8 minuti e 20 secondi, senza toccare l'asciugatore; impostazioni conservate. R9 e R10 sono stati installati allo stesso modo |
| Ventola al 100% | Scende a circa 4500 giri, contro i 6750 al 97-99%. Da R9 il 100% viene inviato come 99%: durante il ciclo circa 7000 giri |
| Target a 90 °C con ventola al 100% | 45 minuti senza errori: camera a circa 67 °C, umidità al 9,8%, riscaldatore acceso per il 26% del tempo |
| Prese d'aria a intervalli, stesse impostazioni | 76 minuti senza errori, aperte 6 minuti ogni 30: camera in media a 68,0 °C contro 67,4 °C con le prese sempre aperte |
| Pagina **Wi-Fi module** | Mostra rete, indirizzo e segnale |
| Messaggi persi | Circa uno su cinque, per un errore nella configurazione del D1 Mini. Corretto: la perdita ogni 5 secondi è sparita anche sull'asciugatore |

Il sensore della camera sta nel condotto d'aria sotto il vassoio della bobina, prima del riscaldatore: l'aria intorno alla bobina può essere più calda di quanto segna. Vedi [Temperatura](../README.it.md#temperatura).

Da provare: 30 minuti a riposo, mantenimento stampa, conservazione intelligente e cicli lunghi.

## Aggiornamenti successivi

1. La nuova versione viene pubblicata su GitHub.
2. In **ESPHome** premi **Installa** sul D1 Mini: il firmware dell'asciugatore è contenuto in quello del D1 Mini.
3. Asciugatore fermo e freddo.
4. In Home Assistant apri **Dryer firmware** e premi **Installa**. Compare anche nella scheda della dashboard.
5. Aspetta "Dryer firmware updated" e controlla la versione.

Nulla si installa da solo e dopo un aggiornamento non parte nessun ciclo.

## Se qualcosa va storto

| Cosa vedi | Cosa significa | Cosa fare |
| --- | --- | --- |
| Nessun dato in Home Assistant | UART spenta o fili scambiati | Controlla la fase 3, poi CLK→D1 e DIO→D2 a spina staccata. Se il D1 Mini è proprio irraggiungibile, controlla 3V3 e GND |
| "Dryer offline, or its firmware is older than R6" | Firmware assente o collegamento perso | Controlla About e **Dryer UART online** |
| D1 Mini o display si riavviano da soli | I 3,3 V calano durante i picchi Wi-Fi | Spegni, stacca il D1 Mini e controlla condensatore e fili. Se continua, serve un alimentatore separato con isolatore UART |
| **ESP invalid telemetry frames** cresce ogni 5 secondi | Versione del D1 Mini precedente alla correzione | Reinstalla il D1 Mini da ESPHome via Wi-Fi |
| "Allow remote start on the dryer touchscreen first" | Manca il consenso | Fase 3, punto 2 |
| "Dryer busy" | Ciclo aperto | Ferma il ciclo |
| "Dryer too hot or sensor fault" | Riscaldatore sopra 50 °C o sensore guasto | Aspetta; se resta freddo, controlla gli errori sul display |
| "stopped answering", "ended the transfer", "rejected the image" | Trasferimento fallito, **firmware intatto** | Riprova; se si ripete controlla fili e Wi-Fi |
| Manca la corrente durante l'invio | Firmware intatto | Ricomincia |
| Manca la corrente durante i 15 secondi | Installazione a metà | Ridai corrente: riprende da sola |
| "No telemetry after the restart" | Non è ripartito, o si è perso il collegamento | Aspetta 2 minuti e guarda il display; se è morto, recupera da microSD |

**Annullare:** spegni la scheda **Dryer** durante l'invio. Dopo l'inizio dell'installazione non si può più annullare.

**Recupero da microSD:** ripeti la fase 1 con questo firmware, oppure con il pacchetto originale v1.2.5. Copia sempre i file da capo, perché l'asciugatore può modificarli. Poi rifai la fase 3.
