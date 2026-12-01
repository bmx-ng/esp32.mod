/* HP-side bridge for a separately linked ESP32 LP Core image. */
#include <stdint.h>
#include "driver/rtc_io.h"
#include "hal/rtc_io_ll.h"
#include "esp_sleep.h"
#include "lp_core_i2c.h"
#include "lp_core_uart.h"
#include "ulp_lp_core_lp_uart_shared.h"
#include "lp_core_main.h"
#include "soc/soc_caps.h"
#if SOC_LP_GPIO_MATRIX_SUPPORTED
#include "hal/rtc_io_ll.h"
#endif
#include "ulp_lp_core.h"
#include "esp_rom_caps.h"
#if CONFIG_IDF_TARGET_ESP32P4
#include "driver/touch_sens.h"
#include "touch_sens_private.h"
#include "esp_intr_alloc.h"
static touch_sensor_handle_t lp_touch_controller;
static touch_channel_handle_t lp_touch_channel;
static uint32_t lp_touch_pin;
static uint32_t lp_touch_threshold;
static uint32_t lp_touch_prepared_mask;
static touch_sensor_sample_config_t lp_touch_sample_cfg[] = {
    TOUCH_SENSOR_V3_DEFAULT_SAMPLE_CONFIG2(3, 29, 8, 3),
    TOUCH_SENSOR_V3_DEFAULT_SAMPLE_CONFIG2(2, 88, 31, 7),
    TOUCH_SENSOR_V3_DEFAULT_SAMPLE_CONFIG2(3, 10, 31, 7),
};
#endif
#if BMX_ESP32_LP_ADC
#include "ulp_lp_core_lp_adc_shared.h"
static uint32_t lp_adc_prepared_mask;
static bool lp_adc_initialized;
extern int32_t bmx_esp32_random_internal_entropy_used(void);
extern void bmx_esp32_adc_mark_lp_initialized(void);
#endif

#if BMX_ESP32_LP_SPI
#include "lp_core_spi.h"
#include "hal/lp_spi_ll.h"
#include "hal/spi_ll.h"
#include "esp_private/esp_clk_tree_common.h"
static uint32_t lp_spi_pins;
static uint32_t lp_spi_baudrate;
#endif

extern const uint8_t lp_core_main_bin_start[] asm("_binary_lp_core_main_bin_start");
extern const uint8_t lp_core_main_bin_end[] asm("_binary_lp_core_main_bin_end");

static bool lp_uart_prepared;
static bool lp_uart_wake_prepared;
static uint32_t lp_gpio_wake_mask;

static int start_lp(ulp_lp_core_cfg_t *cfg)
{
    esp_err_t result = ulp_lp_core_load_binary(
        lp_core_main_bin_start, lp_core_main_bin_end - lp_core_main_bin_start);
    if (result != ESP_OK) return result;
#if BMX_ESP32_LP_ADC
    /* Loading the image clears its data. Publish prepared channels only afterwards. */
    ulp_bmx_lp_adc_prepared_mask = lp_adc_prepared_mask;
#endif
#if BMX_ESP32_LP_SPI
    ulp_bmx_lp_spi_pins = lp_spi_pins;
    ulp_bmx_lp_spi_baudrate = lp_spi_baudrate;
#endif
#if CONFIG_IDF_TARGET_ESP32P4
    ulp_bmx_lp_touch_prepared_mask = lp_touch_prepared_mask;
#endif
#if ESP_ROM_HAS_LP_ROM
    /* The LP UART is already configured by HP. Boot directly into the
       image so LP ROM logging cannot inject bytes into the user's UART. */
    if (lp_uart_prepared) cfg->skip_lp_rom_boot = true;
#endif
    return ulp_lp_core_run(cfg);
}

int bmx_esp32_lp_start(void)
{
    ulp_lp_core_cfg_t cfg = {.wakeup_source = ULP_LP_CORE_WAKEUP_SOURCE_HP_CPU};
    return start_lp(&cfg);
}

int32_t bmx_esp32_lp_touch_stop(void)
{
#if CONFIG_IDF_TARGET_ESP32P4
    if (!lp_touch_controller) return 1;
    if (touch_sensor_stop_continuous_scanning(lp_touch_controller) != ESP_OK) return 0;
    if (touch_sensor_disable(lp_touch_controller) != ESP_OK) return 0;
    if (touch_sensor_del_channel(lp_touch_channel) != ESP_OK) return 0;
    if (touch_sensor_del_controller(lp_touch_controller) != ESP_OK) return 0;
    lp_touch_controller = NULL;
    lp_touch_channel = NULL;
    lp_touch_prepared_mask = 0;
    lp_touch_pin = 0;
    lp_touch_threshold = 0;
    return 1;
#else
    return 0;
#endif
}

int32_t bmx_esp32_lp_touch_prepare(uint32_t pin, uint32_t threshold)
{
#if CONFIG_IDF_TARGET_ESP32P4
    if (pin < 2 || pin > 15 || !threshold || threshold > 0xffffU) return 0;
    if (lp_touch_controller) return pin == lp_touch_pin && threshold == lp_touch_threshold;
    touch_sensor_config_t cfg = TOUCH_SENSOR_DEFAULT_BASIC_CONFIG(3, lp_touch_sample_cfg);
    touch_channel_config_t chan_cfg = {.active_thresh = {threshold, threshold, threshold}};
    touch_sensor_filter_config_t filter_cfg = TOUCH_SENSOR_DEFAULT_FILTER_CONFIG();
    touch_sensor_handle_t controller = NULL;
    touch_channel_handle_t channel = NULL;
    if (touch_sensor_new_controller(&cfg, &controller) != ESP_OK) return 0;
    if (touch_sensor_new_channel(controller, (int)pin - 1, &chan_cfg, &channel) != ESP_OK) goto fail;
    if (touch_sensor_config_filter(controller, &filter_cfg) != ESP_OK) goto fail;
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
    if (touch_sensor_enable(controller) != ESP_OK) goto fail;
    for (int i = 0; i < 3; i++) {
        if (touch_sensor_trigger_oneshot_scanning(controller, 2000) != ESP_OK) {
            touch_sensor_disable(controller);
            goto fail;
        }
    }
    if (touch_sensor_disable(controller) != ESP_OK) goto fail;
    if (touch_sensor_enable(controller) != ESP_OK) goto fail;
    if (touch_sensor_start_continuous_scanning(controller) != ESP_OK) {
        touch_sensor_disable(controller);
        goto fail;
    }
    /* The IDF touch driver installs an HP ISR which clears the same status
       before the LP vector can observe it. Keep its controller setup but
       leave event ownership with the LP core while this mode is active. */
    if (esp_intr_disable(controller->intr_handle) != ESP_OK) {
        touch_sensor_stop_continuous_scanning(controller);
        touch_sensor_disable(controller);
        goto fail;
    }
    lp_touch_controller = controller;
    lp_touch_channel = channel;
    lp_touch_pin = pin;
    lp_touch_threshold = threshold;
    lp_touch_prepared_mask = 1U << pin;
    return 1;
fail:
    if (channel) touch_sensor_del_channel(channel);
    touch_sensor_del_controller(controller);
    return 0;
#else
    (void)pin;
    (void)threshold;
    return 0;
#endif
}

int bmx_esp32_lp_start_periodic(int32_t milliseconds)
{
    if (milliseconds <= 0 || (uint32_t)milliseconds > UINT32_MAX / 1000U)
        return ESP_ERR_INVALID_ARG;
    ulp_lp_core_cfg_t cfg = {
        .wakeup_source = ULP_LP_CORE_WAKEUP_SOURCE_LP_TIMER,
        .lp_timer_sleep_duration_us = (uint32_t)milliseconds * 1000U,
    };
    return start_lp(&cfg);
}

int bmx_esp32_lp_start_wake_sources(uint32_t sources, int32_t timer_milliseconds)
{
    uint32_t allowed = ULP_LP_CORE_WAKEUP_SOURCE_HP_CPU |
        ULP_LP_CORE_WAKEUP_SOURCE_LP_UART |
        ULP_LP_CORE_WAKEUP_SOURCE_LP_IO |
        ULP_LP_CORE_WAKEUP_SOURCE_ETM |
        ULP_LP_CORE_WAKEUP_SOURCE_LP_TIMER;
#if SOC_LP_VAD_SUPPORTED
    allowed |= ULP_LP_CORE_WAKEUP_SOURCE_LP_VAD;
#endif
    if (!sources || (sources & ~allowed)) return ESP_ERR_INVALID_ARG;
    if ((sources & ULP_LP_CORE_WAKEUP_SOURCE_LP_IO) && !lp_gpio_wake_mask)
        return ESP_ERR_INVALID_STATE;
    if ((sources & ULP_LP_CORE_WAKEUP_SOURCE_LP_UART) && !lp_uart_wake_prepared)
        return ESP_ERR_INVALID_STATE;
    if (sources & ULP_LP_CORE_WAKEUP_SOURCE_LP_TIMER) {
        if (timer_milliseconds <= 0 ||
            (uint32_t)timer_milliseconds > UINT32_MAX / 1000U)
            return ESP_ERR_INVALID_ARG;
    } else if (timer_milliseconds) {
        return ESP_ERR_INVALID_ARG;
    }
    ulp_lp_core_cfg_t cfg = {
        .wakeup_source = sources,
        .lp_timer_sleep_duration_us = (uint32_t)timer_milliseconds * 1000U,
    };
    return start_lp(&cfg);
}

int bmx_esp32_lp_start_on_gpio(void)
{
    if (!lp_gpio_wake_mask) return ESP_ERR_INVALID_STATE;
    ulp_lp_core_cfg_t cfg = {.wakeup_source = ULP_LP_CORE_WAKEUP_SOURCE_LP_IO};
    return start_lp(&cfg);
}

int bmx_esp32_lp_start_on_uart(void)
{
    if (!lp_uart_wake_prepared) return ESP_ERR_INVALID_STATE;
    ulp_lp_core_cfg_t cfg = {.wakeup_source = ULP_LP_CORE_WAKEUP_SOURCE_LP_UART};
    return start_lp(&cfg);
}

int bmx_esp32_lp_enable_wakeup(void)
{
    return esp_sleep_enable_ulp_wakeup();
}

int bmx_esp32_lp_woke_hp(void)
{
    return (esp_sleep_get_wakeup_causes() & BIT(ESP_SLEEP_WAKEUP_ULP)) != 0;
}

void bmx_esp32_lp_deep_sleep(void)
{
    esp_deep_sleep_start();
}

int bmx_esp32_lp_gpio_prepare_input(uint32_t pin)
{
    if (pin >= SOC_RTCIO_PIN_COUNT) return 0;
    if (rtc_gpio_init((gpio_num_t)pin) != ESP_OK) return 0;
    return rtc_gpio_set_direction((gpio_num_t)pin, RTC_GPIO_MODE_INPUT_ONLY) == ESP_OK;
}

int bmx_esp32_lp_gpio_prepare_output(uint32_t pin)
{
    if (pin >= SOC_RTCIO_PIN_COUNT) return 0;
    if (rtc_gpio_init((gpio_num_t)pin) != ESP_OK) return 0;
    return rtc_gpio_set_direction((gpio_num_t)pin, RTC_GPIO_MODE_OUTPUT_ONLY) == ESP_OK;
}

int bmx_esp32_lp_gpio_set_open_drain(uint32_t pin, int32_t enabled)
{
    if (pin >= SOC_RTCIO_PIN_COUNT) return 0;
    rtcio_ll_output_mode_set(rtc_io_number_get((gpio_num_t)pin),
        enabled ? RTCIO_LL_OUTPUT_OD : RTCIO_LL_OUTPUT_NORMAL);
    return 1;
}

int bmx_esp32_lp_gpio_set_level(uint32_t pin, int32_t level)
{
    return pin < SOC_RTCIO_PIN_COUNT &&
        rtc_gpio_set_level((gpio_num_t)pin, level != 0) == ESP_OK;
}

static gpio_int_type_t lp_gpio_wake_trigger(uint32_t event_mask)
{
    switch (event_mask) {
    case 1: return GPIO_INTR_LOW_LEVEL;
    case 2: return GPIO_INTR_HIGH_LEVEL;
    case 4: return GPIO_INTR_NEGEDGE;
    case 8: return GPIO_INTR_POSEDGE;
    case 12: return GPIO_INTR_ANYEDGE;
    default: return GPIO_INTR_DISABLE;
    }
}

int bmx_esp32_lp_gpio_prepare_wake(uint32_t pin, uint32_t event_mask,
                                   int32_t pull_up, int32_t pull_down)
{
    gpio_int_type_t trigger = lp_gpio_wake_trigger(event_mask);
    if (pin >= SOC_RTCIO_PIN_COUNT || trigger == GPIO_INTR_DISABLE ||
        (pull_up != 0 && pull_down != 0)) return 0;
    gpio_num_t gpio = (gpio_num_t)pin;
    if (rtc_gpio_init(gpio) != ESP_OK ||
        rtc_gpio_set_direction(gpio, RTC_GPIO_MODE_INPUT_ONLY) != ESP_OK ||
        (pull_up ? rtc_gpio_pullup_en(gpio) : rtc_gpio_pullup_dis(gpio)) != ESP_OK ||
        (pull_down ? rtc_gpio_pulldown_en(gpio) : rtc_gpio_pulldown_dis(gpio)) != ESP_OK ||
        rtc_gpio_wakeup_enable(gpio, trigger) != ESP_OK) return 0;
    lp_gpio_wake_mask |= 1U << pin;
    return 1;
}

int bmx_esp32_lp_gpio_disable_wake(uint32_t pin)
{
    if (pin >= SOC_RTCIO_PIN_COUNT ||
        rtc_gpio_wakeup_disable((gpio_num_t)pin) != ESP_OK) return 0;
    lp_gpio_wake_mask &= ~(1U << pin);
    return 1;
}

int bmx_esp32_lp_i2c_prepare(uint32_t sda_pin, uint32_t scl_pin, uint32_t baudrate)
{
    if (sda_pin != LP_I2C_SDA_IO || scl_pin != LP_I2C_SCL_IO ||
        (baudrate != 100000 && baudrate != 400000)) return 0;
    lp_core_i2c_cfg_t cfg = LP_CORE_I2C_DEFAULT_CONFIG();
    cfg.i2c_pin_cfg.sda_io_num = (gpio_num_t)sda_pin;
    cfg.i2c_pin_cfg.scl_io_num = (gpio_num_t)scl_pin;
    cfg.i2c_timing_cfg.clk_speed_hz = baudrate;
    return lp_core_i2c_master_init(LP_I2C_NUM_0, &cfg) == ESP_OK;
}

int bmx_esp32_lp_i2c_prepare_default(uint32_t baudrate)
{
    return bmx_esp32_lp_i2c_prepare(LP_I2C_SDA_IO, LP_I2C_SCL_IO, baudrate);
}

/* UART configuration belongs to the main CPU; the LP image uses controller 0. */
int bmx_esp32_lp_uart_prepare(uint32_t tx_pin, uint32_t rx_pin, uint32_t baudrate)
{
#if SOC_ULP_LP_UART_SUPPORTED
    if (tx_pin == rx_pin || tx_pin >= SOC_RTCIO_PIN_COUNT ||
        rx_pin >= SOC_RTCIO_PIN_COUNT || baudrate < 1200 || baudrate > 115200)
        return 0;
#if !SOC_LP_GPIO_MATRIX_SUPPORTED
    if (tx_pin != LP_UART_DEFAULT_TX_GPIO_NUM || rx_pin != LP_UART_DEFAULT_RX_GPIO_NUM)
        return 0;
#endif
    lp_uart_prepared = false;
    lp_uart_wake_prepared = false;
    lp_core_uart_cfg_t cfg = LP_CORE_UART_DEFAULT_CONFIG();
    cfg.uart_pin_cfg.tx_io_num = (gpio_num_t)tx_pin;
    cfg.uart_pin_cfg.rx_io_num = (gpio_num_t)rx_pin;
    cfg.uart_proto_cfg.baud_rate = (int)baudrate;
    if (lp_core_uart_init(&cfg) != ESP_OK) return 0;
    /* UART idles high; bias an unconnected RX input rather than receiving
       spurious bytes while a peer is not yet driving it. */
    if (rtc_gpio_pulldown_dis((gpio_num_t)rx_pin) != ESP_OK ||
        rtc_gpio_pullup_en((gpio_num_t)rx_pin) != ESP_OK) return 0;
#if SOC_LP_GPIO_MATRIX_SUPPORTED
    if (tx_pin != LP_UART_DEFAULT_TX_GPIO_NUM) {
        /* UART TX is always driven (no half-duplex or hardware flow
           control). For a matrix-routed pin, enable the pad explicitly. */
        if (rtc_gpio_set_direction((gpio_num_t)tx_pin, RTC_GPIO_MODE_OUTPUT_ONLY) != ESP_OK)
            return 0;
        rtcio_ll_set_output_enable_ctrl(rtc_io_number_get((gpio_num_t)tx_pin), false, false);
    }
#endif
    lp_uart_prepared = true;
    return 1;
#else
    return 0;
#endif
}

int bmx_esp32_lp_uart_prepare_wake_bytes(uint32_t count)
{
#if SOC_ULP_LP_UART_SUPPORTED && SOC_UART_WAKEUP_SUPPORT_FIFO_THRESH_MODE
    if (!lp_uart_prepared || count == 0 || count > SOC_LP_UART_FIFO_LEN)
        return 0;
    uart_wakeup_cfg_t cfg = {
        .wakeup_mode = UART_WK_MODE_FIFO_THRESH,
        .rx_fifo_threshold = (uint16_t)count,
    };
    if (lp_core_uart_wakeup_setup(&cfg) != ESP_OK) return 0;
    lp_uart_wake_prepared = true;
    return 1;
#else
    (void)count;
    return 0;
#endif
}

int bmx_esp32_lp_adc_prepare(uint32_t pin)
{
#if BMX_ESP32_LP_ADC && SOC_LP_ADC_SUPPORTED
    /* ESP32-P4 ADC1 channels 0..7 map to GPIO16..23. LP ADC2 is unavailable. */
    /* Runtime ADC-backed entropy usage leaves the current P4 LP ADC power
       state unsuitable for sleep even after entropy is disabled. Require a
       fresh HP boot rather than report successful preparation. */
    if (pin < 16 || pin > 23 || bmx_esp32_random_internal_entropy_used()) return 0;
    if (!lp_adc_initialized) {
        if (lp_core_lp_adc_init(ADC_UNIT_1) != ESP_OK) return 0;
        lp_adc_initialized = true;
        bmx_esp32_adc_mark_lp_initialized();
    }
    adc_channel_t channel = (adc_channel_t)(pin - 16);
    const lp_core_lp_adc_chan_cfg_t config = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    if (lp_core_lp_adc_config_channel(ADC_UNIT_1, channel, &config) != ESP_OK) return 0;
    lp_adc_prepared_mask |= UINT32_C(1) << channel;
    return 1;
#else
    return 0;
#endif
}

int bmx_esp32_lp_spi_prepare(uint32_t rx, uint32_t tx, uint32_t clk,
                            uint32_t cs, uint32_t baudrate, uint32_t mode,
                            uint32_t bit_order)
{
#if BMX_ESP32_LP_SPI && SOC_LP_SPI_SUPPORTED
    if (rx >= SOC_RTCIO_PIN_COUNT || tx >= SOC_RTCIO_PIN_COUNT ||
        clk >= SOC_RTCIO_PIN_COUNT || cs >= SOC_RTCIO_PIN_COUNT ||
        rx == tx || rx == clk || rx == cs || tx == clk || tx == cs || clk == cs ||
        baudrate < 10000 || baudrate > 1000000 || mode > 3 || bit_order > 1)
        return 0;

    /* Match the driver clock calculation; publish the achieved nominal rate. */
    uint32_t source = esp_clk_tree_lp_fast_get_freq_hz(ESP_CLK_TREE_SRC_FREQ_PRECISION_APPROX);
    spi_ll_clock_val_t clock;
    int actual = spi_ll_master_cal_clock(source, baudrate, 128, &clock);
    if (actual <= 0 || baudrate > source) return 0;

    lp_spi_baudrate = 0;
    const lp_spi_bus_config_t bus = {
        .mosi_io_num = (int)tx, .miso_io_num = (int)rx, .sclk_io_num = (int)clk
    };
    const lp_spi_device_config_t device = {
        .cs_io_num = (int)cs, .clock_speed_hz = (int)baudrate,
        .spi_mode = (int)mode, .flags = bit_order ? 0 : LP_SPI_DEVICE_BIT_LSBFIRST
    };
    if (lp_core_lp_spi_bus_initialize(0, &bus) != ESP_OK ||
        lp_core_lp_spi_bus_add_device(0, &device) != ESP_OK) return 0;

    /* In master mode MISO is strictly an input; MOSI and SCK are outputs.
       Explicit pad direction prevents unwanted matrix output enables. */
    if (rtc_gpio_set_direction((gpio_num_t)rx, RTC_GPIO_MODE_INPUT_ONLY) != ESP_OK ||
        rtc_gpio_set_direction((gpio_num_t)tx, RTC_GPIO_MODE_OUTPUT_ONLY) != ESP_OK ||
        rtc_gpio_set_direction((gpio_num_t)clk, RTC_GPIO_MODE_OUTPUT_ONLY) != ESP_OK)
        return 0;
    rtcio_ll_set_output_enable_ctrl(rtc_io_number_get((gpio_num_t)tx), false, false);
    rtcio_ll_set_output_enable_ctrl(rtc_io_number_get((gpio_num_t)clk), false, false);

    /* Portable SPI uses GPIO chip-select, not a pulse per FIFO segment. */
    LP_SPI_LL_GET_HW()->spi_misc.reg_cs0_dis = 1;
    if (rtc_gpio_init((gpio_num_t)cs) != ESP_OK ||
        rtc_gpio_set_level((gpio_num_t)cs, 1) != ESP_OK ||
        rtc_gpio_set_direction((gpio_num_t)cs, RTC_GPIO_MODE_OUTPUT_ONLY) != ESP_OK)
        return 0;
    rtcio_ll_set_output_enable_ctrl(rtc_io_number_get((gpio_num_t)cs), false, false);
    lp_spi_pins = rx | (tx << 8) | (clk << 16) | (cs << 24);
    lp_spi_baudrate = (uint32_t)actual;
    return 1;
#else
    return 0;
#endif
}

#if BMX_ESP32_LP_SYNC
#define BMX_SYNC_HP 1
#include "lp_sync.c"
#else
int32_t bmx_esp32_lp_lock(uint32_t ms) { (void)ms; return 0; }
int32_t bmx_esp32_lp_unlock(void) { return 0; }
int32_t bmx_esp32_lp_mailbox_send(uint32_t value) { (void)value; return 0; }
int32_t bmx_esp32_lp_mailbox_receive(uint32_t *value) { (void)value; return 0; }
int32_t bmx_esp32_lp_async_mailbox_init(void) { return 0; }
int32_t bmx_esp32_lp_async_mailbox_send(uint32_t value) { (void)value; return 0; }
int32_t bmx_esp32_lp_async_mailbox_send_confirmed(uint32_t value, uint32_t ms) { (void)value; (void)ms; return 0; }
int32_t bmx_esp32_lp_async_mailbox_deinit(void) { return 0; }
int32_t bmx_esp32_lp_async_mailbox_start(uint32_t count) { (void)count; return 0; }
int32_t bmx_esp32_lp_async_mailbox_cancel(uint32_t *remaining) { (void)remaining; return 0; }
int32_t bmx_esp32_lp_async_mailbox_read(uint32_t *value) { (void)value; return 0; }
uint32_t bmx_esp32_lp_async_mailbox_dropped(void) { return 0; }
void bmx_esp32_lp_memory_barrier(void) { __asm__ volatile("fence rw, rw" ::: "memory"); }
#endif
