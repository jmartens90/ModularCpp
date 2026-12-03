# PSoC 6 MIDI-controller

Firmware die een **PSoC 6** omtovert tot MIDI-controller voor de Modular Synth.

| Bediening | Wat het doet |
|---|---|
| **LDR** (lichtsensor) | toonhoogte: meer licht = hogere noot, afgerond op de gekozen toonladder (2 octaven vanaf C3) |
| **CapSense BTN0** | gate: aanraken = noot aan, loslaten = noot uit. Licht veranderen terwijl je aanraakt = legato naar de nieuwe noot |
| **CapSense slider** | modulatiewiel (MIDI CC 1) → `mod`-uitgang van de *midi in*-module |
| **User button (SW2)** | volgende toonladder: majeur → mineur → pentatonisch → mineur pentatonisch → blues → dorisch → chromatisch. De LED knippert 1 tot 7 keer |
| **User LED** | brandt zolang de gate aan is |

Alles is in te stellen in [`source/config.h`](source/config.h) (pinnen, bereik, MIDI-kanaal, ...).

## Hardware

- Bord: **CY8CKIT-062-WIFI-BT** (PSoC 6 Wi-Fi BT pioneer kit). CapSense-knoppen BTN0/BTN1, de slider en
  user button SW2 zitten erop. Werkt ook op de CY8CPROTO-062-4343W, CY8CKIT-062-BLE en CY8CKIT-062S2-43012.
- LDR als spanningsdeler op **P10_0** (Arduino-header **A0**):

```
3V3 ── LDR ──┬── P10_0
             │
           10 kΩ
             │
GND ─────────┘
```

Zet je hand boven de LDR voor de laagste noot. Klopt het bereik niet in jouw lokaal? Pas `LDR_DARK` en
`LDR_BRIGHT` in `config.h` aan.

## Bouwen met ModusToolbox

0. **Eén keer:** dit bord wordt geleverd met KitProg2, ModusToolbox heeft KitProg3 nodig. Upgrade met de
   [Firmware Loader](https://github.com/Infineon/Firmware-loader) (`fw-loader --update-kp3`). Anders krijg je
   "unable to find CMSIS-DAP device" of "KitProg firmware is out of date".
1. Open de **Project Creator** van ModusToolbox, kies het bord **CY8CKIT-062-WIFI-BT** en als voorbeeld
   **CAPSENSE Buttons and Slider** (dat brengt de CapSense-instellingen en bibliotheken mee).
2. Vervang de map `source/` van dat project door de map `source/` van hier.
3. Bouw en flash: in Eclipse/VS Code **Program (KitProg3_MiniProg4)**, of in een terminal `make program`.

## De MIDI naar de synth krijgen

Standaard (`MIDI_DIN 0`) gaan de MIDI-bytes over de **USB-kabel van de KitProg** (een seriële poort,
115200 baud). De computer ziet dat nog niet als MIDI-toestel, dus er is een brug nodig:

- **Windows:** installeer [loopMIDI](https://www.tobias-erichsen.de/software/loopmidi.html) (maak een poort aan) en
  [Hairless MIDI<->Serial Bridge](https://projectgus.github.io/hairless-midiserial/): kies de COM-poort van de KitProg
  (KitProg3 USB-UART), baud 115200 (Preferences), en als MIDI Out de loopMIDI-poort.
- In de Modular Synth kies je bovenaan de loopMIDI-poort. Zet een *midi in*-module in het rack en patch
  `cv` → vco `v/oct` en `gate` → env `gate`.

Met `MIDI_DIN 1` stuurt de PSoC echte MIDI (31250 baud) op `MIDI_DIN_TX` (standaard P9_1). Via een
DIN-MIDI-schakeling en een USB-MIDI-interface werkt dat zonder brug, ook op een tablet.
