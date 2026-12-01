/* Single foreground participant on each CPU; no ISR or nested acquisition.
 * Peterson mutual exclusion with explicit RISC-V ordering; no RTC AMO assumption.
 * One non-overwriting polled message slot in each direction. */
#include <stdint.h>
#include "soc/soc_caps.h"
int32_t bmx_esp32_lp_async_mailbox_active(void);
static int notification_active;
#ifdef BMX_SYNC_HP
#include "lp_core_mailbox.h"
#else
#include "ulp_lp_core_mailbox.h"
#endif
#ifdef BMX_SYNC_HP
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#if SOC_LP_MAILBOX_SUPPORTED
#include "esp_intr_alloc.h"
#include "freertos/semphr.h"
#include "soc/interrupts.h"
#include "hal/lp_mailbox_ll.h"
static SemaphoreHandle_t mailbox_signal;
static intr_handle_t mailbox_interrupt;
static volatile uint32_t mailbox_interrupts;
static void mailbox_isr(void *arg)
{
    (void)arg;
    uint32_t status = lp_mailbox_ll_hp_intr_status(&LP_MAILBOX) & ((1U << 8) | 1U);
    if (status) lp_mailbox_ll_hp_intr_clear(&LP_MAILBOX, status);
    if (status & 1U) {
        mailbox_interrupts++;
        BaseType_t awoken = pdFALSE;
        xSemaphoreGiveFromISR(mailbox_signal, &awoken);
        if (awoken) portYIELD_FROM_ISR();
    }
}
#endif
#define SELF 0
#define SHARED(name) ulp_bmx_sync_##name
typedef int64_t tick_t;
static tick_t now(void) { return esp_timer_get_time(); }
static tick_t ticks(uint32_t ms) { return (tick_t)ms * 1000; }
#else
#include "ulp_lp_core_utils.h"
#include "ulp_lp_core_interrupts.h"
#include "ulp_lp_core_cpu_freq_shared.h"
#if !SOC_LP_MAILBOX_SUPPORTED && SOC_LP_CORE_SINGLE_INTERRUPT_VECTOR
/* On C5/C6 the LP PMU vector carries the software mailbox interrupt.
 * IDF's software mailbox defines the SW handler, but the single-vector
 * dispatch table calls the PMU entry instead. */
extern void ulp_lp_core_sw_intr_handler(void);
static volatile uint32_t async_receive_remaining;
static volatile uint32_t async_rearm_pending;
void LP_CORE_ISR_ATTR ulp_lp_core_lp_pmu_intr_handler(void)
{
    /* IDF's software mailbox takes a shared critical section inside its
     * handler. Its exit path enables global LP interrupts, so keep this PMU
     * source masked until the handler clears the pending signal. */
    ulp_lp_core_sw_intr_from_hp_enable(false);
    ulp_lp_core_sw_intr_handler();
    /* Reenable from foreground after the ISR has returned. The PMU status
     * clear has not necessarily settled while this vector is still active. */
    async_rearm_pending = async_receive_remaining != 0;
}
#endif
#if SOC_LP_MAILBOX_SUPPORTED
#include "ulp_lp_core_mailbox_impl_shared.h"
#include "hal/lp_mailbox_ll.h"
static volatile uint32_t mailbox_interrupts;
static void mailbox_isr(void)
{
    uint32_t status = lp_mailbox_ll_lp_intr_status(&LP_MAILBOX) & ((1U << 8) | 1U);
    if (status) lp_mailbox_ll_lp_intr_clear(&LP_MAILBOX, status);
    if (status & (1U << 8)) {
        mailbox_interrupts++;
    }
}
#endif
#define SELF 1
#define SHARED(name) bmx_sync_##name
typedef uint32_t tick_t;
static tick_t now(void) { return ulp_lp_core_get_cpu_cycles(); }
static tick_t ticks(uint32_t ms) { return ms * (LP_CORE_CPU_FREQUENCY_HZ / 1000U); }
#define SLOT(name) __attribute__((used, retain)) volatile uint32_t bmx_sync_##name
SLOT(want0); SLOT(want1); SLOT(turn);
SLOT(full0); SLOT(full1); SLOT(value0); SLOT(value1);
SLOT(notify0); SLOT(notify1);
SLOT(async_mode0); SLOT(async_mode1);
#endif

/* The IDF-generated HP declarations are ordinary globals; force volatile
 * accesses on both cores, without changing their generated declarations. */
#define WORD(name) (*(volatile uint32_t *)&SHARED(name))
#if SELF == 0
#define WANT WORD(want0)
#define OTHER WORD(want1)
#define OUT_FULL WORD(full0)
#define IN_FULL WORD(full1)
#define OUT_VALUE WORD(value0)
#define IN_VALUE WORD(value1)
#define NOTIFY WORD(notify0)
#define PEER_NOTIFY WORD(notify1)
#define ASYNC_MODE WORD(async_mode0)
#define PEER_ASYNC_MODE WORD(async_mode1)
#else
#define WANT WORD(want1)
#define OTHER WORD(want0)
#define OUT_FULL WORD(full1)
#define IN_FULL WORD(full0)
#define OUT_VALUE WORD(value1)
#define IN_VALUE WORD(value0)
#define NOTIFY WORD(notify1)
#define PEER_NOTIFY WORD(notify0)
#define ASYNC_MODE WORD(async_mode1)
#define PEER_ASYNC_MODE WORD(async_mode0)
#endif
#define PEER (1-SELF)

void bmx_esp32_lp_memory_barrier(void) { __asm__ volatile("fence rw, rw" ::: "memory"); }

int32_t bmx_esp32_lp_lock(uint32_t ms)
{
    if (ms > 10000 || WANT) return 0;
    WANT = 1;
    bmx_esp32_lp_memory_barrier();
    WORD(turn) = PEER;
    bmx_esp32_lp_memory_barrier();
    tick_t start = now(), limit = ticks(ms);
    while (OTHER && WORD(turn) == PEER) {
        if (now() - start >= limit) {
            WANT = 0;
            bmx_esp32_lp_memory_barrier();
            return 0;
        }
    }
    bmx_esp32_lp_memory_barrier();
    return 1;
}
int32_t bmx_esp32_lp_unlock(void)
{
    if (!WANT) return 0;
    bmx_esp32_lp_memory_barrier();
    WANT = 0;
    bmx_esp32_lp_memory_barrier();
    return 1;
}
int32_t bmx_esp32_lp_mailbox_send(uint32_t value)
{
    if (OUT_FULL) return 0;
    bmx_esp32_lp_memory_barrier();
    OUT_VALUE = value;
    bmx_esp32_lp_memory_barrier();
    OUT_FULL = 1;
#if SOC_LP_MAILBOX_SUPPORTED
    /* Shared data is committed before ringing the hardware doorbell. */
    if (NOTIFY && PEER_NOTIFY) {
        lp_mailbox_ll_set_message(&LP_MAILBOX, SELF ? 0 : 8, 1);
        /* Writing also sets our own raw bit; never leave it pending. */
#ifdef BMX_SYNC_HP
        lp_mailbox_ll_hp_intr_clear(&LP_MAILBOX, 1U << 8);
#else
        lp_mailbox_ll_lp_intr_clear(&LP_MAILBOX, 1U);
#endif
    }
#endif
    return 1;
}
int32_t bmx_esp32_lp_mailbox_receive(uint32_t *value)
{
    if (!value || !IN_FULL) return 0;
    bmx_esp32_lp_memory_barrier();
    *value = IN_VALUE;
    bmx_esp32_lp_memory_barrier();
    IN_FULL = 0;
    return 1;
}

int32_t bmx_esp32_lp_mailbox_enable_notifications(void)
{
#if SOC_LP_MAILBOX_SUPPORTED
    if (bmx_esp32_lp_async_mailbox_active() || ASYNC_MODE || PEER_ASYNC_MODE) return 0;
#ifdef BMX_SYNC_HP
    if (!mailbox_signal) {
        mailbox_signal = xSemaphoreCreateBinary();
        if (!mailbox_signal) return 0;
        lp_mailbox_ll_enable_clock(&LP_MAILBOX);
        lp_mailbox_ll_hp_intr_clear(&LP_MAILBOX, 1U);
        if (esp_intr_alloc(ETS_MB_HP_INTR_SOURCE, 0, mailbox_isr, NULL,
                           &mailbox_interrupt) != ESP_OK) {
            vSemaphoreDelete(mailbox_signal);
            mailbox_signal = NULL;
            return 0;
        }
        lp_mailbox_ll_hp_intr_enable_mask(&LP_MAILBOX, 1U);
    }
#else
    lp_mailbox_ll_enable_clock(&LP_MAILBOX);
    lp_core_mailbox_impl_set_intr_handler(lp_core_mailbox_impl_get_context(), mailbox_isr);
    lp_mailbox_ll_lp_intr_enable_mask(&LP_MAILBOX, 1U << 8);
    ulp_lp_core_intr_enable();
#endif
    NOTIFY = 1;
    bmx_esp32_lp_memory_barrier();
    notification_active = 1;
    return 1;
#else
    return 0;
#endif
}

/* IDF's asynchronous receive callback runs in interrupt context. Keep the
 * callback native and hand values to foreground BlitzMax through a bounded
 * single-producer/single-consumer queue. This protocol and the legacy P4
 * doorbell cannot own the hardware mailbox at the same time. */
#define ASYNC_CAPACITY 16U
static lp_mailbox_t async_mailbox;
static uint32_t async_values[ASYNC_CAPACITY];
static uint32_t async_head, async_tail, async_dropped;
static int async_active;

int32_t bmx_esp32_lp_async_mailbox_active(void) { return async_active; }

static void async_received(lp_message_t message)
{
#if !defined(BMX_SYNC_HP) && !SOC_LP_MAILBOX_SUPPORTED && SOC_LP_CORE_SINGLE_INTERRUPT_VECTOR
    if (async_receive_remaining) async_receive_remaining--;
#endif
    uint32_t head = __atomic_load_n(&async_head, __ATOMIC_RELAXED);
    uint32_t tail = __atomic_load_n(&async_tail, __ATOMIC_ACQUIRE);
    if (head - tail == ASYNC_CAPACITY) {
        __atomic_add_fetch(&async_dropped, 1, __ATOMIC_RELAXED);
        return;
    }
    async_values[head % ASYNC_CAPACITY] = (uint32_t)message;
    __atomic_store_n(&async_head, head + 1, __ATOMIC_RELEASE);
}

int32_t bmx_esp32_lp_async_mailbox_init(void)
{
    if (async_active) return 1;
    if (notification_active || NOTIFY || PEER_NOTIFY) return 0;
    if (lp_core_mailbox_init(&async_mailbox, NULL) != ESP_OK) return 0;
    async_active = 1;
    ASYNC_MODE = 1;
    bmx_esp32_lp_memory_barrier();
    return 1;
}

int32_t bmx_esp32_lp_async_mailbox_send(uint32_t value)
{
    return async_active && lp_core_mailbox_send_async(async_mailbox, (lp_message_t)value) == ESP_OK;
}

int32_t bmx_esp32_lp_async_mailbox_send_confirmed(uint32_t value, uint32_t timeout_ms)
{
    if (!async_active || timeout_ms > 10000) return 0;
#ifdef BMX_SYNC_HP
    TickType_t timeout = timeout_ms ? pdMS_TO_TICKS(timeout_ms) : 0;
    if (timeout_ms && !timeout) timeout = 1;
    return lp_core_mailbox_send(async_mailbox, (lp_message_t)value, timeout) == ESP_OK;
#else
    return lp_core_mailbox_send(async_mailbox, (lp_message_t)value,
                                (int32_t)ticks(timeout_ms)) == ESP_OK;
#endif
}

int32_t bmx_esp32_lp_async_mailbox_deinit(void)
{
    if (!async_active) return 1;
#if !defined(BMX_SYNC_HP) && !SOC_LP_MAILBOX_SUPPORTED && SOC_LP_CORE_SINGLE_INTERRUPT_VECTOR
    async_receive_remaining = 0;
    async_rearm_pending = 0;
#endif
    lp_core_mailbox_receive_async_cancel(async_mailbox, NULL);
    lp_core_mailbox_deinit(async_mailbox);
    async_active = 0;
    ASYNC_MODE = 0;
    async_head = async_tail = async_dropped = 0;
    bmx_esp32_lp_memory_barrier();
    return 1;
}

int32_t bmx_esp32_lp_async_mailbox_start(uint32_t count)
{
    if (!async_active || !count) return 0;
#if !defined(BMX_SYNC_HP) && !SOC_LP_MAILBOX_SUPPORTED && SOC_LP_CORE_SINGLE_INTERRUPT_VECTOR
    async_receive_remaining = count;
    async_rearm_pending = 0;
#endif
    esp_err_t result = lp_core_mailbox_receive_async(async_mailbox, count, async_received);
#if !defined(BMX_SYNC_HP) && !SOC_LP_MAILBOX_SUPPORTED && SOC_LP_CORE_SINGLE_INTERRUPT_VECTOR
    if (result != ESP_OK) async_receive_remaining = 0;
#endif
#ifndef BMX_SYNC_HP
    if (result == ESP_OK) ulp_lp_core_intr_enable();
#endif
    return result == ESP_OK;
}

int32_t bmx_esp32_lp_async_mailbox_cancel(uint32_t *remaining)
{
#if !defined(BMX_SYNC_HP) && !SOC_LP_MAILBOX_SUPPORTED && SOC_LP_CORE_SINGLE_INTERRUPT_VECTOR
    async_receive_remaining = 0;
    async_rearm_pending = 0;
#endif
    return async_active &&
        lp_core_mailbox_receive_async_cancel(async_mailbox, remaining) == ESP_OK;
}

int32_t bmx_esp32_lp_async_mailbox_read(uint32_t *value)
{
    if (!value) return 0;
    uint32_t tail = __atomic_load_n(&async_tail, __ATOMIC_RELAXED);
    if (tail == __atomic_load_n(&async_head, __ATOMIC_ACQUIRE)) {
#if !defined(BMX_SYNC_HP) && !SOC_LP_MAILBOX_SUPPORTED && SOC_LP_CORE_SINGLE_INTERRUPT_VECTOR
        if (async_rearm_pending && async_receive_remaining) {
            async_rearm_pending = 0;
            __asm__ volatile("fence iorw, iorw" ::: "memory");
            ulp_lp_core_sw_intr_from_hp_enable(true);
        }
#endif
        return 0;
    }
    *value = async_values[tail % ASYNC_CAPACITY];
    __atomic_store_n(&async_tail, tail + 1, __ATOMIC_RELEASE);
#if !defined(BMX_SYNC_HP) && !SOC_LP_MAILBOX_SUPPORTED && SOC_LP_CORE_SINGLE_INTERRUPT_VECTOR
    if (async_rearm_pending && async_receive_remaining) {
        async_rearm_pending = 0;
        __asm__ volatile("fence iorw, iorw" ::: "memory");
        ulp_lp_core_sw_intr_from_hp_enable(true);
    }
#endif
    return 1;
}

uint32_t bmx_esp32_lp_async_mailbox_dropped(void)
{
    return __atomic_load_n(&async_dropped, __ATOMIC_RELAXED);
}

#ifndef BMX_SYNC_HP
/* Replaced by the compiler when the LP source declares one callback. */
__attribute__((weak)) int32_t bmx_esp32_lp_async_mailbox_dispatch(void)
{
    return 0;
}
#endif

uint32_t bmx_esp32_lp_mailbox_notification_count(void)
{
#if SOC_LP_MAILBOX_SUPPORTED
    return mailbox_interrupts;
#else
    return 0;
#endif
}

int32_t bmx_esp32_lp_mailbox_wait(void)
{
#if SOC_LP_MAILBOX_SUPPORTED
    if (!NOTIFY) return 0;
#ifdef BMX_SYNC_HP
    while (!IN_FULL) {
        if (xSemaphoreTake(mailbox_signal, portMAX_DELAY) != pdTRUE) return 0;
    }
#else
    /* Keep the mailbox interrupt pending between the empty check and WFI. */
    for (;;) {
        __asm__ volatile("csrc mstatus, %0" :: "r"(8) : "memory");
        if (IN_FULL) {
            __asm__ volatile("csrs mstatus, %0" :: "r"(8) : "memory");
            break;
        }
        __asm__ volatile("wfi" ::: "memory");
        __asm__ volatile("csrs mstatus, %0" :: "r"(8) : "memory");
    }
#endif
    return 1;
#else
    return 0;
#endif
}
