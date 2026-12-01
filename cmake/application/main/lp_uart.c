/* Portable UART transfers on the dedicated LP controller. HP initializes it. */
#include <stdint.h>
#include <stddef.h>
#include "soc/soc_caps.h"
#include "hal/uart_ll.h"
#include "ulp_lp_core_cpu_freq_shared.h"
#include "ulp_lp_core_utils.h"

#define UART_HW UART_LL_GET_HW(LP_UART_NUM_0)
#define UART_ERROR_MASK (UART_INTR_FRAM_ERR | UART_INTR_PARITY_ERR | UART_INTR_BRK_DET | UART_INTR_RXFIFO_OVF)
#define TX_WAIT_CYCLES (LP_CORE_CPU_FREQUENCY_HZ / 2U)

static uint32_t timeout_cycles(uint32_t us)
{
    const uint32_t cycles_per_us = LP_CORE_CPU_FREQUENCY_HZ / 1000000U;
    return us > INT32_MAX / cycles_per_us ? INT32_MAX : us * cycles_per_us;
}

static int enabled(int controller)
{
    return controller == 0 && uart_ll_is_enabled(LP_UART_NUM_0);
}

static int valid_buffer(int controller, const void *buffer, int length)
{
    return enabled(controller) && length >= 0 && (buffer != NULL || length == 0);
}

int32_t bmx_embedded_uart_controller_count(void) { return 1; }
int32_t bmx_embedded_uart_default_controller(void) { return 0; }
uint32_t bmx_embedded_uart_default_baudrate(void) { return 115200; }
int32_t bmx_embedded_uart_is_enabled(int32_t controller) { return enabled(controller); }
int32_t bmx_embedded_uart_is_readable(int32_t controller)
{
    return enabled(controller) && uart_ll_get_rxfifo_len(UART_HW) != 0;
}
int32_t bmx_embedded_uart_is_writable(int32_t controller)
{
    return enabled(controller) && uart_ll_get_txfifo_len(UART_HW) != 0;
}

int32_t bmx_embedded_uart_is_readable_within_us(int32_t controller, uint32_t us)
{
    if (!enabled(controller)) return 0;
    uint32_t start = ulp_lp_core_get_cpu_cycles();
    uint32_t cycles = timeout_cycles(us);
    do {
        if (uart_ll_get_rxfifo_len(UART_HW)) return 1;
    } while (ulp_lp_core_get_cpu_cycles() - start < cycles);
    return 0;
}

/* Use a single absolute timeout for the entire request, including partial reads,
 * like the HP implementation. A zero timeout drains only currently readable bytes. */
static int32_t read_bytes(int32_t controller, uint8_t *data, int32_t length,
                          uint32_t cycles, int forever)
{
    if (!valid_buffer(controller, data, length)) return -5;
    int32_t received = 0;
    uint32_t start = ulp_lp_core_get_cpu_cycles();
    while (received < length) {
        uint32_t available = uart_ll_get_rxfifo_len(UART_HW);
        uint32_t remaining = (uint32_t)(length - received);
        uint32_t count = available < remaining ? available : remaining;
        if (count) {
            uart_ll_read_rxfifo(UART_HW, data + received, count);
            received += (int32_t)count;
        }
        if (!forever && ulp_lp_core_get_cpu_cycles() - start >= cycles) break;
    }
    return received;
}

int32_t bmx_embedded_uart_read_blocking(int32_t controller, uint8_t *data, int32_t length)
{
    return read_bytes(controller, data, length, 0, 1);
}
int32_t bmx_embedded_uart_read_available(int32_t controller, uint8_t *data, int32_t capacity)
{
    return read_bytes(controller, data, capacity, 0, 0);
}
int32_t bmx_embedded_uart_read_timeout_us(int32_t controller, uint8_t *data,
                                        int32_t length, uint32_t us)
{
    return read_bytes(controller, data, length, timeout_cycles(us), 0);
}

int32_t bmx_embedded_uart_write_blocking(int32_t controller,
                                        const uint8_t *data, int32_t length)
{
    if (!valid_buffer(controller, data, length)) return -5;
    uint32_t start = ulp_lp_core_get_cpu_cycles();
    int32_t sent = 0;
    while (sent < length) {
        uint32_t available = uart_ll_get_txfifo_len(UART_HW);
        uint32_t remaining = (uint32_t)(length - sent);
        uint32_t count = available < remaining ? available : remaining;
        if (count) {
            uart_ll_write_txfifo(UART_HW, data + sent, count);
            sent += (int32_t)count;
            start = ulp_lp_core_get_cpu_cycles();
        } else if (ulp_lp_core_get_cpu_cycles() - start >= TX_WAIT_CYCLES) {
            return -1;
        }
    }
    return sent;
}

int32_t bmx_embedded_uart_put_byte(int32_t controller, uint32_t value)
{
    if (value > 255) return 0;
    uint8_t byte = (uint8_t)value;
    return bmx_embedded_uart_write_blocking(controller, &byte, 1) == 1;
}

int32_t bmx_embedded_uart_tx_wait_blocking(int32_t controller)
{
    if (!enabled(controller)) return 0;
    uint32_t start = ulp_lp_core_get_cpu_cycles();
    while (!uart_ll_is_tx_idle(UART_HW)) {
        if (ulp_lp_core_get_cpu_cycles() - start >= TX_WAIT_CYCLES) return 0;
    }
    return 1;
}

uint32_t bmx_embedded_uart_get_errors(int32_t controller)
{
    if (!enabled(controller)) return 0;
    uint32_t raw = uart_ll_get_intraw_mask(UART_HW);
    return ((raw & UART_INTR_FRAM_ERR) ? 1U : 0U) |
           ((raw & UART_INTR_PARITY_ERR) ? 2U : 0U) |
           ((raw & UART_INTR_BRK_DET) ? 4U : 0U) |
           ((raw & UART_INTR_RXFIFO_OVF) ? 8U : 0U);
}

int32_t bmx_embedded_uart_clear_errors(int32_t controller)
{
    if (!enabled(controller)) return 0;
    uart_ll_clr_intsts_mask(UART_HW, UART_ERROR_MASK);
    return 1;
}
