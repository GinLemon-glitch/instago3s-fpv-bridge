# GO3S FPV Bridge

[![Build](https://github.com/GinLemon-glitch/instago3s-fpv-bridge/actions/workflows/build.yml/badge.svg)](https://github.com/GinLemon-glitch/instago3s-fpv-bridge/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

Bridge BLE tra una **Insta360 GO 3S** e una **flight controller FPV**, basato su ESP32-C3. Il firmware simula un telecomando BLE Insta360 e automatizza la gestione della camera in base allo stato del drone letto via MSP.

> **Fuori di testa con un saldatore in mano: progetto cose inutili con ESP32, droni e luci wireless. Se funziona, era un effetto collaterale.**

---

## Cosa fa

- **Wake automatico**: all'accensione del drone, l'ESP32 invia il beacon BLE che risveglia la GO 3S dal deep sleep.
- **Mantenimento**: se la camera si spegne per inattività (~3 minuti), il firmware la ri-wakea automaticamente. Il ciclo continua finché il drone è alimentato e l'utente non spegne esplicitamente la camera.
- **ARM → registrazione**: quando la FC riporta ARM, la camera avvia la registrazione (verificata via telemetria CE81).
- **DISARM → stop**: all'atterraggio, la registrazione viene fermata. Se lo stato camera è sconosciuto (es. dopo un crash), il firmware **non invia nulla**: la camera resta accesa e localizzabile con l'app Insta360.
- **Comando radio**: un canale RC configurabile funge da shutter toggle in volo (stop/riprendi registrazione).
- **OSD Betaflight**: stato camera, batteria, modalità, timer e tempo residuo vengono inviati alla FC come custom messages MSP2.
- **WebUI + OTA**: interfaccia web su AP `GO3S-FPV-BRIDGE` per stato, comandi manuali, aggiornamento firmware.

---

## Hardware

| Componente | Note |
|---|---|
| ESP32-C3 SuperMini | MCU principale |
| Flight controller | Qualsiasi FC con MSP su UART |
| Insta360 GO 3S | Camera |

### Collegamento UART alla FC

| Segnale | GPIO ESP32-C3 |
|---|---|
| FC RX (ESP TX) | GPIO21 |
| FC TX (ESP RX) | GPIO20 |
| Baud | 115200 8N1 |

Configurabile in [`firmware/src/fc/FCInterface.h`](firmware/src/fc/FCInterface.h) (`FC_RX_PIN`, `FC_TX_PIN`, `FC_BAUD`).

---

## Compilazione e flash

Serve [PlatformIO](https://platformio.org/) (estensione VS Code o CLI).

```bash
cd firmware
pio run                                              # compila
pio run -t upload                                    # flash via USB
pio run -e sparkfun_pro_micro_esp32c3_ota -t upload  # flash via OTA (connesso all'AP GO3S-FPV-BRIDGE)
pio device monitor                                   # monitor seriale 115200
pio test -e native                                   # test della logica sul computer, senza ESP32
```

I test (`firmware/test/`) controllano la lettura dei messaggi MSP dalla FC (ARM, link perso, canali RC, checksum) e il tasto di scatto sulla radio. Girano anche in automatico su GitHub a ogni push, prima della compilazione.

```
```

---

## Come si usa

### Boot
1. Alimenta il drone. L'ESP32 si avvia e avvia il wake beacon.
2. La GO 3S si risveglia e si connette.
3. Quando il canale comandi è pronto, il firmware sincronizza lo stato con la FC.

### Comandi seriali (115200 baud)

| Tasto | Funzione |
|---|---|
| `t` | SHUTTER |
| `m` | MODE |
| `s` | SCREEN toggle |
| `x` | POWER / WAKE toggle |
| `w` | FORCE WAKE |
| `p` | PRINT STATUS |
| `v` | DEBUG ON/OFF |
| `a` | SIMULATE ARM |
| `d` | SIMULATE DISARM |
| `?` | HELP |

### WebUI
- SSID: `GO3S-FPV-BRIDGE`
- Password: `12345678`
- URL: `http://192.168.4.1`
- Pagina **LOGS**: contatori del collegamento MSP (risposte valide, errori CRC, versione API), ultimo pacchetto dalla camera e le ultime righe del log seriale, aggiornate ogni 2 s.
- **In volo l'access point è spento**: all'ARM il Wi-Fi si spegne (niente WebUI né OTA), al DISARM confermato dalla FC si riaccende. Se il collegamento con la FC si perde dopo l'ARM, il Wi-Fi resta spento.

### OTA
- Hostname: `GO3S-CAM-BRIDGE`
- Porta: `3232`
- Password: `12345678`
- In alternativa: upload `.bin` da `/ota` nella WebUI.

> ⚠️ `12345678` è la password di default, uguale per tutti quelli che usano questo firmware. Per cambiarla modifica `firmware/src/web/WebUI.h` (WiFi AP), `firmware/src/main.cpp` (`ArduinoOTA.setPassword`) e `--auth` in `firmware/platformio.ini`.

---

## Struttura del repository

```
.
├── README.md
├── LICENSE
├── .github/workflows/build.yml   # build automatica a ogni push
├── docs/
│   ├── PROTOCOL_CE81.md          # camera → remote (telemetria)
│   └── PROTOCOL_CE82.md          # remote → camera (comandi)
└── firmware/                     # progetto PlatformIO
    ├── platformio.ini
    ├── partitions.csv
    └── src/
        ├── main.cpp
        ├── Version.h
        ├── camera/    CameraBLE.cpp/.h     # link BLE con la GO 3S
        ├── fc/        FCInterface.cpp/.h   # MSP verso la flight controller
        ├── bridge/    CameraBridge.cpp/.h
        ├── autorun/   AutoRun.cpp/.h       # logica ARM/DISARM
        ├── osd/       CameraOSD.cpp/.h     # messaggi OSD Betaflight
        ├── web/       WebUI.cpp/.h         # WebUI + OTA
        ├── log/       LogBuffer.cpp/.h     # copia del log seriale per la pagina LOGS
        └── led/       LedStatus.cpp/.h
    └── test/
        ├── stub/Arduino.h                  # Arduino minimo per i test sul computer
        └── test_logic/test_logic.cpp       # test MSP + tasto radio
```

---

## Documentazione del protocollo

Il cuore del progetto è il reverse engineering del protocollo BLE della GO 3S:

- **[`docs/PROTOCOL_CE81.md`](docs/PROTOCOL_CE81.md)** — canale camera → remote: telemetria, stato registrazione, batteria, modalità, timer.
- **[`docs/PROTOCOL_CE82.md`](docs/PROTOCOL_CE82.md)** — canale remote → camera: comandi, sequenza, power hold, wake beacon.

Entrambi i documenti distinguono esplicitamente tra dati **osservati**, **interpretati** e **da verificare**. Sono il risultato di reverse engineering empirico, non di documentazione ufficiale.

---

## Crediti

- **Wake beacon**: pattern derivato dal progetto [`insta360_m5StickC_remote`](https://github.com/Serialhobbyism/insta360_m5StickC_remote) e confermato dall'SDK ufficiale Insta360 (`bleWakeUp`).
- **Protocollo CE81 / CE82**: reverse engineering originale dell'autore, basato su sniffing BLE e test sulla GO 3S reale.
- **Librerie**: [Arduino-ESP32](https://github.com/espressif/arduino-esp32), NimBLE.
- **Ispirazione community**: [Flipper Zero GO 3S remote](https://github.com/vinuthomas/flipper-instapro), [SyncField Go3SStream](https://github.com/SyncField/Go3SStream).

---

## Disclaimer

Questo progetto è **reverse engineering non ufficiale**. Non è affiliato, sponsorizzato o approvato da Insta360.

- Il protocollo BLE della GO 3S **non è documentato pubblicamente** e può cambiare con aggiornamenti firmware.
- L'uso del firmware è **a proprio rischio**. Verifica sempre il comportamento a banco prima di un volo reale.
- L'autore non è responsabile per danni alla camera, al drone o a terzi.

---

## Licenza

MIT — vedi [`LICENSE`](LICENSE).
