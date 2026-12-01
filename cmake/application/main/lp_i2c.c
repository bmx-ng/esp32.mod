/* LP Core implementations of the portable Embedded.Hardware.I2C transfers. */
#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"
#include "hal/i2c_types.h"
#include "ulp_lp_core_cpu_freq_shared.h"
#include "ulp_lp_core_i2c.h"
#include "lp_core_i2c.h"
extern int32_t bmx_esp32_lp_irq_i2c_busy(void);

/* ESP-IDF applies this limit to each hardware transaction/FIFO segment.
 * Use the LP clock estimate supplied by IDF; an absent device must not
 * leave the LP core spinning indefinitely. */
#define LP_I2C_WAIT_CYCLES ((int32_t)(LP_CORE_CPU_FREQUENCY_HZ / 2U))

static int valid_transfer(int controller, uint32_t address, const void *buffer, int length)
{
    return !bmx_esp32_lp_irq_i2c_busy() && controller == 0 && address <= 0x7f && length >= 0 &&
           (length == 0 || buffer != NULL);
}

static int transfer_result(esp_err_t error, int length)
{
    if (error == ESP_OK) return length;
    if (error == ESP_ERR_TIMEOUT) return -2;
    if (error == ESP_ERR_INVALID_ARG) return -5;
    return -1;
}

int32_t bmx_embedded_i2c_controller_count(void) { return 1; }
int32_t bmx_embedded_i2c_default_controller(void) { return 0; }
uint32_t bmx_embedded_i2c_default_sda_pin(void) { return LP_I2C_SDA_IO; }
uint32_t bmx_embedded_i2c_default_scl_pin(void) { return LP_I2C_SCL_IO; }

int32_t bmx_embedded_i2c_write_blocking(int32_t controller, uint32_t address,
                                        const uint8_t *data, int32_t length)
{
    if (!valid_transfer(controller, address, data, length)) return -5;
    return transfer_result(lp_core_i2c_master_write_to_device(
        LP_I2C_NUM_0, (uint16_t)address, data, (size_t)length,
        LP_I2C_WAIT_CYCLES), length);
}

int32_t bmx_embedded_i2c_read_blocking(int32_t controller, uint32_t address,
                                       uint8_t *data, int32_t length)
{
    if (!valid_transfer(controller, address, data, length)) return -5;
    return transfer_result(lp_core_i2c_master_read_from_device(
        LP_I2C_NUM_0, (uint16_t)address, data, (size_t)length,
        LP_I2C_WAIT_CYCLES), length);
}

int32_t bmx_embedded_i2c_write_read_blocking(int32_t controller, uint32_t address,
                                             const uint8_t *write_data, int32_t write_length,
                                             uint8_t *read_data, int32_t read_length)
{
    if (!valid_transfer(controller, address, write_data, write_length) ||
        !valid_transfer(controller, address, read_data, read_length)) return -5;
    return transfer_result(lp_core_i2c_master_write_read_device(
        LP_I2C_NUM_0, (uint16_t)address, write_data, (size_t)write_length,
        read_data, (size_t)read_length, LP_I2C_WAIT_CYCLES), read_length);
}
