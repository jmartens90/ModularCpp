/*
 * midi_out.h - MIDI-berichten versturen over een UART.
 */
#ifndef MIDI_OUT_H
#define MIDI_OUT_H

#include <stdint.h>
#include "cy_result.h"

cy_rslt_t midi_out_init(void);
void midi_note_on(uint8_t note, uint8_t velocity);
void midi_note_off(uint8_t note);
void midi_control_change(uint8_t controller, uint8_t value);

#endif /* MIDI_OUT_H */
