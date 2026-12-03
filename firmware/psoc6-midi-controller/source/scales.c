/*
 * scales.c - de toonladders en het afronden van een lichtwaarde naar een noot.
 */
#include "scales.h"

static const uint8_t major[]           = {0, 2, 4, 5, 7, 9, 11};
static const uint8_t minor[]           = {0, 2, 3, 5, 7, 8, 10};
static const uint8_t pentatonic[]      = {0, 2, 4, 7, 9};
static const uint8_t minor_pentatonic[]= {0, 3, 5, 7, 10};
static const uint8_t blues[]           = {0, 3, 5, 6, 7, 10};
static const uint8_t dorian[]          = {0, 2, 3, 5, 7, 9, 10};
static const uint8_t chromatic[]       = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};

#define SCALE(name, arr) { name, arr, (uint8_t)(sizeof(arr) / sizeof(arr[0])) }

/* volgorde = volgorde waarin de user button ze overloopt */
static const scale_t scales[] =
{
    SCALE("majeur", major),
    SCALE("mineur", minor),
    SCALE("pentatonisch", pentatonic),
    SCALE("mineur pentatonisch", minor_pentatonic),
    SCALE("blues", blues),
    SCALE("dorisch", dorian),
    SCALE("chromatisch", chromatic),
};

uint8_t scale_count(void)
{
    return (uint8_t)(sizeof(scales) / sizeof(scales[0]));
}

const scale_t *scale_get(uint8_t index)
{
    return &scales[index % scale_count()];
}

uint8_t scale_quantize(const scale_t *scale, float position, uint8_t base, uint8_t octaves)
{
    if (position < 0.0f) position = 0.0f;
    if (position > 1.0f) position = 1.0f;

    /* alle noten van de toonladder over het bereik, plus de grondtoon bovenaan */
    const uint16_t total = (uint16_t)(scale->count * octaves + 1u);
    uint16_t degree = (uint16_t)(position * (float)(total - 1u) + 0.5f);
    if (degree >= total) degree = (uint16_t)(total - 1u);

    const uint16_t octave = degree / scale->count;
    const uint16_t step = degree % scale->count;
    const uint16_t note = base + octave * 12u + scale->steps[step];
    return (uint8_t)(note > 127u ? 127u : note);
}
