/* ESP32-P4 LP ADC1. The HP side initializes and owns channel configuration. */
#include <stdint.h>
#include "hal/adc_ll.h"
#include "ulp_lp_core_cpu_freq_shared.h"
#include "ulp_lp_core_utils.h"
extern int32_t bmx_esp32_lp_irq_adc_busy(void);

__attribute__((used, retain)) volatile uint32_t bmx_lp_adc_prepared_mask;

int32_t bmx_embedded_adc_is_valid_pin(uint32_t pin)
{
    return pin >= 16 && pin <= 23;
}

uint32_t bmx_embedded_adc_resolution_bits(uint32_t pin)
{
    return bmx_embedded_adc_is_valid_pin(pin) ? 12 : 0;
}

uint32_t bmx_embedded_adc_maximum_value(uint32_t pin)
{
    return bmx_embedded_adc_is_valid_pin(pin) ? 4095 : 0;
}

int32_t bmx_embedded_adc_read_raw(uint32_t pin, uint32_t *value)
{
    if (!value || !bmx_embedded_adc_is_valid_pin(pin) || bmx_esp32_lp_irq_adc_busy()) return 0;
    adc_channel_t channel = (adc_channel_t)(pin - 16);
    if (!(bmx_lp_adc_prepared_mask & (UINT32_C(1) << channel))) return 0;

    const uint32_t event = ADC_LL_EVENT_ADC1_ONESHOT_DONE;
    adc_oneshot_ll_clear_event(event);
    adc_oneshot_ll_disable_all_unit();
    adc_oneshot_ll_enable(ADC_UNIT_1);
    adc_oneshot_ll_set_channel(ADC_UNIT_1, channel);
    adc_oneshot_ll_start(ADC_UNIT_1);

    /* Match IDF's LP oneshot sequence but bound the conversion wait so
       ADC failure cannot keep the LP processor awake indefinitely. */
    uint32_t start = ulp_lp_core_get_cpu_cycles();
    while (!adc_oneshot_ll_get_event(event)) {
        if (ulp_lp_core_get_cpu_cycles() - start >= LP_CORE_CPU_FREQUENCY_HZ / 100U) {
            adc_oneshot_ll_disable_all_unit();
            adc_oneshot_ll_clear_event(event);
            return 0;
        }
    }
    uint32_t raw = adc_oneshot_ll_get_raw_result(ADC_UNIT_1);
    adc_oneshot_ll_disable_all_unit();
    adc_oneshot_ll_clear_event(event);
    if (raw > 4095) return 0;
    *value = raw;
    return 1;
}
