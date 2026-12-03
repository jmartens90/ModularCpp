/*
 * midi_out.c - MIDI-berichten (3 bytes) over de UART van de KitProg of een DIN-uitgang.
 */
#include "midi_out.h"

#include "config.h"
#include "cyhal.h"

#define MIDI_BAUD_USB   115200u
#define MIDI_BAUD_DIN   31250u

static cyhal_uart_t uart;

cy_rslt_t midi_out_init(void)
{
    const cyhal_uart_cfg_t cfg =
    {
        .data_bits = 8u,
        .stop_bits = 1u,
        .parity = CYHAL_UART_PARITY_NONE,
        .rx_buffer = NULL,
        .rx_buffer_size = 0u,
    };

#if MIDI_DIN
    const cyhal_gpio_t tx = MIDI_DIN_TX;
    const cyhal_gpio_t rx = NC;
    const uint32_t baud = MIDI_BAUD_DIN;
#else
    const cyhal_gpio_t tx = CYBSP_DEBUG_UART_TX;   /* via de KitProg naar de USB-poort */
    const cyhal_gpio_t rx = CYBSP_DEBUG_UART_RX;
    const uint32_t baud = MIDI_BAUD_USB;
#endif

    cy_rslt_t result = cyhal_uart_init(&uart, tx, rx, NC, NC, NULL, &cfg);
    if (result == CY_RSLT_SUCCESS)
    {
        uint32_t actual;
        result = cyhal_uart_set_baud(&uart, baud, &actual);
    }
    return result;
}

static void send3(uint8_t status, uint8_t data1, uint8_t data2)
{
    uint8_t message[3] = { (uint8_t)(status | (MIDI_CHANNEL & 0x0Fu)), (uint8_t)(data1 & 0x7Fu), (uint8_t)(data2 & 0x7Fu) };
    size_t size = sizeof(message);
    (void)cyhal_uart_write(&uart, message, &size);
}

void midi_note_on(uint8_t note, uint8_t velocity)
{
    send3(0x90u, note, velocity);
}

void midi_note_off(uint8_t note)
{
    send3(0x80u, note, 0u);
}

void midi_control_change(uint8_t controller, uint8_t value)
{
    send3(0xB0u, controller, value);
}
