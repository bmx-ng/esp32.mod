/* ESP32-C6 HP I2C slave for the BlitzMax LP Core transfer test. */
#include <stdint.h>
#include "driver/i2c_slave.h"
#include "esp_attr.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal/i2c_ll.h"
#include "soc/i2c_struct.h"

static const char *TAG = "lp_i2c_slave";
static volatile uint32_t received_count;
static volatile uint32_t received_length[4];
static volatile uint8_t received_byte[4];

static bool IRAM_ATTR on_receive(i2c_slave_dev_handle_t slave,
                                 const i2c_slave_rx_done_event_data_t *event,
                                 void *context)
{
    (void)slave;
    (void)context;
    uint32_t index = received_count;
    if (index < 4) {
        received_length[index] = event->length;
        received_byte[index] = event->length ? event->buffer[0] : 0;
        received_count = index + 1;
    }
    return false;
}

void app_main(void)
{
    i2c_slave_config_t config = {
        .i2c_port = I2C_NUM_0,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .sda_io_num = GPIO_NUM_2,
        .scl_io_num = GPIO_NUM_3,
        .slave_addr = 0x23,
        .send_buf_depth = 32,
        .receive_buf_depth = 32,
    };
    i2c_slave_dev_handle_t slave;
    ESP_ERROR_CHECK(i2c_new_slave_device(&config, &slave));

    /* ESP-IDF's LP I2C multi-device test disables the slave driver's
     * clock stretching while its LP master is reading. */
    i2c_ll_slave_enable_scl_stretch(&I2C0, false);
    i2c_ll_slave_clear_stretch(&I2C0);
    i2c_ll_update(&I2C0);

    i2c_slave_event_callbacks_t callbacks = {.on_receive = on_receive};
    ESP_ERROR_CHECK(i2c_slave_register_event_callbacks(slave, &callbacks, NULL));

    const uint8_t reply[16] = {
        0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a,
        0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a,
    };
    uint32_t queued = 0;
    ESP_ERROR_CHECK(i2c_slave_write(slave, reply, sizeof(reply), &queued, 1000));
    ESP_LOGI(TAG, "ready: address 0x23, SDA GPIO2, SCL GPIO3, queued %lu bytes: 0x5a",
             (unsigned long)queued);

    uint32_t reported = 0;
    while (true) {
        while (reported < received_count) {
            ESP_LOGI(TAG, "received %lu byte(s), first=0x%02x",
                     (unsigned long)received_length[reported], received_byte[reported]);
            reported++;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
