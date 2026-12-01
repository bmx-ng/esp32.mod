/* LP Core implementations of the portable Embedded.Hardware.GPIO entry points. */
#include <stdint.h>
#include "soc/soc_caps.h"
#include "ulp_lp_core_gpio.h"

static int lp_gpio_valid(uint32_t pin)
{
    return pin < SOC_RTCIO_PIN_COUNT;
}

/* Portable configuration getters report changes made through this module. */
static uint8_t lp_direction[SOC_RTCIO_PIN_COUNT];
static uint8_t lp_output[SOC_RTCIO_PIN_COUNT];
static uint8_t lp_pull_up[SOC_RTCIO_PIN_COUNT];
static uint8_t lp_pull_down[SOC_RTCIO_PIN_COUNT];

int32_t bmx_embedded_gpio_is_valid(uint32_t pin)
{
    return lp_gpio_valid(pin);
}

int32_t bmx_embedded_gpio_is_output_capable(uint32_t pin) { return lp_gpio_valid(pin); }
int32_t bmx_embedded_gpio_is_pull_capable(uint32_t pin) { return lp_gpio_valid(pin); }
int32_t bmx_embedded_gpio_is_pull_up_capable(uint32_t pin) { return lp_gpio_valid(pin); }
int32_t bmx_embedded_gpio_is_pull_down_capable(uint32_t pin) { return lp_gpio_valid(pin); }

int32_t bmx_embedded_gpio_init(uint32_t pin)
{
    if (!lp_gpio_valid(pin)) return 0;
    ulp_lp_core_gpio_init((lp_io_num_t)pin);
    ulp_lp_core_gpio_input_enable((lp_io_num_t)pin);
    ulp_lp_core_gpio_output_disable((lp_io_num_t)pin);
    ulp_lp_core_gpio_pullup_disable((lp_io_num_t)pin);
    ulp_lp_core_gpio_pulldown_disable((lp_io_num_t)pin);
    ulp_lp_core_gpio_set_output_mode((lp_io_num_t)pin, RTCIO_LL_OUTPUT_NORMAL);
    lp_direction[pin] = lp_output[pin] = lp_pull_up[pin] = lp_pull_down[pin] = 0;
    return 1;
}

int32_t bmx_embedded_gpio_set_direction(uint32_t pin, int32_t direction)
{
    if (!lp_gpio_valid(pin) || (direction != 0 && direction != 1)) return 0;
    if (direction) {
        ulp_lp_core_gpio_input_enable((lp_io_num_t)pin);
        ulp_lp_core_gpio_output_enable((lp_io_num_t)pin);
    } else {
        ulp_lp_core_gpio_input_enable((lp_io_num_t)pin);
        ulp_lp_core_gpio_output_disable((lp_io_num_t)pin);
    }
    lp_direction[pin] = (uint8_t)direction;
    return 1;
}

int32_t bmx_embedded_gpio_get_direction(uint32_t pin)
{
    return lp_gpio_valid(pin) ? lp_direction[pin] : 0;
}

int32_t bmx_embedded_gpio_set_input(uint32_t pin)
{
    return bmx_embedded_gpio_set_direction(pin, 0);
}

int32_t bmx_embedded_gpio_set_output(uint32_t pin)
{
    return bmx_embedded_gpio_set_direction(pin, 1);
}

int32_t bmx_embedded_gpio_get(uint32_t pin)
{
    if (!lp_gpio_valid(pin)) return 0;
    return ulp_lp_core_gpio_get_level((lp_io_num_t)pin) != 0;
}

int32_t bmx_embedded_gpio_put(uint32_t pin, int32_t value)
{
    if (!lp_gpio_valid(pin)) return 0;
    ulp_lp_core_gpio_set_level((lp_io_num_t)pin, value != 0);
    lp_output[pin] = value != 0;
    return 1;
}

int32_t bmx_embedded_gpio_get_output(uint32_t pin)
{
    return lp_gpio_valid(pin) ? lp_output[pin] : 0;
}

int32_t bmx_embedded_gpio_set_pulls(uint32_t pin, int32_t pull_up, int32_t pull_down)
{
    if (!lp_gpio_valid(pin)) return 0;
    if (pull_up) ulp_lp_core_gpio_pullup_enable((lp_io_num_t)pin);
    else ulp_lp_core_gpio_pullup_disable((lp_io_num_t)pin);
    if (pull_down) ulp_lp_core_gpio_pulldown_enable((lp_io_num_t)pin);
    else ulp_lp_core_gpio_pulldown_disable((lp_io_num_t)pin);
    lp_pull_up[pin] = pull_up != 0;
    lp_pull_down[pin] = pull_down != 0;
    return 1;
}

int32_t bmx_embedded_gpio_pull_up(uint32_t pin) { return bmx_embedded_gpio_set_pulls(pin, 1, 0); }
int32_t bmx_embedded_gpio_pull_down(uint32_t pin) { return bmx_embedded_gpio_set_pulls(pin, 0, 1); }
int32_t bmx_embedded_gpio_disable_pulls(uint32_t pin) { return bmx_embedded_gpio_set_pulls(pin, 0, 0); }
int32_t bmx_embedded_gpio_is_pulled_up(uint32_t pin) { return lp_gpio_valid(pin) ? lp_pull_up[pin] : 0; }
int32_t bmx_embedded_gpio_is_pulled_down(uint32_t pin) { return lp_gpio_valid(pin) ? lp_pull_down[pin] : 0; }

int32_t bmx_esp32_lp_gpio_set_open_drain(uint32_t pin, int32_t enabled)
{
    if (!lp_gpio_valid(pin)) return 0;
    ulp_lp_core_gpio_set_output_mode((lp_io_num_t)pin,
        enabled ? RTCIO_LL_OUTPUT_OD : RTCIO_LL_OUTPUT_NORMAL);
    return 1;
}

int32_t bmx_embedded_gpio_is_irq_capable(uint32_t pin)
{
    return lp_gpio_valid(pin);
}

int32_t bmx_embedded_gpio_set_irq_enabled(uint32_t pin, uint32_t event_mask, int32_t enabled)
{
    if (!lp_gpio_valid(pin)) return 0;
    gpio_int_type_t trigger = GPIO_INTR_DISABLE;
    if (enabled) {
        switch (event_mask) {
        case 1: trigger = GPIO_INTR_LOW_LEVEL; break;
        case 2: trigger = GPIO_INTR_HIGH_LEVEL; break;
        case 4: trigger = GPIO_INTR_NEGEDGE; break;
        case 8: trigger = GPIO_INTR_POSEDGE; break;
        case 12: trigger = GPIO_INTR_ANYEDGE; break;
        default: return 0;
        }
    }
    ulp_lp_core_gpio_intr_enable((lp_io_num_t)pin, trigger);
    return 1;
}
