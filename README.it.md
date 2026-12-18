# ELEGOO H1 HT Custom Firmware: fork con controllo remoto

[English](README.md) · **Italiano**

Questo fork del [firmware personalizzato di Lukas Hilverda](https://github.com/lukashilverda/elegoo-h1-ht-custom-firmware) per l'**asciugatore di filamento ELEGOO H1 HT** aggiunge il controllo via Wi-Fi. Un Wemos D1 Mini montato dentro l'asciugatore fa girare ESPHome. Così Home Assistant può fare tutto quello che fa il touchscreen, e il firmware dell'asciugatore si aggiorna senza riaprirlo.

**Versione attuale: Beta 0.21-R15** · sperimentale · [Licenza MIT](LICENSE)

[![Apri Home Assistant e aggiungi la scheda dell'asciugatore dal Marketplace](https://my.home-assistant.io/badges/marketplace_repository.svg)](https://my.home-assistant.io/redirect/marketplace_repository/?owner=MzTechnology97&repository=elegoo-h1-ht-custom-firmware&category=plugin)

Il pulsante apre il tuo Home Assistant sulla pagina del Marketplace della [scheda dell'asciugatore](docs/home-assistant.it.md#scheda-dellasciugatore): scegli **Installa** e ricarica la pagina.

<p align="center">
  <img src="docs/images/home-drying.png" width="400" alt="Schermata principale durante un ciclo a umidità">
  <img src="docs/images/wifi-module-page.jpg" width="250" alt="Pagina Wi-Fi module su un asciugatore vero">
</p>

> [!WARNING]
> Firmware non ufficiale e sperimentale. Funziona su un asciugatore vero, ma riscaldamento, errori, ripristino e cicli lunghi non sono ancora collaudati. Resta vicino all'asciugatore durante i cicli e tieni una copia del firmware originale. Stacca la spina prima di aprirlo.

## Cosa aggiunge questo fork

| Funzione | Cosa fa |
| --- | --- |
| Controllo da Home Assistant | Avvio, pausa, ripresa e stop. Temperatura, durata, umidità, profilo, rotazione, ventola e ogni altra impostazione del display |
| Scheda dell'asciugatore | Una scheda per la dashboard di Home Assistant fatta per questo asciugatore, da installare dal Marketplace di Home Assistant (HACS): stato, pulsanti, programma, stampante collegata e aggiornamenti |
| Scheda termostato | Un'entità clima di Home Assistant che mostra lo stato reale dell'asciugatore; i suoi preset scelgono Timed, Non-stop, Print maintenance o Smart storage |
| 25 materiali predefiniti | 13 preset in più rispetto all'originale (R12): PLA-CF, PETG-CF, PCTG, PVB, HIPS, PBT, ABS-GF, ASA-CF, PC-ABS, PET-CF, PA6-CF, PA12-CF, PPA-CF, nella scheda **More** |
| Aggiornamenti via Wi-Fi | Un nuovo firmware dell'asciugatore si installa da Home Assistant in circa 8 minuti. La microSD serve una volta sola |
| Modifiche durante il ciclo | Temperatura e durata si cambiano senza fermarlo |
| Velocità fissa della ventola | 50-100% durante l'asciugatura, oppure la velocità automatica |
| Prese d'aria a intervalli | Prese chiuse, aperte 6 minuti ogni 30, per tenere dentro più calore |
| Mantenimento stampa | Tiene caldo il filamento mentre alimenta la stampante, finché non lo fermi |
| Stampante collegata | Il mantenimento stampa parte e si ferma con una stampa Klipper o Bambu Lab, alla temperatura del suo materiale |
| Conservazione intelligente | Fa partire da sola un breve riscaldamento quando l'umidità della camera sale; By material (R13) usa livello, tempo e temperatura di ogni materiale |
| Fine a umidità per materiale | Ogni preset predefinito si ferma dopo almeno 4 ore se la camera resta al suo livello di umidità, altrimenti dopo 8 ore (R14) |
| Stato del Wi-Fi | Un'icona e una pagina sul display mostrano rete, indirizzo, segnale e collegamento a Home Assistant |
| Temperature fino a 100 °C | Limite più alto, con avviso. Resta a 90 °C o meno: vedi [Temperatura](#temperatura) |

Resta tutto quello del firmware originale: asciugatura a tempo o a umidità fino a 96 ore, profili personalizzati, grafici, ripresa dopo un blackout, rotazione della bobina, diagnostica e registro errori. Per queste funzioni vedi il [progetto originale](https://github.com/lukashilverda/elegoo-h1-ht-custom-firmware).

## Come funziona

```
Home Assistant  ⇄  Wi-Fi  ⇄  D1 Mini (ESPHome)  ⇄  fili seriali  ⇄  scheda dell'asciugatore (GD32)
```

La scheda dell'asciugatore continua a gestire il ciclo e tutte le sicurezze: riscaldatore, sensori, ventola, prese d'aria, coperchio ed errori. Il D1 Mini fa solo da tramite. Se cadono il Wi-Fi o Home Assistant il ciclo in corso continua, e al ritorno non parte nulla da solo. Non servono cloud né MQTT.

Il D1 Mini prende alimentazione e dati dal connettore di debug a 6 pin dell'asciugatore. Bastano quattro fili corti.

| Collegamenti | Sulla scheda |
| --- | --- |
| ![D1 Mini con i fili](docs/images/d1-mini-connections.jpg) | ![Fili sul connettore a 6 pin](docs/images/d1-mini-header.jpg) |
| **Biadesivo sul retro** | **Montato dentro l'asciugatore** |
| ![Biadesivo sul retro del D1 Mini](docs/images/d1-mini-tape.jpg) | ![D1 Mini fissato dentro l'asciugatore](docs/images/d1-mini-mounted.jpg) |

![Schema dei collegamenti](docs/images/d1-mini-wiring.svg)

## Schermate

La [scheda dell'asciugatore](docs/home-assistant.it.md#scheda-dellasciugatore) in Home Assistant, tema scuro e chiaro:

<p align="center">
  <img src="docs/images/ha-card.png" width="380" alt="Scheda dell'asciugatore in Home Assistant, tema scuro">
  <img src="docs/images/ha-card-light.png" width="380" alt="Scheda dell'asciugatore in Home Assistant, tema chiaro">
</p>

<p align="center">
  <img src="docs/images/ha-card-anim-dark.gif" width="380" alt="Scheda animata durante un'asciugatura: la bobina gira e il riscaldatore si illumina di arancione">
</p>

Pagine del touchscreen di R14 e R15, generate dal test di anteprima del firmware con letture di esempio. Le scritte del display sono in inglese.

<p align="center">
  <img src="docs/images/home.png" width="300" alt="Schermata principale a riposo">
  <img src="docs/images/options.png" width="300" alt="Opzioni con mantenimento stampa e conservazione intelligente">
  <img src="docs/images/home-maintenance.png" width="300" alt="Schermata principale durante il mantenimento stampa">
  <br>
  <img src="docs/images/print-maintenance.png" width="300" alt="Avvio del mantenimento stampa">
  <img src="docs/images/smart-storage.png" width="300" alt="Soglia della conservazione intelligente">
  <img src="docs/images/wifi-module.png" width="300" alt="Pagina Wi-Fi module">
  <br>
  <img src="docs/images/manual-fan.png" width="300" alt="Velocità della ventola in asciugatura">
  <img src="docs/images/experimental-vents.png" width="300" alt="Impostazioni sperimentali con prese d'aria a intervalli">
  <img src="docs/images/temperature-unlock.png" width="300" alt="Avviso per le temperature alte">
  <br>
  <img src="docs/images/humidity-drying.png" width="300" alt="Asciugatura a umidità">
  <img src="docs/images/drying-graph.png" width="300" alt="Grafico di temperatura e umidità">
  <img src="docs/images/about.png" width="300" alt="Pagina About con entrambi gli autori">
  <br>
  <img src="docs/images/presets.png" width="300" alt="Materiali predefiniti">
  <img src="docs/images/more-presets.png" width="300" alt="Altri materiali, aggiunti nella R12">
</p>

[Tutte le schermate](docs/images/)

## Risultati su un asciugatore vero

Prime prove del 17 dicembre 2026, con un D1 Mini V4. Sono prove brevi: non dimostrano che l'asciugatore possa funzionare senza sorveglianza.

| Prova | Risultato |
| --- | --- |
| Prima installazione da microSD | Riuscita con una scheda da 32 GB; una da 2 GB è stata ignorata |
| Dati in Home Assistant | Arrivano temperature, umidità, ventola, coperchio e prese d'aria |
| Avvio da Home Assistant | Riuscito |
| Aggiornamento via Wi-Fi | Da R7 a R8 in 8 minuti e 20 secondi, impostazioni conservate. Riusciti anche i successivi fino a R10 |
| Alimentazione dai 3,3 V dell'asciugatore | Nessun riavvio del D1 Mini in circa 30 minuti, anche con il riscaldatore acceso |
| Target a 100 °C | Non raggiunto: il termostato del riscaldatore sembra staccare a circa 95 °C |
| Target a 90 °C, ventola al 100% | 45 minuti senza errori; camera a circa 67 °C, umidità al 9,8% |
| Prese d'aria a intervalli, stesse impostazioni | 76 minuti senza errori; camera in media a 68,0 °C contro 67,4 °C |

Da provare: 30 minuti a riposo, mantenimento stampa lungo, conservazione intelligente, cicli lunghi. L'elenco completo è nella [guida di installazione](docs/installation.it.md#prima-prova-reale).

### Temperatura

La temperatura impostata regola il **riscaldatore**, non l'aria intorno alla bobina. Il sensore della camera segna molto meno: circa 67 °C con 90 °C impostati e la ventola al 100%.

Quel sensore sta nel condotto d'aria sotto il vassoio della bobina, vicino all'aspirazione della ventola e prima del riscaldatore: probabilmente misura l'aria che torna dalla camera. L'aria che arriva alla bobina potrebbe essere più calda. È prevista una misura con una sonda accanto alla bobina. Fino ad allora usa la lettura della camera per confrontare le impostazioni, non come temperatura della bobina.

A circa 95 °C il termostato del riscaldatore si apre e il calore si ferma, quindi impostare più di 90 °C non serve.

## Installazione

La guida completa, passo per passo con foto e controlli, è in **[docs/installation.it.md](docs/installation.it.md)**. In breve:

1. Porta l'asciugatore al firmware originale v1.2.5, poi installa questo firmware **una volta da microSD**. Il pacchetto è nella [pagina Releases](https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware/releases). Il firmware originale non sa ricevere aggiornamenti via Wi-Fi.
2. Installa ESPHome su un D1 Mini con [esphome/elegoo-h1-ht-d1-mini.yaml](esphome/elegoo-h1-ht-d1-mini.yaml). Il resto lo scarica da questo repository.
3. A spina staccata, collega il D1 Mini al connettore a 6 pin e fissalo dentro.
4. Sul display attiva **Settings > Experimental > UART** e controlla **Allow remote start**.
5. Aggiungi il dispositivo in Home Assistant. Da lì in poi l'asciugatore si aggiorna da Home Assistant.
6. Aggiungi la [scheda dell'asciugatore](docs/home-assistant.it.md#scheda-dellasciugatore) a Home Assistant con un clic, poi scegli **Installa**:

   [![Apri Home Assistant e aggiungi la scheda dell'asciugatore dal Marketplace](https://my.home-assistant.io/badges/marketplace_repository.svg)](https://my.home-assistant.io/redirect/marketplace_repository/?owner=MzTechnology97&repository=elegoo-h1-ht-custom-firmware&category=plugin)

Hardware supportato: ELEGOO H1 HT con scheda SPA001-MB V1.2 (GD32F303VET6). Va bene anche un ESP32-C3, con [esphome/elegoo-h1-ht.yaml](esphome/elegoo-h1-ht.yaml).

**Dove prendere il firmware:** i pacchetti già pronti sono nella [pagina Releases](https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware/releases) di questo fork, oppure si compila come spiegato sotto. Non installare le versioni del progetto originale: non hanno il controllo remoto.

## Aggiornamento

1. In ESPHome reinstalla il D1 Mini: il firmware dell'asciugatore viaggia dentro il suo.
2. Con l'asciugatore fermo e freddo, in Home Assistant premi **Installa** su **Dryer firmware**.
3. Aspetta "Dryer firmware updated".

Nulla si installa da solo e dopo un aggiornamento non parte nessun ciclo. Se l'aggiornamento fallisce il firmware installato resta intatto; se una nuova versione non parte, la microSD recupera l'asciugatore. Dettagli: [aggiornamento remoto](docs/remote-firmware-update.it.md).

## Compilare dal sorgente

Il firmware è in C++17 con LVGL 8.3.11. Su Linux o WSL servono Git, GNU Make, binutils, Python 3, un compilatore C++17 e la toolchain GCC `arm-none-eabi` con newlib (`libc_nano`).

```sh
git clone --depth 1 --branch v8.3.11 https://github.com/lvgl/lvgl.git lvgl
cd firmware
make test package
```

| Comando | Risultato |
| --- | --- |
| `make test` | Test sul PC di ciclo, impostazioni, comandi e aggiornamento |
| `make preview` | Fa girare il touchscreen sul PC e salva ogni pagina come immagine |
| `make package` | `firmware/build/ELEGOO_H1_HT_Beta_0.21_Remote-R15.zip`, il pacchetto per la microSD |
| `make release` | Mette anche l'immagine di aggiornamento nel componente ESPHome |

Con Unicorn 2.1.4 installato, `python3 hardware_test.py build/h1ht-beta-0.21.bin` fa girare il firmware in un GD32 emulato, e `python3 ../esphome/gateway_test.py build/h1ht-beta-0.21.bin` lo comanda dalla vera configurazione ESPHome. I test software non dimostrano la sicurezza fisica.

## Documentazione

| Argomento | English | Italiano |
| --- | --- | --- |
| Installazione, collegamenti e prime prove | [installation.md](docs/installation.md) | [installation.it.md](docs/installation.it.md) |
| Entità e funzioni in Home Assistant | [home-assistant.md](docs/home-assistant.md) | [home-assistant.it.md](docs/home-assistant.it.md) |
| Aggiornamento del firmware via Wi-Fi | [remote-firmware-update.md](docs/remote-firmware-update.md) | [remote-firmware-update.it.md](docs/remote-firmware-update.it.md) |
| Configurazione ESPHome e protocollo seriale | [esphome/README.md](esphome/README.md) | [esphome/README.it.md](esphome/README.it.md) |
| Piano di sviluppo | [ROADMAP.md](docs/ROADMAP.md) | [ROADMAP.it.md](docs/ROADMAP.it.md) |
| Scheda di Home Assistant (HACS) e stampante collegata | [dryer card](docs/home-assistant.md#dryer-card), [connected printer](docs/home-assistant.md#connected-printer) | [scheda](docs/home-assistant.it.md#scheda-dellasciugatore), [stampante collegata](docs/home-assistant.it.md#stampante-collegata) |

Documenti del progetto originale, in inglese: [hardware](docs/HARDWARE.md), [specifiche delle funzioni](docs/FEATURES_SPECS.md), [telemetria UART](docs/uart-experiment.md), [ricerca sull'asciugatura](docs/drying-research/README.md), note di [Beta 0.18](docs/beta-0.18.md) e [Beta 0.17](docs/beta-0.17.md).

## Crediti e licenza

- **Firmware originale:** [Lukas Hilverda](https://github.com/lukashilverda), [elegoo-h1-ht-custom-firmware](https://github.com/lukashilverda/elegoo-h1-ht-custom-firmware). I problemi del firmware di base vanno segnalati nel [suo tracker](https://github.com/lukashilverda/elegoo-h1-ht-custom-firmware/issues).
- **Fork con controllo remoto:** [MzTechnology97](https://github.com/MzTechnology97).

Entrambi i nomi sono nella pagina **Settings > About** dell'asciugatore. Il codice è rilasciato con [licenza MIT](LICENSE). È un progetto indipendente della comunità, non un firmware ufficiale ELEGOO.
