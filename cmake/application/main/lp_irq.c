/* LP peripheral interrupt controls and acknowledged event snapshots.
 * The BlitzMax handler reads the snapshot after the generated ISR clears the
 * hardware source. No managed runtime code runs in these handlers. */
#include <stdint.h>
#include "soc/soc_caps.h"
#include "ulp_lp_core_interrupts.h"
#include "ulp_lp_core_uart.h"
#include "ulp_lp_core_i2c.h"
#include "hal/uart_ll.h"
#include "hal/i2c_ll.h"

#if CONFIG_IDF_TARGET_ESP32P4
#include "soc/lp_adc_struct.h"
#include "hal/adc_ll.h"
#include "hal/touch_sensor_ll.h"
#include "ulp_lp_core_touch.h"
#endif

enum { IRQ_UART = 1, IRQ_I2C = 2, IRQ_ADC = 3, IRQ_TOUCH = 4 };
static volatile uint32_t events[5];
static volatile int32_t i2c_interrupt_state;
static uint8_t i2c_interrupt_length;
static uint8_t i2c_interrupt_read;
static uint8_t i2c_interrupt_data[I2C_LL_GET(LP_FIFO_LEN)];
#if CONFIG_IDF_TARGET_ESP32P4
__attribute__((weak)) volatile uint32_t bmx_lp_adc_prepared_mask;
__attribute__((used, retain)) volatile uint32_t bmx_lp_touch_prepared_mask;
static volatile uint32_t adc_interrupt_value;
static volatile int32_t adc_interrupt_state;
#endif

uint32_t bmx_esp32_lp_irq_events(int32_t source)
{
    return source >= IRQ_UART && source <= IRQ_TOUCH ? events[source] : 0;
}

void bmx_esp32_lp_irq_capture(int32_t source)
{
    uint32_t status = 0;
    switch (source) {
    case IRQ_UART: {
        uart_dev_t *hw = UART_LL_GET_HW(LP_UART_NUM_0);
        uint32_t raw = uart_ll_get_intsts_mask(hw);
        if (raw & (UART_INTR_RXFIFO_FULL | UART_INTR_RXFIFO_TOUT)) status |= 1U;
        if (raw & (UART_INTR_FRAM_ERR | UART_INTR_PARITY_ERR | UART_INTR_BRK_DET | UART_INTR_RXFIFO_OVF)) status |= 2U;
        uart_ll_clr_intsts_mask(hw, raw);
        break;
    }
    case IRQ_I2C: {
        uint32_t raw;
        i2c_dev_t *hw = I2C_LL_GET_HW(LP_I2C_NUM_0);
        i2c_ll_get_intr_mask(hw, &raw);
        if (raw & I2C_TRANS_COMPLETE_INT_ENA_M) status |= 1U;
        if (raw & I2C_NACK_INT_ENA_M) status |= 2U;
        if (raw & I2C_TIME_OUT_INT_ENA_M) status |= 4U;
        if (raw & I2C_ARBITRATION_LOST_INT_ENA_M) status |= 8U;
        if (raw & I2C_END_DETECT_INT_ENA_M) status |= 16U;
        if (i2c_interrupt_state == 2) {
            if (status & (2U | 4U | 8U)) i2c_interrupt_state = -1;
            else if (status & 1U) {
                if (i2c_interrupt_read)
                    i2c_ll_read_rxfifo(hw, i2c_interrupt_data, i2c_interrupt_length);
                i2c_interrupt_state = 1;
            }
            if (i2c_interrupt_state != 2)
                i2c_ll_disable_intr_mask(hw, I2C_LL_MASTER_EVENT_INTR);
        }
        i2c_ll_clear_intr_mask(hw, raw);
        break;
    }
#if CONFIG_IDF_TARGET_ESP32P4
    case IRQ_ADC: {
        uint32_t raw = LP_ADC.int_st.val;
        if (raw & 1U) status |= 1U;
        if (raw & 4U) status |= 2U;
        if (status & 2U) adc_interrupt_state = -1;
        else if (status & 1U) {
            adc_interrupt_value = adc_oneshot_ll_get_raw_result(ADC_UNIT_1);
            adc_interrupt_state = 1;
        }
        LP_ADC.int_ena_w1tc.val = 1U | 4U;
        adc_oneshot_ll_disable_all_unit();
        LP_ADC.int_clr.val = raw;
        break;
    }
    case IRQ_TOUCH: {
        status = touch_ll_get_intr_status_mask();
        touch_ll_interrupt_clear(status);
        break;
    }
#endif
    default: break;
    }
    if (source >= IRQ_UART && source <= IRQ_TOUCH) events[source] = status;
}

int32_t bmx_esp32_lp_irq_uart_enable(int32_t enabled)
{
    const uint32_t mask = UART_INTR_RXFIFO_FULL | UART_INTR_RXFIFO_TOUT | UART_INTR_FRAM_ERR |
        UART_INTR_PARITY_ERR | UART_INTR_BRK_DET | UART_INTR_RXFIFO_OVF;
    uart_dev_t *hw = UART_LL_GET_HW(LP_UART_NUM_0);
    uart_ll_clr_intsts_mask(hw, mask);
    if (enabled) {
        uart_ll_set_rxfifo_full_thr(hw, 1);
        uart_ll_set_rx_tout(hw, 2);
        uart_ll_ena_intr_mask(hw, mask);
    }
    else uart_ll_disable_intr_mask(hw, mask);
    return 1;
}

int32_t bmx_esp32_lp_irq_i2c_enable(int32_t enabled)
{
    const uint32_t mask = I2C_LL_MASTER_EVENT_INTR;
    i2c_dev_t *hw = I2C_LL_GET_HW(LP_I2C_NUM_0);
    i2c_ll_clear_intr_mask(hw, mask);
    if (enabled) ulp_lp_core_lp_i2c_intr_enable(LP_I2C_NUM_0, mask);
    else ulp_lp_core_lp_i2c_intr_disable(LP_I2C_NUM_0, mask);
    return 1;
}

int32_t bmx_esp32_lp_irq_i2c_busy(void) { return i2c_interrupt_state != 0; }

static void i2c_command(i2c_dev_t *hw, int index, int opcode,
                        int ack_value, int ack_check, int length)
{
    i2c_ll_hw_cmd_t command = {
        .done = 0, .op_code = opcode, .ack_val = ack_value,
        .ack_exp = 0, .ack_en = ack_check, .byte_num = length,
    };
    i2c_ll_master_write_cmd_reg(hw, command, index);
}

static int32_t i2c_start(uint32_t address, const uint8_t *data, int32_t length,
                         int read)
{
    if (address > 0x7f || length < 0 || length > I2C_LL_GET(LP_FIFO_LEN) - 1 ||
        (length && !data && !read) || (read && !length) || i2c_interrupt_state == 2)
        return 0;
    i2c_dev_t *hw = I2C_LL_GET_HW(LP_I2C_NUM_0);
    if (i2c_ll_is_bus_busy(hw)) i2c_ll_master_fsm_rst(hw);
    i2c_ll_txfifo_rst(hw);
    i2c_ll_rxfifo_rst(hw);
    i2c_ll_clear_intr_mask(hw, I2C_LL_MASTER_EVENT_INTR);
    uint8_t address_byte = (uint8_t)((address << 1) | (read ? 1U : 0U));
    i2c_ll_write_txfifo(hw, &address_byte, 1);
    i2c_command(hw, 0, I2C_LL_CMD_RESTART, 0, 0, 0);
    i2c_command(hw, 1, I2C_LL_CMD_WRITE, 0, 1, 1);
    int index = 2;
    if (read) {
        if (length > 1) i2c_command(hw, index++, I2C_LL_CMD_READ, 0, 0, length - 1);
        i2c_command(hw, index++, I2C_LL_CMD_READ, 1, 0, 1);
    } else if (length) {
        i2c_ll_write_txfifo(hw, data, (uint8_t)length);
        i2c_command(hw, index++, I2C_LL_CMD_WRITE, 0, 1, length);
    }
    i2c_command(hw, index, I2C_LL_CMD_STOP, 0, 0, 0);
    i2c_interrupt_length = (uint8_t)length;
    i2c_interrupt_read = read;
    i2c_interrupt_state = 2;
    events[IRQ_I2C] = 0;
    i2c_ll_enable_intr_mask(hw, I2C_LL_MASTER_EVENT_INTR);
    ulp_lp_core_intr_enable();
    i2c_ll_update(hw);
    i2c_ll_start_trans(hw);
    return 1;
}

int32_t bmx_esp32_lp_irq_i2c_write_start(uint32_t address,
                                            const uint8_t *data, int32_t length)
{
    return i2c_start(address, data, length, 0);
}

int32_t bmx_esp32_lp_irq_i2c_read_start(uint32_t address, int32_t length)
{
    return i2c_start(address, NULL, length, 1);
}

int32_t bmx_esp32_lp_irq_i2c_poll(void)
{
    return i2c_interrupt_state == 2 ? 0 : i2c_interrupt_state;
}

int32_t bmx_esp32_lp_irq_i2c_read_result(uint8_t *data, int32_t capacity)
{
    if (i2c_interrupt_state != 1 || !i2c_interrupt_read || !data ||
        capacity < i2c_interrupt_length) return -1;
    for (int i = 0; i < i2c_interrupt_length; i++) data[i] = i2c_interrupt_data[i];
    int result = i2c_interrupt_length;
    i2c_interrupt_state = 0;
    return result;
}

int32_t bmx_esp32_lp_irq_i2c_reset(void)
{
    i2c_dev_t *hw = I2C_LL_GET_HW(LP_I2C_NUM_0);
    i2c_ll_disable_intr_mask(hw, I2C_LL_MASTER_EVENT_INTR);
    i2c_ll_clear_intr_mask(hw, I2C_LL_MASTER_EVENT_INTR);
    i2c_ll_master_fsm_rst(hw);
    i2c_interrupt_state = 0;
    return 1;
}

int32_t bmx_esp32_lp_irq_adc_enable(int32_t enabled)
{
#if CONFIG_IDF_TARGET_ESP32P4
    const uint32_t mask = 1U | 4U; /* ADC1 done and error */
    LP_ADC.int_clr.val = mask;
    if (enabled) LP_ADC.int_ena_w1ts.val = mask;
    else LP_ADC.int_ena_w1tc.val = mask;
    return 1;
#else
    (void)enabled;
    return 0;
#endif
}

int32_t bmx_esp32_lp_irq_adc_busy(void)
{
#if CONFIG_IDF_TARGET_ESP32P4
    return adc_interrupt_state == 2;
#else
    return 0;
#endif
}

int32_t bmx_esp32_lp_irq_adc_start(uint32_t pin)
{
#if CONFIG_IDF_TARGET_ESP32P4
    if (pin < 16 || pin > 23 || adc_interrupt_state == 2) return 0;
    adc_channel_t channel = (adc_channel_t)(pin - 16);
    if (!(bmx_lp_adc_prepared_mask & (1U << channel))) return 0;
    adc_interrupt_state = 2;
    events[IRQ_ADC] = 0;
    LP_ADC.int_clr.val = 1U | 4U;
    adc_oneshot_ll_disable_all_unit();
    adc_oneshot_ll_enable(ADC_UNIT_1);
    adc_oneshot_ll_set_channel(ADC_UNIT_1, channel);
    LP_ADC.int_ena_w1ts.val = 1U | 4U;
    ulp_lp_core_intr_enable();
    adc_oneshot_ll_start(ADC_UNIT_1);
    return 1;
#else
    (void)pin;
    return 0;
#endif
}

int32_t bmx_esp32_lp_irq_adc_poll(uint32_t *value)
{
#if CONFIG_IDF_TARGET_ESP32P4
    if (!value) return -2;
    if (adc_interrupt_state == 1) {
        *value = adc_interrupt_value;
        adc_interrupt_state = 0;
        return 1;
    }
    if (adc_interrupt_state == -1) {
        adc_interrupt_state = 0;
        return -1;
    }
    return 0;
#else
    (void)value;
    return -2;
#endif
}

int32_t bmx_esp32_lp_irq_adc_cancel(void)
{
#if CONFIG_IDF_TARGET_ESP32P4
    LP_ADC.int_ena_w1tc.val = 1U | 4U;
    adc_oneshot_ll_disable_all_unit();
    LP_ADC.int_clr.val = 1U | 4U;
    adc_interrupt_state = 0;
    return 1;
#else
    return 0;
#endif
}

int32_t bmx_esp32_lp_irq_touch_enable(uint32_t mask)
{
#if CONFIG_IDF_TARGET_ESP32P4
    if ((mask & ~TOUCH_LL_INTR_MASK_ALL) || (mask && !bmx_lp_touch_prepared_mask)) return 0;
    touch_ll_interrupt_disable(TOUCH_LL_INTR_MASK_ALL);
    touch_ll_interrupt_clear(TOUCH_LL_INTR_MASK_ALL);
    if (mask) touch_ll_interrupt_enable(mask);
    return 1;
#else
    (void)mask;
    return 0;
#endif
}

int32_t bmx_esp32_lp_touch_read_smooth(uint32_t pin, uint32_t *value)
{
#if CONFIG_IDF_TARGET_ESP32P4
    if (!value || pin < 2 || pin > 15 || !(bmx_lp_touch_prepared_mask & (1U << pin))) return 0;
    uint32_t samples[3] = {0};
    if (lp_core_touch_pad_filter_read_smooth((int)pin - 1, samples) != ESP_OK) return 0;
    *value = samples[0] == UINT16_MAX && samples[1] != UINT16_MAX ? samples[1] : samples[0];
    return 1;
#else
    (void)pin; (void)value;
    return 0;
#endif
}

int32_t bmx_esp32_lp_touch_read_benchmark(uint32_t pin, uint32_t *value)
{
#if CONFIG_IDF_TARGET_ESP32P4
    if (!value || pin < 2 || pin > 15 || !(bmx_lp_touch_prepared_mask & (1U << pin))) return 0;
    uint32_t samples[3] = {0};
    if (lp_core_touch_pad_read_benchmark((int)pin - 1, samples) != ESP_OK) return 0;
    *value = samples[0] == UINT16_MAX && samples[1] != UINT16_MAX ? samples[1] : samples[0];
    return 1;
#else
    (void)pin; (void)value;
    return 0;
#endif
}
