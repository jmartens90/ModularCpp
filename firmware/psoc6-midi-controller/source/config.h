/*
 * config.h - instellingen van de PSoC 6 MIDI-controller.
 * Pas hier de pinnen en het MIDI-gedrag aan; de rest van de code hoeft niet te veranderen.
 */
#ifndef CONFIG_H
#define CONFIG_H

#include "cybsp.h"

/* ---------- MIDI-uitgang ----------
 * MIDI_DIN = 0: MIDI-bytes over de USB-UART van de KitProg (115200 baud). Op de computer zet
 *               een seriële-naar-MIDI-brug (bv. Hairless MIDI + loopMIDI) ze om naar een MIDI-poort.
 * MIDI_DIN = 1: echte MIDI (31250 baud) op MIDI_DIN_TX, voor een 5-pins DIN-stekker of een
 *               USB-MIDI-interface (werkt dan ook op een tablet).
 */
#define MIDI_DIN            0
#define MIDI_DIN_TX         P9_1          /* enkel gebruikt als MIDI_DIN = 1 */
#define MIDI_CHANNEL        0u            /* 0 = MIDI-kanaal 1 */
#define MIDI_VELOCITY       100u

/* ---------- LDR (lichtgevoelige weerstand) ----------
 * Schakeling: 3V3 — LDR — LDR_PIN — 10 kΩ — GND. Meer licht = hogere spanning = hogere noot.
 * P10_0 = A0 op de Arduino-header van de CY8CKIT-062-WIFI-BT.
 */
#define LDR_PIN             P10_0
#define LDR_SMOOTHING       8u            /* hoe hoger, hoe rustiger (en trager) de toonhoogte */
#define LDR_DARK            2000u         /* ADC-waarde (0..65535) bij hand erover: laagste noot */
#define LDR_BRIGHT          50000u        /* ADC-waarde in vol licht: hoogste noot */

/* ---------- toonhoogte ---------- */
#define BASE_NOTE           48u           /* C3: de laagste noot */
#define RANGE_OCTAVES       2u            /* zoveel octaven over het hele lichtbereik */

/* ---------- timing ---------- */
#define LOOP_PERIOD_MS      5u
#define BUTTON_DEBOUNCE_MS  30u

#endif /* CONFIG_H */
