/* Portable LP SPI transfers. HP owns pin/clock/format configuration. */
#include <stdint.h>
#include <stddef.h>
#include "hal/lp_spi_ll.h"
#include "ulp_lp_core_cpu_freq_shared.h"
#include "ulp_lp_core_utils.h"
#include "ulp_lp_core_interrupts.h"

__attribute__((used, retain)) volatile uint32_t bmx_lp_spi_pins;
__attribute__((used, retain)) volatile uint32_t bmx_lp_spi_baudrate;

#define SPI_HW LP_SPI_LL_GET_HW()
#define SPI_WAIT_CYCLES (LP_CORE_CPU_FREQUENCY_HZ / 2U)
/* Avoid W15, which is reused for longer hardware transactions. */
#define SPI_CHUNK_BYTES 60

/* One foreground SPI client. The ISR only acknowledges and publishes an event;
 * buffer access and subsequent chunks remain in foreground code. */
static struct {
    const uint8_t *source;
    uint8_t *destination;
    uint32_t repeated;
    int32_t length;
    int32_t completed;
    uint32_t chunk;
    uint32_t started;
    volatile uint32_t signaled;
    uint32_t active;
} async_transfer;
static volatile uint32_t spi_interrupt_count;

void LP_CORE_ISR_ATTR ulp_lp_core_lp_spi_intr_handler(void)
{
    if (lp_spi_ll_get_int_trans_done(SPI_HW)) {
        lp_spi_ll_clear_int_trans_done(SPI_HW);
        spi_interrupt_count++;
        async_transfer.signaled = 1;
    }
}

uint32_t bmx_embedded_spi_transfer_interrupt_count(void) { return spi_interrupt_count; }

int32_t bmx_embedded_spi_controller_count(void) { return 1; }
int32_t bmx_embedded_spi_default_controller(void) { return 0; }
uint32_t bmx_embedded_spi_get_baudrate(int32_t controller)
{
    return controller == 0 ? bmx_lp_spi_baudrate : 0;
}
static uint32_t configured_pin(unsigned shift)
{
    return bmx_lp_spi_baudrate ? (bmx_lp_spi_pins >> shift) & 0xffU : UINT32_MAX;
}
uint32_t bmx_embedded_spi_default_rx_pin(void) { return configured_pin(0); }
uint32_t bmx_embedded_spi_default_tx_pin(void) { return configured_pin(8); }
uint32_t bmx_embedded_spi_default_sck_pin(void) { return configured_pin(16); }
uint32_t bmx_embedded_spi_default_csn_pin(void) { return configured_pin(24); }

static bool wait_idle(void)
{
    uint32_t start = ulp_lp_core_get_cpu_cycles();
    while (lp_spi_ll_is_busy(SPI_HW) || SPI_HW->spi_cmd.reg_update) {
        if (ulp_lp_core_get_cpu_cycles() - start >= SPI_WAIT_CYCLES) return false;
    }
    return true;
}

static bool start_async_chunk(void)
{
    if (!wait_idle()) return false;
    uint32_t count = (uint32_t)(async_transfer.length - async_transfer.completed);
    if (count > SPI_CHUNK_BYTES) count = SPI_CHUNK_BYTES;
    async_transfer.chunk = count;
    async_transfer.signaled = 0;
    lp_spi_ll_reset_fifos(SPI_HW);
    lp_spi_ll_clear_int_trans_done(SPI_HW);
    lp_spi_ll_set_dummy_en(SPI_HW, false);
    lp_spi_ll_set_command_en(SPI_HW, false);
    lp_spi_ll_set_address_en(SPI_HW, false);
    lp_spi_ll_set_mosi_en(SPI_HW, true);
    lp_spi_ll_set_miso_en(SPI_HW, async_transfer.destination != NULL);
    lp_spi_ll_set_data_bitlen(SPI_HW, count * 8U - 1U);
    for (uint32_t index = 0; index < count; index += 4) {
        uint32_t word = 0;
        for (uint32_t j = 0; j < 4 && index + j < count; ++j) {
            uint8_t value = async_transfer.source
                ? async_transfer.source[async_transfer.completed + index + j]
                : (uint8_t)async_transfer.repeated;
            word |= (uint32_t)value << (j * 8);
        }
        lp_spi_ll_write_buffer_word(SPI_HW, index / 4, word);
    }
    SPI_HW->spi_cmd.reg_update = 1;
    if (!wait_idle()) return false;
    async_transfer.started = ulp_lp_core_get_cpu_cycles();
    SPI_HW->spi_dma_int_ena.reg_trans_done_int_ena = 1;
    lp_spi_ll_start_user_transaction(SPI_HW);
    return true;
}

static int32_t start_async(int32_t controller, const uint8_t *source,
                           uint8_t *destination, uint32_t repeated, int32_t length)
{
    if (!bmx_embedded_spi_get_baudrate(controller) || length <= 0 ||
        (!source && !destination) || (source == NULL && repeated > 255)) return -5;
    if (async_transfer.active) return 0;
    async_transfer.source = source;
    async_transfer.destination = destination;
    async_transfer.repeated = repeated;
    async_transfer.length = length;
    async_transfer.completed = 0;
    async_transfer.active = 1;
    ulp_lp_core_intr_enable();
    if (!start_async_chunk()) {
        SPI_HW->spi_dma_int_ena.reg_trans_done_int_ena = 0;
        async_transfer.active = 0;
        return -1;
    }
    return 1;
}

int32_t bmx_embedded_spi_write_read_start(int32_t controller, const uint8_t *src,
                                          uint8_t *dst, int32_t length)
{
    if (!src || !dst) return -5;
    return start_async(controller, src, dst, 0, length);
}
int32_t bmx_embedded_spi_write_start(int32_t controller, const uint8_t *src, int32_t length)
{
    if (!src) return -5;
    return start_async(controller, src, NULL, 0, length);
}
int32_t bmx_embedded_spi_read_start(int32_t controller, uint32_t repeated,
                                    uint8_t *dst, int32_t length)
{
    if (!dst) return -5;
    return start_async(controller, NULL, dst, repeated, length);
}

int32_t bmx_embedded_spi_transfer_poll(int32_t controller)
{
    if (controller != 0 || !async_transfer.active) return -5;
    if (!async_transfer.signaled) {
        if (ulp_lp_core_get_cpu_cycles() - async_transfer.started < SPI_WAIT_CYCLES) return 0;
        SPI_HW->spi_dma_int_ena.reg_trans_done_int_ena = 0;
        async_transfer.active = 0;
        return -1;
    }
    if (!wait_idle()) {
        SPI_HW->spi_dma_int_ena.reg_trans_done_int_ena = 0;
        async_transfer.active = 0;
        return -1;
    }
    if (async_transfer.destination) {
        for (uint32_t index = 0; index < async_transfer.chunk; index += 4) {
            uint32_t word = lp_spi_ll_read_buffer_word(SPI_HW, index / 4);
            for (uint32_t j = 0; j < 4 && index + j < async_transfer.chunk; ++j)
                async_transfer.destination[async_transfer.completed + index + j] =
                    (uint8_t)(word >> (j * 8));
        }
    }
    async_transfer.completed += (int32_t)async_transfer.chunk;
    if (async_transfer.completed == async_transfer.length) {
        SPI_HW->spi_dma_int_ena.reg_trans_done_int_ena = 0;
        async_transfer.active = 0;
        return async_transfer.completed;
    }
    if (!start_async_chunk()) {
        SPI_HW->spi_dma_int_ena.reg_trans_done_int_ena = 0;
        async_transfer.active = 0;
        return -1;
    }
    return 0;
}

int32_t bmx_embedded_spi_transfer_wait(int32_t controller)
{
    if (controller != 0 || !async_transfer.active) return -5;
    for (;;) {
        /* A pending completion stays pending between the check and WFI. */
        __asm__ volatile("csrc mstatus, %0" :: "r"(8) : "memory");
        int32_t result = bmx_embedded_spi_transfer_poll(controller);
        if (result != 0) {
            __asm__ volatile("csrs mstatus, %0" :: "r"(8) : "memory");
            return result;
        }
        __asm__ volatile("wfi" ::: "memory");
        __asm__ volatile("csrs mstatus, %0" :: "r"(8) : "memory");
    }
}

static int transfer(const uint8_t *source, uint8_t *destination,
                    uint8_t repeated, int32_t length)
{
    if (async_transfer.active) return -1;
    for (int32_t done = 0; done < length;) {
        uint32_t count = (uint32_t)(length - done);
        if (count > SPI_CHUNK_BYTES) count = SPI_CHUNK_BYTES;
        if (!wait_idle()) return -1;
        lp_spi_ll_reset_fifos(SPI_HW);
        lp_spi_ll_clear_int_trans_done(SPI_HW);
        lp_spi_ll_set_dummy_en(SPI_HW, false);
        lp_spi_ll_set_command_en(SPI_HW, false);
        lp_spi_ll_set_address_en(SPI_HW, false);
        lp_spi_ll_set_mosi_en(SPI_HW, true);
        lp_spi_ll_set_miso_en(SPI_HW, destination != NULL);
        lp_spi_ll_set_data_bitlen(SPI_HW, count * 8U - 1U);

        /* Pack only actual caller bytes, including short/unaligned tails. */
        for (uint32_t index = 0; index < count; index += 4) {
            uint32_t word = 0;
            for (uint32_t j = 0; j < 4 && index + j < count; ++j) {
                uint8_t value = source ? source[done + index + j] : repeated;
                word |= (uint32_t)value << (j * 8);
            }
            lp_spi_ll_write_buffer_word(SPI_HW, index / 4, word);
        }
        /* The IDF apply-config helper waits forever. Bound both waits. */
        SPI_HW->spi_cmd.reg_update = 1;
        if (!wait_idle()) return -1;
        lp_spi_ll_start_user_transaction(SPI_HW);
        uint32_t start = ulp_lp_core_get_cpu_cycles();
        while (!lp_spi_ll_get_int_trans_done(SPI_HW)) {
            if (ulp_lp_core_get_cpu_cycles() - start >= SPI_WAIT_CYCLES) return -1;
        }
        if (!wait_idle()) return -1;
        lp_spi_ll_clear_int_trans_done(SPI_HW);
        if (destination) {
            for (uint32_t index = 0; index < count; index += 4) {
                uint32_t word = lp_spi_ll_read_buffer_word(SPI_HW, index / 4);
                for (uint32_t j = 0; j < 4 && index + j < count; ++j)
                    destination[done + index + j] = (uint8_t)(word >> (j * 8));
            }
        }
        done += (int32_t)count;
    }
    return length;
}

int32_t bmx_embedded_spi_write_read_blocking(int32_t controller, const uint8_t *src,
                                            uint8_t *dst, int32_t length)
{
    if (!bmx_embedded_spi_get_baudrate(controller) || length < 0 ||
        (length && (!src || !dst))) return -5;
    return transfer(src, dst, 0, length);
}
int32_t bmx_embedded_spi_write_blocking(int32_t controller, const uint8_t *src, int32_t length)
{
    if (!bmx_embedded_spi_get_baudrate(controller) || length < 0 ||
        (length && !src)) return -5;
    return transfer(src, NULL, 0, length);
}
int32_t bmx_embedded_spi_read_blocking(int32_t controller, uint32_t repeated,
                                      uint8_t *dst, int32_t length)
{
    if (!bmx_embedded_spi_get_baudrate(controller) || length < 0 || repeated > 255 ||
        (length && !dst)) return -5;
    return transfer(NULL, dst, (uint8_t)repeated, length);
}
