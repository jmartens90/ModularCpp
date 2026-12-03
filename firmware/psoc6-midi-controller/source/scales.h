/*
 * scales.h - toonladders waarop de LDR-noot wordt afgerond (gekwantiseerd).
 */
#ifndef SCALES_H
#define SCALES_H

#include <stdint.h>

typedef struct
{
    const char *name;
    const uint8_t *steps;   /* halve tonen boven de grondtoon, binnen één octaaf */
    uint8_t count;
} scale_t;

uint8_t scale_count(void);
const scale_t *scale_get(uint8_t index);

/* positie 0..1 (licht) → MIDI-noot op de toonladder, over 'octaves' octaven vanaf 'base' */
uint8_t scale_quantize(const scale_t *scale, float position, uint8_t base, uint8_t octaves);

#endif /* SCALES_H */
