/*
 * main.c - PSoC 6 als MIDI-controller voor de Modular Synth.
 *
 *  - LDR (lichtsensor)  → toonhoogte, afgerond op de gekozen toonladder
 *  - CapSense BTN0      → gate: aanraken = noot aan, loslaten = noot uit
 *  - CapSense slider    → modulatiewiel (MIDI CC 1)
 *  - user button (SW2)  → volgende toonladder: majeur, mineur, pentatonisch, mineur pentatonisch,
 *                         blues, dorisch, chromatisch. De LED knippert zoveel keer als het nummer.
 *
 * Gebouwd voor de CY8CKIT-062-WIFI-BT met ModusToolbox (zie ../README.md).
 */
#include "cybsp.h"
#include "cyhal.h"
#include "cycfg.h"
#include "cycfg_capsense.h"

#include "config.h"
#include "midi_out.h"
#include "scales.h"

#include <stdbool.h>

#define CAPSENSE_INTR_PRIORITY  (7u)
#define CC_MOD_WHEEL            (1u)
#define CC_ALL_NOTES_OFF        (123u)

static volatile bool capsense_scan_complete = false;

static cyhal_adc_t adc;
static cyhal_adc_channel_t ldr_channel;

/* ---------- CapSense ---------- */

static void capsense_isr(void)
{
    Cy_CapSense_InterruptHandler(CYBSP_CSD_HW, &cy_capsense_context);
}

static void capsense_callback(cy_stc_active_scan_sns_t *active_scan)
{
    (void)active_scan;
    capsense_scan_complete = true;
}

static cy_rslt_t capsense_init(void)
{
    cy_rslt_t status = Cy_CapSense_Init(&cy_capsense_context);
    if (status != CY_RSLT_SUCCESS)
    {
        return status;
    }

    cyhal_system_set_isr(csd_interrupt_IRQn, csd_interrupt_IRQn, CAPSENSE_INTR_PRIORITY, &capsense_isr);
    NVIC_ClearPendingIRQ(csd_interrupt_IRQn);
    NVIC_EnableIRQ(csd_interrupt_IRQn);

    status = Cy_CapSense_Enable(&cy_capsense_context);
    if (status != CY_RSLT_SUCCESS)
    {
        return status;
    }
    return Cy_CapSense_RegisterCallback(CY_CAPSENSE_END_OF_SCAN_E, capsense_callback, &cy_capsense_context);
}

/* ---------- LDR ---------- */

static cy_rslt_t ldr_init(void)
{
    cy_rslt_t result = cyhal_adc_init(&adc, LDR_PIN, NULL);
    if (result == CY_RSLT_SUCCESS)
    {
        result = cyhal_adc_channel_init_diff(&ldr_channel, &adc, LDR_PIN, CYHAL_ADC_VNEG, NULL);
    }
    return result;
}

/* lichtwaarde 0..1, uitgevlakt zodat de noot niet heen en weer springt */
static float ldr_position(void)
{
    static int32_t smoothed = 0;
    static bool first = true;

    const int32_t raw = (int32_t)cyhal_adc_read_u16(&ldr_channel);
    if (first)
    {
        smoothed = raw;
        first = false;
    }
    else
    {
        smoothed += (raw - smoothed) / (int32_t)LDR_SMOOTHING;
    }

    const float position = ((float)smoothed - (float)LDR_DARK) / (float)(LDR_BRIGHT - LDR_DARK);
    return position < 0.0f ? 0.0f : (position > 1.0f ? 1.0f : position);
}

/* ---------- LED en knop ---------- */

static void blink(uint8_t times)
{
    for (uint8_t i = 0u; i < times; i++)
    {
        cyhal_gpio_write(CYBSP_USER_LED, CYBSP_LED_STATE_ON);
        cyhal_system_delay_ms(120u);
        cyhal_gpio_write(CYBSP_USER_LED, CYBSP_LED_STATE_OFF);
        cyhal_system_delay_ms(120u);
    }
}

/* true één keer per indrukken (met ontdendering) */
static bool user_button_pressed(void)
{
    static bool stable = false;
    static bool last_raw = false;
    static uint32_t same_ms = 0u;

    const bool raw = (cyhal_gpio_read(CYBSP_USER_BTN) == CYBSP_BTN_PRESSED);
    if (raw != last_raw)
    {
        last_raw = raw;
        same_ms = 0u;
        return false;
    }
    if (same_ms < BUTTON_DEBOUNCE_MS)
    {
        same_ms += LOOP_PERIOD_MS;
        if (same_ms >= BUTTON_DEBOUNCE_MS && raw != stable)
        {
            stable = raw;
            return stable; /* enkel bij indrukken, niet bij loslaten */
        }
    }
    return false;
}

static void handle_error(void)
{
    __disable_irq();
    CY_ASSERT(0);
    for (;;) { }
}

/* ---------- hoofdlus ---------- */

int main(void)
{
    if (cybsp_init() != CY_RSLT_SUCCESS)
    {
        handle_error();
    }
    __enable_irq();

    if (midi_out_init() != CY_RSLT_SUCCESS ||
        ldr_init() != CY_RSLT_SUCCESS ||
        cyhal_gpio_init(CYBSP_USER_BTN, CYHAL_GPIO_DIR_INPUT, CYBSP_USER_BTN_DRIVE, CYBSP_BTN_OFF) != CY_RSLT_SUCCESS ||
        cyhal_gpio_init(CYBSP_USER_LED, CYHAL_GPIO_DIR_OUTPUT, CYHAL_GPIO_DRIVE_STRONG, CYBSP_LED_STATE_OFF) != CY_RSLT_SUCCESS ||
        capsense_init() != CY_RSLT_SUCCESS)
    {
        handle_error();
    }

    uint8_t scale_index = 0u;
    bool gate = false;
    uint8_t playing_note = 0u;
    uint8_t last_mod = 0xFFu;

    midi_control_change(CC_ALL_NOTES_OFF, 0u); /* schone start in de synth */
    blink(1u);
    Cy_CapSense_ScanAllWidgets(&cy_capsense_context);

    for (;;)
    {
        /* toonladder wisselen */
        if (user_button_pressed())
        {
            scale_index = (uint8_t)((scale_index + 1u) % scale_count());
            blink((uint8_t)(scale_index + 1u));
        }

        /* lichtsensor → noot op de toonladder */
        const uint8_t note = scale_quantize(scale_get(scale_index), ldr_position(), BASE_NOTE, RANGE_OCTAVES);

        if (capsense_scan_complete)
        {
            capsense_scan_complete = false;
            Cy_CapSense_ProcessAllWidgets(&cy_capsense_context);

            /* BTN0 = gate */
            const bool touched = Cy_CapSense_IsSensorActive(CY_CAPSENSE_BUTTON0_WDGT_ID,
                                                            CY_CAPSENSE_BUTTON0_SNS0_ID,
                                                            &cy_capsense_context) != 0u;
            if (touched && !gate)
            {
                midi_note_on(note, MIDI_VELOCITY);
                playing_note = note;
                gate = true;
                cyhal_gpio_write(CYBSP_USER_LED, CYBSP_LED_STATE_ON);
            }
            else if (!touched && gate)
            {
                midi_note_off(playing_note);
                gate = false;
                cyhal_gpio_write(CYBSP_USER_LED, CYBSP_LED_STATE_OFF);
            }

            /* slider = modulatiewiel */
            const cy_stc_capsense_touch_t *slider = Cy_CapSense_GetTouchInfo(CY_CAPSENSE_LINEARSLIDER0_WDGT_ID,
                                                                              &cy_capsense_context);
            if (slider->numPosition > 0u)
            {
                const uint32_t resolution = cy_capsense_context.ptrWdConfig[CY_CAPSENSE_LINEARSLIDER0_WDGT_ID].xResolution;
                const uint8_t mod = (uint8_t)((slider->ptrPosition->x * 127u) / (resolution ? resolution : 1u));
                if (mod != last_mod)
                {
                    midi_control_change(CC_MOD_WHEEL, mod);
                    last_mod = mod;
                }
            }

            Cy_CapSense_ScanAllWidgets(&cy_capsense_context);
        }

        /* licht veranderd terwijl je de gate aanraakt: legato naar de nieuwe noot
         * (eerst de nieuwe aan, dan de oude uit, zodat de gate in de synth niet wegvalt) */
        if (gate && note != playing_note)
        {
            midi_note_on(note, MIDI_VELOCITY);
            midi_note_off(playing_note);
            playing_note = note;
        }

        cyhal_system_delay_ms(LOOP_PERIOD_MS);
    }
}
