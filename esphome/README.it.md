# Gateway ESPHome e protocollo seriale

[English](README.md) · **Italiano**

Revisione firmware R14, per la scheda SPA001-MB V1.2. La scheda dell'asciugatore (GD32) continua a gestire riscaldamento, sensori, ventole, prese d'aria, motore, watchdog e sicurezza. ESPHome è solo un gateway tra rete e seriale: non servono cloud né MQTT. Questo è un firmware di sviluppo, non un prodotto certificato per la sicurezza. Non lasciare mai incustodito un riscaldatore sperimentale.

Installazione passo passo con foto: [installation.it.md](../docs/installation.it.md). Cosa mostra e cosa fa Home Assistant: [home-assistant.it.md](../docs/home-assistant.it.md).

## File

| File | Uso |
| --- | --- |
| [elegoo-h1-ht-d1-mini.yaml](elegoo-h1-ht-d1-mini.yaml) | Wemos D1 Mini (ESP8266). La scheda usata sull'asciugatore reale |
| [elegoo-h1-ht.yaml](elegoo-h1-ht.yaml) | ESP32-C3 |
| [h1ht-common.yaml](h1ht-common.yaml) | Tutto ciò che è in comune: entità, parser, comandi |
| [components/h1ht_updater](components/h1ht_updater) | Entità di aggiornamento che invia il firmware dell'asciugatore sulla UART |
| [gateway_test.py](gateway_test.py) | Pilota l'asciugatore emulato a partire dalla configurazione reale |

I file delle schede caricano `h1ht-common.yaml` e l'updater da questo repository su GitHub (ramo `feature/esphome-remote`), quindi a Home Assistant basta un solo file. Usa un file di scheda per asciugatore: entrambi usano lo stesso nome di dispositivo.

## Collegamento

| Connettore di debug dell'asciugatore | Direzione | D1 Mini | ESP32-C3 |
| --- | --- | --- | --- |
| CLK (PA14, TX dell'asciugatore) | asciugatore → ESP | D1 (GPIO5) | GPIO5 |
| DIO (PA13, RX dell'asciugatore) | ESP → asciugatore | D2 (GPIO4) | GPIO4 |
| GND | | G | GND |
| 3V3 | | 3V3 (solo D1 Mini, vedi sotto) | |

9600 baud, 8N1, livelli a 3,3 V. Lascia liberi RST e il secondo GND.

- **D1 Mini dentro l'asciugatore:** può prendere i 3,3 V dal connettore e restare chiuso all'interno, senza isolatore e **mai con l'USB collegata**. La capacità di questa linea di alimentazione non è ancora stata misurata. Aggiungi resistenze da 1 kΩ sulle linee dati e un condensatore da 470 µF + 100 nF sull'alimentazione: vedi la [guida all'installazione](../docs/installation.it.md#fase-2-collegamento-del-d1-mini).
- **Qualsiasi altra configurazione:** usa una UART TTL a 3,3 V con isolamento galvanico, alimentata su entrambi i lati, e un'alimentazione separata per l'ESP. Non dare per scontato che la massa della scheda sia isolata dalla rete elettrica.
- L'ESP8266 usa una UART software su questi pin. È half duplex: il gateway invia un comando in coda subito dopo una riga di telemetria, e STOP immediatamente.
- Attivare la UART sull'asciugatore riassegna i pin SWD. Scollega la UART prima di usare SWD.

## Configurazione

1. Installa questo firmware sull'asciugatore ([installazione](../docs/installation.it.md)). Non installare le release del progetto originale se vuoi il controllo remoto.
2. Sull'asciugatore attiva **Settings > Experimental > UART** e riavvia. **Allow remote start**, nella stessa pagina, è attivo di default dalla R7 ed è memorizzato sull'asciugatore.
3. Copia un file di scheda nella cartella di ESPHome. Nel tuo `secrets.yaml` privato imposta `wifi_ssid`, `wifi_password`, `dryer_api_key` (una chiave base64 univoca da 32 byte, per esempio `openssl rand -base64 32`) e `dryer_ota_password`. Non fare mai commit dei segreti.
4. Valida e installa da ESPHome Device Builder, poi aggiungi il dispositivo in Home Assistant.
5. Controlla la telemetria in tempo reale prima di inviare comandi.

**File locali:** per lavorare senza GitHub, metti `h1ht-common.yaml` e `components/` accanto al file della scheda e sostituisci i suoi `packages` e `external_components`:

```yaml
packages:
  h1ht: !include h1ht-common.yaml
external_components:
  - source: {type: local, path: components}
```

## Comportamento di sicurezza

- START e RESUME richiedono sensori validi, coperchio chiuso, nessun autotest in corso, nessun errore non confermato e Allow remote start. Un avvio da remoto non mostra il promemoria del filamento: fissa prima la bobina.
- STOP ha la priorità. Non conferma gli errori termici o dei sensori; durante un errore bloccato tiene spento il riscaldatore e segnala un blocco di sicurezza.
- Se la UART resta muta per 3,5 s, l'ESP segna l'asciugatore come offline, azzera i valori numerici e smette di inviare comandi. Alcuni ultimi stati binari possono restare a schermo.
- Un timeout è un esito sconosciuto, non un fallimento. Non c'è nessun nuovo tentativo automatico, e nessuna riconnessione avvia mai un ciclo.
- Un guasto del Wi-Fi o dell'ESP non modifica un ciclo in corso. Tieni accessibili i comandi dell'asciugatore e la sua spina.
- Tieni Home Assistant ed ESPHome su una rete fidata; non inoltrare le loro porte verso Internet.

## Protocollo

### Comandi

Righe ASCII: `@<id>,<verb>,<unsigned argument>*<CRC16>\n`. L'ID non è zero. Il CRC è CRC16-CCITT-FALSE (poly 0x1021, init 0xFFFF, nessuna riflessione, nessun XOR-out), 4 cifre esadecimali maiuscole calcolate sul testo tra `@` e `*`. Le righe danneggiate o non valide vengono scartate.

| Verb | Argomento |
| --- | --- |
| `START`, `PAUSE`, `RESUME`, `STOP` | 0 |
| `TEMP` | °C, 45–100 a passi di 5 |
| `TIME` | minuti, 30–5760 a passi di 30 |
| `RH` | % di umidità obiettivo, 0 = a tempo |
| `HOLD` | minuti vicino all'umidità obiettivo |
| `PROFILE` | indice del profilo |
| `ROTATION` | 0 spenta, 1 a intervalli, 2 continua, 3 ultima modalità attiva |
| `FAN` | % ventola manuale; durante un ciclo 0 = automatica oppure 50–100 |
| `ROT_SPEED` | %, 50–200 a passi di 25 |
| `ROT_RUNS` | cicli di un minuto ogni 10 minuti, 1–5 |
| `PROGRAM` | programma compresso, vedi sotto |
| `DISPLAY` | 0 timeout normale dello schermo, 1 display economy |
| `NONSTOP`, `PRECISION` | 0 o 1, solo da fermo |
| `VENTS` | 1 prese d'aria a intervalli durante l'asciugatura, 0 sempre aperte |
| `MAINTAIN` | mantenimento in stampa: 0 = in base al materiale, oppure 45–100 a passi di 5. Sostituisce il ciclo in corso |
| `STORAGE` | conservazione intelligente: 0 = spenta, 1 = per materiale (R13), oppure 5–60 %RH a passi di 5 |
| `UPDATE`, `INSTALL` | aggiornamento del firmware dell'asciugatore, vedi [aggiornamento remoto](../docs/remote-firmware-update.it.md#protocollo) |

Bit di `PROGRAM`: 0–3 = (temperatura − 45) / 5; 4–11 = minuti / 30; 12–18 = RH; 19–26 = minuti di mantenimento / 30; 27–31 = 0. L'asciugatore controlla intervalli e coerenza prima di cambiare qualsiasi cosa. Home Assistant lo espone come azione `esphome.elegoo_h1_ht_set_drying_program` (temperature, minutes, humidity, hold_minutes); non avvia un ciclo.

I profili 0–11 sono i materiali predefiniti originali (PLA, PETG, TPU, ABS, ASA, PET, PP, PC, PA, PAHT-CF, PVA 80, PVA 45), 12 è personalizzato e 13–20 sono gli slot salvati. Dalla R12, 21–33 sono altri materiali predefiniti (PLA-CF, PETG-CF, PCTG, PVB, HIPS, PBT, ABS-GF, ASA-CF, PC-ABS, PET-CF, PA6-CF, PA12-CF, PPA-CF); gli indici precedenti non cambiano significato, e i firmware precedenti rifiutano 21–33. Uno slot vuoto o un mantenimento incoerente vengono rifiutati.

Un solo comando alla volta resta in attesa, tranne STOP, che sostituisce un comando non ancora elaborato. Un comando sostituito potrebbe essere già stato eseguito. L'ultimo ID viene deduplicato; non c'è protezione contro il replay. Il CRC rileva i danneggiamenti, non è autenticazione.

### Telemetria

Circa una volta al secondo l'asciugatore invia coppie `chiave:valore` separate da virgole, con un suffisso CRC `*XXXX` calcolato sul testo che lo precede. Il gateway accetta solo righe con CRC valido.

| Campi | Significato |
| --- | --- |
| Campi originali | temperature, umidità, ventola, riscaldatore, coperchio, prese d'aria, fase |
| `remaining_s`, `duration_s`, `rh_target`, `hold_min`, `profile`, `rotation`, `notice`, `remote_start` | programma e permesso |
| `ack_id`, `ack_code` | ultimo comando: 0 nessuno, 1 accettato, 2 occupato, 3 fuori intervallo, 4 blocco di sicurezza, 5 conferma locale, 6 fallito |
| `proto`, `armed`, `fan_set`, `rot_speed`, `rot_runs` | versione del protocollo (3) e impostazioni |
| `rx_bad`, `rx_drop`, `rx_over`, `tx_abort` | contatori UART dall'avvio dell'asciugatore |
| `disp_econ`, `backlight` | display economy e stato reale della retroilluminazione |
| `fw_build` | build installata, 14 per la R14 |
| `mode` | 0 a tempo, 1 non-stop, 2 mantenimento in stampa, 3 ciclo di conservazione intelligente |
| `precise`, `storage`, `vents` | termostato di precisione, livello di conservazione intelligente, prese d'aria a intervalli |

Il gateway disattiva i comandi che la versione del protocollo dell'asciugatore non conosce.

### Stato del Wi-Fi per il display

Ogni 5 secondi l'ESP invia anche `$<ip>,<rssi>,<ha>,<network>*<CRC16>`: l'indirizzo IPv4 come un unico numero decimale, il segnale come −dBm positivo (0 = nessun Wi-Fi), 1 quando Home Assistant è connesso e il nome della rete. L'asciugatore non risponde e dimentica i dati dopo 15 secondi.

## Stime

Punto di rugiada e umidità assoluta derivano da temperatura e umidità della camera: descrivono l'aria, non l'umidità nella bobina. Potenza ed energia del riscaldatore sono stimate dal tempo di accensione del riscaldatore e dal valore **Nominal heater power for estimate** che inserisci (0 = spento). L'energia è tenuta in RAM, salta le lacune lunghe, si azzera quando l'ESP o l'asciugatore si riavviano ed esclude ventola, motore ed elettronica.

## Validazione

Da `firmware/`, con LVGL 8.3.11 e ARM GCC:

```sh
make test package
python3 hardware_test.py build/h1ht-beta-0.21.bin
python3 ../esphome/gateway_test.py build/h1ht-beta-0.21.bin
```

`hardware_test.py` richiede Unicorn 2.1.4 e il relativo `nm` ARM. `gateway_test.py` gira su Linux e pilota il firmware dell'asciugatore in Unicorn a partire dalla configurazione reale del gateway, su un collegamento half duplex come quello del D1 Mini. Valida entrambi i file delle schede con `esphome config` e segreti di prova. Il proprietario compila e installa la build ESPHome da Home Assistant Device Builder.

La R14 ha superato la build ARM pulita, i test unitari, del touchscreen e dell'emulatore, il test del gateway e la validazione ESPHome di entrambi i file delle schede. I test fisici sull'asciugatore reale sono elencati nella [guida all'installazione](../docs/installation.it.md#prima-prova-reale).
