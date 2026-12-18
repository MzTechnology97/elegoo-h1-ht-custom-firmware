# Integrazione con Home Assistant

[English](home-assistant.md) · **Italiano**

Revisione R15, sperimentale. Installazione e cablaggio: [installation.it.md](installation.it.md). Protocollo seriale: [configurazione ESPHome](../esphome/README.it.md). Aggiornamenti dell'asciugatore: [aggiornamento remoto](remote-firmware-update.it.md).

## Come funziona

La scheda dell'asciugatore (GD32) gestisce il ciclo di asciugatura, il riscaldatore, la ventola, le prese d'aria, la rotazione, il watchdog e tutti i controlli di sicurezza. ESPHome sul D1 Mini è un gateway locale con API nativa cifrata; Home Assistant mostra lo stato reale e invia richieste che l'asciugatore verifica prima di accettarle. Non servono MQTT né cloud. Se l'ESP o Home Assistant si spengono, un ciclo in corso continua.

Configurazione in breve (i passaggi completi sono nella [guida all'installazione](installation.it.md)):

1. Installa questo firmware sull'asciugatore e attiva **Settings > Experimental > UART**.
2. Copia **un solo** file di scheda, [elegoo-h1-ht-d1-mini.yaml](../esphome/elegoo-h1-ht-d1-mini.yaml) oppure [elegoo-h1-ht.yaml](../esphome/elegoo-h1-ht.yaml) (ESP32-C3), nella cartella di ESPHome (spesso `/config/esphome`). Il resto lo scarica da GitHub.
3. Nel tuo `secrets.yaml` privato imposta `wifi_ssid`, `wifi_password`, `dryer_api_key` (una chiave base64 univoca da 32 byte) e `dryer_ota_password`.
4. Convalida, compila e installa con ESPHome Device Builder, poi aggiungi il dispositivo in **Settings > Devices & services**.
5. Prima di inviare comandi, controlla **Dryer UART online**, la versione del protocollo, le temperature e l'umidità.

Non esporre su Internet l'API nativa, l'OTA o i servizi di debug.

## Entità

I nomi sono quelli visualizzati nel YAML. Gli ID delle entità dipendono dal nome del dispositivo e dalla cronologia: verificali sul tuo sistema. Ogni comando esiste una volta sola. Nella pagina del dispositivo Home Assistant li divide in quattro gruppi:

| Gruppo nella pagina del dispositivo | Entità |
| --- | --- |
| Controlli | **Dryer** (avvio, arresto, temperatura target e modalità, vedi [Scheda termostato](#scheda-termostato)), Pause drying, Filament profile, Drying duration (30–5760 min, a passi di 30 min), Humidity target (0 = a tempo, fino a 99%), Humidity hold (a passi di 30 min), Spool rotation (Off / Interval / Continuous), Manual fan duty (0–100%) |
| Sensori | Chamber temperature, Chamber humidity, Dew point, Absolute humidity, Dryer phase, Remaining time, Time at target, Last command result, Lid open, Estimated heater power, Estimated heater energy, Dryer firmware (update), Dryer firmware status |
| Configurazione | Smart storage level (Off, By material, 5–60%), Vents at intervals, Precision thermostat, Display economy, Rotation speed (50–200%, a passi di 25%), Rotation runs per interval (1–5), Nominal heater power for estimate (0 = spento), Reinstall dryer firmware |
| Diagnostica | Heater temperature, Fan speed, Fan duty, Fault code, Heater active, Exhaust closed, Inlet closed, Exhaust fault, Inlet fault, Dryer UART online, Remote start ready, Local remote start permission, Dryer protocol version, Display economy available, Display backlight active, WiFi RSSI, ESP uptime, ESP reset reason, contatori dei frame UART |

**Tolti con il riordino di dicembre 2026** perché la scheda Dryer fa la stessa cosa: i pulsanti Start drying, Resume drying, Stop drying e Start print maintenance, gli interruttori Non-stop drying e Spool rotation enabled, e Target temperature, Profile index e Dryer mode. Dopo l'aggiornamento di ESPHome Home Assistant li mostra come non disponibili: eliminali da **Impostazioni > Entità**, e sposta schede e automazioni sull'entità Dryer (`climate.set_hvac_mode`, `climate.set_temperature`, `climate.set_preset_mode`).

Ogni valore viene riletto dall'asciugatore, mai dato per scontato. Un comando andato in timeout ha un esito sconosciuto: guarda lo stato reale. Non c'è nessun nuovo tentativo automatico.

## Scheda termostato

L'entità climate **Dryer** mostra e controlla il termostato dell'asciugatore. ESPHome non regola il calore, e la scheda cambia solo quando la telemetria mostra ciò che l'asciugatore ha accettato.

| Scheda | Asciugatore |
| --- | --- |
| Temperatura e umidità attuali | Letture della camera; sconosciute mentre l'asciugatore è offline |
| Target, 45–100 °C a passi di 5 °C | Temperatura del **riscaldatore**, vedi sotto. Funziona da fermo, in pausa e durante un ciclo; durante il Print maintenance (mantenimento stampa) cambia la temperatura di mantenimento. Non avvia mai il calore |
| Heat | Avvia il programma, oppure riprende una pausa o un ciclo interrotto. Richiede Allow remote start e i soliti controlli |
| Off | Ferma il ciclo, il mantenimento stampa o un avvio di smart storage. Durante l'invio di un firmware all'asciugatore annulla l'invio |
| Heating / Idle / Off | Riscaldatore acceso / ciclo aperto con riscaldatore spento, compresa una pausa / nessun ciclo |
| Preset | La modalità dell'asciugatore, vedi sotto |

| Preset | Cosa fa quando lo scegli | Compare quando |
| --- | --- | --- |
| Timed (a tempo) | Il prossimo avvio asciuga per Drying duration, oppure finché Humidity target resta raggiunta per Humidity hold. Sceglilo ad asciugatore spento; Heat lo avvia. Spegne lo smart storage | l'asciugatore è spento con lo smart storage spento, o asciuga in questa modalità |
| Non-stop | Il prossimo avvio asciuga senza fine, fino a Off. Sceglilo ad asciugatore spento; Heat lo avvia. Spegne lo smart storage | l'asciugatore è spento con lo smart storage spento, o asciuga in questa modalità |
| Print maintenance (mantenimento stampa) | Parte subito: tiene calda la bobina fino a Off. Sostituisce un ciclo in corso | è in corso |
| Smart storage | Accende lo smart storage, all'ultimo valore di Smart storage level (By material la prima volta). L'asciugatore resta spento e scalda la bobina da solo quando l'umidità della camera arriva a quel valore | l'asciugatore è spento con lo smart storage acceso, o sta scaldando in un avvio di storage |

La pausa è l'unico comando che la scheda non ha: usa **Pause drying**, e Heat per riprendere.

Una sola chiamata `climate.set_temperature` con `hvac_mode: heat` cambia soltanto la temperatura. Per avviare, chiama `climate.set_hvac_mode` separatamente. Da offline la scheda mantiene l'ultima modalità, quindi mostra anche **Dryer UART online**. **Last command result** indica il motivo di un rifiuto.

**Sulla temperatura:** il target è la temperatura del riscaldatore. Il sensore della camera legge molto meno: circa 63 °C con target 85 °C e circa 67 °C con 90 °C e ventola al 100%. Il sensore si trova nel condotto dell'aria sotto il vassoio della bobina, prima del riscaldatore, quindi l'aria sulla bobina potrebbe essere più calda di quanto indichi; è prevista una misura con sonda. Un filamento che richiede aria a 80 °C, come il PA6-CF, potrebbe asciugarsi più lentamente di quanto dica la sua scheda tecnica.

## Funzioni

**Nessun limite da remoto (R7).** Home Assistant può fare tutto ciò che fa il display: temperature fino a 100 °C, asciugatura non-stop, precision thermostat, velocità della bobina fino al 200%. Un target remoto sopra 85 °C attiva da solo l'impostazione ad alta temperatura dell'asciugatore. Da R8 resta attiva, anche dopo un'interruzione di corrente, finché non reimposti 85 °C dal display. Tieni i target a 90 °C o meno: a circa 95 °C interviene il termostato proprio del riscaldatore.

**Modifiche durante un ciclo (R8).** Target temperature e Drying duration funzionano anche durante l'asciugatura, da qui e dal display. La durata è il totale, quindi il tempo già trascorso conta: una durata più breve di quello già fatto termina il ciclo. Una nuova temperatura mantiene il tempo rimasto e fa ripartire Time at target. Le altre impostazioni del programma richiedono ancora una pausa.

**Velocità fissa della ventola (R9).** Durante un ciclo, Manual fan duty imposta la ventola di asciugatura: 50–100%, oppure 0 per l'automatico 80–90%. L'asciugatore conserva quella velocità per i cicli successivi, anche dopo un riavvio. Quando nessun ciclo è in corso, lo stesso controllo è la ventola manuale, quindi mostra 0 anche se è memorizzata una velocità di asciugatura. Meno del 50% viene rifiutato perché lascia troppa poca aria sopra il riscaldatore.

**Prese d'aria a intervalli (R10).** Normalmente entrambe le prese d'aria restano aperte quando il riscaldatore è caldo, così l'aria calda continua a uscire. Con questo interruttore attivo si aprono per 6 minuti ogni 30 durante l'asciugatura. Nella prima prova (90 °C, ventola al 100%) la camera ha avuto una media di 68,0 °C contro 67,4 °C con le prese d'aria aperte. L'effetto sull'asciugatura non è ancora misurato: l'umidità esce solo durante le aperture, quindi confronta il peso della bobina. Funziona durante un ciclo e viene salvato. Print maintenance e smart storage lo ignorano. Lo stesso interruttore è in **Settings > Experimental** sul display; è spento per impostazione predefinita.

**Cosa i comandi remoti non possono scavalcare:** coperchio aperto, sensori non validi, sovratemperatura, errori delle prese d'aria, un autotest, l'impostazione Allow remote start e un errore non confermato. Gli errori si confermano solo dal display.

### Preset di asciugatura per materiale

Dalla R14 ogni preset predefinito ha il suo livello di umidità. Il ciclo si ferma prima quando l'umidità della camera resta al livello o sotto, più 2%, per 4 ore. Altrimenti dura le sue 8 ore.

| Materiale | Si ferma prima a |
| --- | --- |
| PLA, PLA-CF, PETG, PETG-CF, PCTG | 15% RH |
| TPU, ABS, ABS-GF, ASA, ASA-CF, PET, PET-CF, PP, HIPS, PBT, PVB, PVA (45 °C) | 10% RH |
| PC, PC-ABS, PA, PAHT-CF, PA6-CF, PA12-CF, PPA-CF, PVA (80 °C) | 5% RH |

L'aria calda legge un'umidità bassa qualunque cosa contenga la bobina: sull'asciugatore reale la camera leggeva 9–12% RH dopo 10 minuti con target 85–90 °C, e 14–15% a 50 °C. Quindi 4 ore sono l'asciugatura più corta, e i materiali al 5% di solito fanno tutte le 8 ore. Sono valori di partenza scelti per questo fork, non dati dei produttori; pesa la bobina per verificarli.

Humidity target e Humidity hold mostrano i valori del preset. Una nuova temperatura o durata, qui o sul display, passa a un programma Custom a tempo, come prima della R14. Un nuovo Humidity target o Humidity hold passa a Custom e tiene il resto; 0 lo rende a tempo. **Save current as preset** tiene il livello.

### Print maintenance (mantenimento stampa)

Tiene caldo il filamento mentre alimenta una stampante, finché non lo fermi. La rotazione si spegne. Avvialo da **Options** sul display, con il preset **Print maintenance** della scheda Dryer, oppure con l'azione `start_print_maintenance` e una temperatura (0 = in base al materiale). Non riparte dopo un'interruzione di corrente. Un normale avvio dell'asciugatura lo sostituisce.

| Materiale | Mantenimento |
| --- | --- |
| PLA, PLA-CF, PVA, PVB | 45 °C |
| PETG, PETG-CF, PCTG, TPU | 50 °C |
| PP, HIPS | 55 °C |
| ABS, ABS-GF, ASA, ASA-CF, PC-ABS, PET, PET-CF, PBT | 60 °C |
| PC, PA, PAHT-CF, PA6-CF, PA12-CF, PPA-CF | 65 °C |
| Custom e profili salvati | Temperatura di asciugatura − 15 °C, tra 45 e 65 °C |

Sono valori di partenza scelti per questo fork, non dati del produttore. Verifica che il materiale non si ammorbidisca sulla bobina.

<p align="center">
  <img src="images/print-maintenance.png" width="320" alt="Start print maintenance">
  <img src="images/home-maintenance.png" width="320" alt="Schermata Home durante il print maintenance">
</p>

### Stampante collegata

Il mantenimento stampa può seguire da solo una stampante 3D. [home-assistant-printer.yaml](home-assistant-printer.yaml) è un package di Home Assistant con due aiutanti e un'automazione:

- **Dryer printer** sceglie la stampante che l'asciugatore alimenta, oppure None. Funzionano le stampanti Klipper con l'integrazione Moonraker e le Bambu Lab con l'integrazione Bambu Lab; si può aggiungere qualsiasi stampante con un sensore di stato della stampa.
- **Automatic maintenance while printing** accende e spegne la funzione.

Quando la stampante scelta inizia a stampare, l'asciugatore avvia il mantenimento stampa alla temperatura del materiale: quello della bobina esterna attiva su una Bambu Lab, altrimenti un nome di materiale nel nome del file, come `pezzo_PETG-CF.gcode`. Con un materiale sconosciuto usa il profilo scelto sull'asciugatore. Quando la stampa finisce, viene annullata o fallisce, il mantenimento si spegne. L'automazione non interrompe mai un'asciugatura: se l'asciugatore è occupato scrive solo una voce nel registro.

Copia il file in `/config/packages/`, cambia gli ID delle entità delle stampanti con i tuoi e riavvia Home Assistant. La [scheda dell'asciugatore](#scheda-dellasciugatore) mostra i due aiutanti.

### Smart storage (conservazione intelligente)

Dalla R15, accendere Smart storage da Home Assistant richiede **Allow remote start** sul display, perché un'esecuzione di conservazione scalda da sola; senza, l'asciugatore rifiuta la modifica. Spegnerlo funziona sempre.

**Smart storage level** è l'umidità della camera alla quale l'asciugatore parte da solo: Off, **By material** (per materiale) o un valore fisso 5–60%. Un'esecuzione parte quando il coperchio è chiuso, l'umidità resta pari o sopra il livello per 5 minuti e nessuno tocca il display da 60 secondi. Mantiene la temperatura di mantenimento per 2 ore, o per il tempo del materiale, e termina al più tardi 2 ore dopo. Il controllo successivo arriva almeno 2 ore dopo, perché l'aria calda dà letture di umidità basse. Dopo l'accensione attende 10 minuti. STOP termina l'esecuzione corrente e lascia la modalità attiva. Un errore blocca le esecuzioni successive finché non viene confermato.

Con **By material** (R13) ogni materiale predefinito ha il suo livello e il suo tempo; la temperatura è quella del suo mantenimento stampa:

| Materiale | Parte da | Scalda per |
| --- | --- | --- |
| PP | 45% RH | 2 h |
| PLA, ABS, ASA, HIPS | 40% RH | 2 h |
| PETG, PET, PLA-CF, PCTG, ABS-GF, ASA-CF | 35% RH | 2 h |
| PETG-CF, PET-CF, PBT | 30% RH | 2 h |
| TPU, PVB, PC-ABS | 30% RH | 3 h |
| PC, PA12-CF | 25% RH | 3 h |
| PA, PAHT-CF, PA6-CF | 20% RH | 4 h |
| PVA, PPA-CF | 15% RH | 4 h |
| Custom e profili salvati | 10% RH sopra la loro umidità da raggiungere (15–60%), altrimenti 30% | 2 h |

Un'esecuzione termina al più tardi 2 ore dopo il suo tempo in temperatura. Un livello fisso tiene 2 ore per ogni materiale.

L'asciugatore fa tutto da solo, senza Wi-Fi né Home Assistant. **Scalda senza sorveglianza**: lascialo spento finché l'asciugatore non ha superato prove supervisionate.

<p align="center">
  <img src="images/smart-storage.png" width="320" alt="Livello di smart storage">
  <img src="images/smart-storage-material.png" width="320" alt="Smart storage per materiale">
  <img src="images/home-storage.png" width="320" alt="Schermata Home con smart storage attivo">
</p>

### Stato del Wi-Fi sull'asciugatore

L'ESP invia ogni 5 secondi il proprio indirizzo, il segnale, il nome della rete e il collegamento a Home Assistant. Un'icona nella barra sinistra del display lo mostra: verde acqua = collegato a Home Assistant, ambra = segnale debole o niente Home Assistant, rosso = niente Wi-Fi o niente ESP. Toccala, oppure apri **Settings > Wi-Fi module**, per i dettagli.

### Rotazione, ripristino e display economy (R3)

- La rotazione della bobina è spenta con le impostazioni di fabbrica, dopo STOP e dopo una fine normale. **Spool rotation** sceglie Off, Interval o Continuous. La rotazione è un'impostazione globale, non fa parte di ogni profilo.
- Dopo una vera interruzione di corrente, un ciclo a tempo interrotto riprende con il tempo rimasto, anche se l'avvio da fermo è disattivato. Pausa manuale, errori, modalità non-stop e reset software non vengono ripresi. Nessuna riconnessione di rete avvia un ciclo.
- **Display economy** tiene spenta la retroilluminazione durante l'uso da remoto; un tocco la riaccende per 30 secondi, e gli errori e il coperchio la riaccendono comunque. Commuta solo la retroilluminazione, non l'LCD; non è misurato alcun risparmio di corrente.

## Azione atomica del programma

```yaml
action: esphome.elegoo_h1_ht_set_drying_program
data:
  temperature: 65
  minutes: 480
  humidity: 20
  hold_minutes: 60
```

Cambia il programma, non lo stato in esecuzione: l'avvio è un comando separato e controllato. Il mantenimento deve essere più breve della durata e richiede un target di umidità maggiore di 0. Controlla il nome esatto dell'azione in **Developer tools**.

## Scheda dell'asciugatore

Una scheda per la dashboard fatta per questo asciugatore: stato, tempo rimanente, temperatura e umidità, i pulsanti validi nella fase attuale, modalità, stampante collegata, programma e aggiornamento dell'asciugatore. È un solo file, [dist/elegoo-h1-ht-card.js](../dist/elegoo-h1-ht-card.js), e non servono altre schede. Le scritte seguono la lingua di Home Assistant: italiano o inglese.

Dalla scheda 1.2.0 l'asciugatore è disegnato in formato vettoriale integrato: la bobina ruota graficamente durante un ciclo attivo con rotazione Intervalli o Continua, i dettagli diventano arancioni quando il sensore Heater active conferma il riscaldamento e l'immagine si attenua quando il dryer è offline. La rotazione è indicativa della modalità impostata, non del movimento effettivo del motore: il gateway non comunica in tempo reale la rotazione della bobina. L'animazione rispetta la preferenza di movimento ridotto. Temperatura, umidità, avanzamento, riscaldatore, ventola e coperchio hanno un layout responsivo per temi chiari e scuri. L'illustrazione statica precedente resta disponibile con `illustration: static`.

La scheda sull'asciugatore vero durante un'asciugatura con rotazione continua: riscaldatore acceso (a sinistra) e riscaldatore in pausa perché la temperatura è raggiunta (a destra).

<p align="center">
  <img src="images/ha-card-anim-dark.gif" width="380" alt="Scheda animata: la bobina gira e il riscaldatore si illumina di arancione">
  <img src="images/ha-card-anim-light.gif" width="380" alt="Scheda animata con tema chiaro: la bobina gira mentre il riscaldatore è in pausa">
</p>

<p align="center">
  <img src="images/ha-card.png" width="380" alt="Scheda dell'asciugatore in Home Assistant, tema scuro">
  <img src="images/ha-card-light.png" width="380" alt="Scheda dell'asciugatore in Home Assistant, tema chiaro">
</p>

[![Apri Home Assistant e aggiungi la scheda dell'asciugatore dal Marketplace](https://my.home-assistant.io/badges/marketplace_repository.svg)](https://my.home-assistant.io/redirect/marketplace_repository/?owner=MzTechnology97&repository=elegoo-h1-ht-custom-firmware&category=plugin)

**Installazione dal Marketplace** (Home Assistant 2026.11 o successivo, dove HACS è integrato): il pulsante sopra apre la scheda nel tuo Marketplace; scegli **Installa**. A mano: **Impostazioni > Marketplace**, **Aggiungi da link**, inserisci `https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware` e scegli il tipo **Dashboard** se richiesto, poi installa **Elegoo H1 HT dryer card**. La scheda è pubblicata come pre-release su GitHub, quindi attiva **Pre-release** per lei. Il Marketplace aggiunge da solo la risorsa della dashboard; poi ricarica la pagina. Con HACS nelle versioni precedenti: HACS > tre puntini > **Repository personalizzati**, stesso indirizzo, tipo **Dashboard**. Senza nessuno dei due, copia il file in `/config/www/` e aggiungi `/local/elegoo-h1-ht-card.js` come modulo JavaScript in **Impostazioni > Plance > Risorse**.

Poi aggiungi una scheda, oppure incolla [home-assistant-card.yaml](home-assistant-card.yaml):

```yaml
type: custom:elegoo-h1-ht-card
printer: input_select.dryer_printer
auto_maintenance: input_boolean.dryer_auto_maintenance
```

| Opzione | Predefinita | Uso |
| --- | --- | --- |
| `prefix` | `elegoo_h1_ht` | Inizio degli ID delle entità del dispositivo ESPHome |
| `climate` | `climate.<prefix>_dryer` | L'entità Dryer, se Home Assistant le ha dato un altro ID (per esempio dopo averle assegnato un'area) |
| `printer`, `auto_maintenance` | nessuna | I due aiutanti della [stampante collegata](#stampante-collegata); senza, le righe sono nascoste |
| `name` | Elegoo H1 HT | Titolo |
| `controls` | `true` | `false` mostra solo lo stato |
| `illustration` | `vector` | `static` usa l'illustrazione WebP integrata della 1.1.0 |

La scheda manda gli stessi comandi dell'entità Dryer, quindi valgono le protezioni dell'asciugatore. Le righe del programma compaiono solo con l'asciugatore fermo o in pausa. **Installa** chiede prima una conferma. Tocca la parte alta per i dettagli dell'entità Dryer.

## Notifiche

Automazioni utili: notificare alla fine (Finished), per un fault code maggiore di 0, per la disconnessione UART e per un aggiornamento dell'asciugatore. Usa come trigger i cambiamenti, non gli stati, per evitare ripetizioni. Non avviare mai un ciclo in automatico dopo una riconnessione, un errore o un reset.

L'energia è una stima basata sul tempo di accensione del riscaldatore e sulla potenza che inserisci. Esclude ventola, motore ed elettronica, salta gli intervalli lunghi e si azzera quando l'ESP si riavvia.

## Aggiornamento del firmware dell'asciugatore

Esistono due aggiornamenti:

- **Firmware ESPHome:** normale OTA di ESPHome, compilato in Home Assistant.
- **Firmware dell'asciugatore:** l'entità Update invia al GD32 l'immagine dell'asciugatore contenuta nel firmware ESPHome. **Dryer firmware status** mostra la fase, il motivo di un rifiuto e il risultato.

Una nuova versione per l'asciugatore richiede quindi prima un aggiornamento di ESPHome. L'installazione è sempre manuale e dura circa 8 minuti. Durante questo tempo gli altri comandi vengono rifiutati; spegnere la scheda Dryer (**Off**) annulla il trasferimento. Condizioni e ripristino: [aggiornamento remoto](remote-firmware-update.it.md).

## Verifiche ancora aperte

- [ ] 30 minuti a riposo con il D1 Mini alimentato dai 3,3 V dell'asciugatore.
- [ ] Soglie di print maintenance lungo e smart storage con filamento reale.
- [ ] Interruzioni di corrente durante un ciclo e durante un aggiornamento.
- [ ] Una misura della temperatura sul lato bobina.
