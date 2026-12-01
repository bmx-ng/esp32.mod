#include <stdint.h>
#include "ulp_lp_core_utils.h"
#include "ulp_lp_core_lp_timer_shared.h"
#include "ulp_lp_core_memory_shared.h"

void bmx_esp32_lp_delay_ms(int32_t milliseconds)
{
    /* Keep each native delay within the safe microsecond conversion range. */
    while (milliseconds > 1000) {
        ulp_lp_core_delay_us(1000000);
        milliseconds -= 1000;
    }
    if (milliseconds > 0) ulp_lp_core_delay_us((uint32_t)milliseconds * 1000);
}

void bmx_esp32_lp_sleep(void)
{
    /* Match the ESP-IDF entry point return path: arm the next alarm before halt. */
    uint64_t ticks = ulp_lp_core_memory_shared_cfg_get()->sleep_duration_ticks;
    if (ticks) ulp_lp_core_lp_timer_set_wakeup_ticks(ticks);
    ulp_lp_core_halt();
}

void bmx_esp32_lp_stop(void)
{
    ulp_lp_core_lp_timer_disable();
    ulp_lp_core_stop_lp_core();
}

int32_t bmx_esp32_lp_set_timer(int32_t milliseconds)
{
    if (milliseconds <= 0) return 0;
    ulp_lp_core_lp_timer_set_wakeup_time((uint64_t)(uint32_t)milliseconds * 1000U);
    return 1;
}

void bmx_esp32_lp_timer_interrupt(int32_t enabled)
{
    ulp_lp_core_lp_timer_intr_enable(enabled != 0);
    if (!enabled) ulp_lp_core_lp_timer_intr_clear();
}
