#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "sdkconfig.h"
#include "esp_err.h"
#include "esp_event.h"
#include "esp_hosted.h"
#include "esp_app_format.h"
#include "esp_app_desc.h"
#include "blitzmax/embedded_runtime.h"

enum { OTA_IDLE, OTA_WRITING, OTA_STAGED, OTA_FAILED, OTA_ACTIVATED };
static int32_t ota_state;
static uint32_t ota_expected, ota_written;
static bool connected;

extern int32_t bmx_embedded_wifi_initialized(void) __attribute__((weak));
extern int32_t bmx_embedded_ble_initialized(void) __attribute__((weak));

static bool radios_idle(void) {
    return !(bmx_embedded_wifi_initialized && bmx_embedded_wifi_initialized()) &&
        !(bmx_embedded_ble_initialized && bmx_embedded_ble_initialized());
}

static const BMXEmbeddedString *hosted_string(const char *value) {
    return bmx_embedded_string_from_ascii(value, (int32_t)strlen(value));
}

int32_t bmx_hosted_connect(void) {
    esp_err_t result = esp_event_loop_create_default();
    if (result != ESP_OK && result != ESP_ERR_INVALID_STATE) return result;
    result = esp_hosted_init();
    if (result != ESP_OK) return result;
    result = esp_hosted_connect_to_slave();
    connected = result == ESP_OK;
    return result;
}

const BMXEmbeddedString *bmx_hosted_target(void) {
    return hosted_string(CONFIG_ESP_HOSTED_IDF_SLAVE_TARGET);
}
const BMXEmbeddedString *bmx_hosted_host_version(void) {
    char text[32];
    snprintf(text, sizeof(text), "%u.%u.%u", ESP_HOSTED_VERSION_MAJOR_1,
        ESP_HOSTED_VERSION_MINOR_1, ESP_HOSTED_VERSION_PATCH_1);
    return hosted_string(text);
}
const BMXEmbeddedString *bmx_hosted_result_name(int32_t result) {
    return hosted_string(esp_err_to_name(result));
}

int32_t bmx_hosted_version(uint32_t *major, uint32_t *minor, uint32_t *patch) {
    if (!major || !minor || !patch) return ESP_ERR_INVALID_ARG;
    *major = *minor = *patch = 0;
    if (!connected) return ESP_ERR_INVALID_STATE;
    esp_hosted_coprocessor_fwver_t version = {0};
    esp_err_t result = esp_hosted_get_coprocessor_fwversion(&version);
    if (result == ESP_OK) {
        *major = version.major1; *minor = version.minor1; *patch = version.patch1;
    }
    return result;
}

int32_t bmx_hosted_identity(uint32_t *chip, uint8_t *target, uint32_t capacity) {
    if (!chip || !target || !capacity) return ESP_ERR_INVALID_ARG;
    *chip = 0; memset(target, 0, capacity);
    if (!connected) return ESP_ERR_INVALID_STATE;
    esp_err_t result = esp_hosted_get_cp_info(chip, (char *)target, capacity);
    target[capacity - 1] = 0;
    return result;
}

/* Only the version family with separate stage/activate semantics is
 * supported. Unknown or legacy companions must be provisioned separately. */
static esp_err_t hosted_ota_compatible(esp_hosted_app_desc_t *remote) {
    if (!connected || !radios_idle() || ota_state != OTA_IDLE)
        return ESP_ERR_INVALID_STATE;
    uint32_t major, minor, patch;
    if (bmx_hosted_version(&major, &minor, &patch) != ESP_OK)
        return ESP_ERR_NOT_SUPPORTED;
    if (major != 2 || minor < 6) return ESP_ERR_NOT_SUPPORTED;
    uint8_t remote_target[32];
    uint32_t chip;
    esp_err_t result = bmx_hosted_identity(&chip, remote_target, sizeof(remote_target));
    if (result != ESP_OK || strcmp((char *)remote_target, CONFIG_ESP_HOSTED_IDF_SLAVE_TARGET))
        return ESP_ERR_NOT_SUPPORTED;
    memset(remote, 0, sizeof(*remote));
    result = esp_hosted_get_coprocessor_app_desc(remote);
    if (result != ESP_OK || remote->magic_word != ESP_HOSTED_APP_DESC_MAGIC_WORD ||
        !remote->project_name[0]) return ESP_ERR_NOT_SUPPORTED;
    return ESP_OK;
}

int32_t bmx_hosted_ota_preflight(void) {
    esp_hosted_app_desc_t remote;
    return hosted_ota_compatible(&remote);
}

static esp_chip_id_t image_chip(void) {
    const char *target = CONFIG_ESP_HOSTED_IDF_SLAVE_TARGET;
    if (!strcmp(target, "esp32c6")) return ESP_CHIP_ID_ESP32C6;
    if (!strcmp(target, "esp32c5")) return ESP_CHIP_ID_ESP32C5;
    if (!strcmp(target, "esp32c61")) return ESP_CHIP_ID_ESP32C61;
    if (!strcmp(target, "esp32")) return ESP_CHIP_ID_ESP32;
    return ESP_CHIP_ID_INVALID;
}

int32_t bmx_hosted_image_validate(const uint8_t *data, uint32_t size) {
    const size_t offset = sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t);
    if (!data || size < offset + sizeof(esp_app_desc_t) || size > 1024)
        return ESP_ERR_INVALID_SIZE;
    esp_image_header_t header;
    esp_app_desc_t desc;
    memcpy(&header, data, sizeof(header));
    memcpy(&desc, data + offset, sizeof(desc));
    if (header.magic != ESP_IMAGE_HEADER_MAGIC || !header.segment_count ||
        image_chip() == ESP_CHIP_ID_INVALID || header.chip_id != image_chip() ||
        desc.magic_word != ESP_APP_DESC_MAGIC_WORD)
        return ESP_ERR_INVALID_ARG;
    return ESP_OK;
}

int32_t bmx_hosted_ota_begin(const uint8_t *data, uint32_t size, uint32_t expected) {
    if (expected < size || !expected) return ESP_ERR_INVALID_SIZE;
    esp_err_t result = bmx_hosted_image_validate(data, size);
    if (result != ESP_OK) return result;
    /* Require live identity and the same companion application project,
     * not just a valid image for any ESP chip. */
    esp_hosted_app_desc_t remote;
    result = hosted_ota_compatible(&remote);
    if (result != ESP_OK) return result;
    esp_app_desc_t desc;
    memcpy(&desc, data + sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t), sizeof(desc));
    if (strncmp(remote.project_name, desc.project_name, sizeof(desc.project_name)))
        return ESP_ERR_INVALID_ARG;
    result = esp_hosted_slave_ota_begin();
    if (result != ESP_OK) { ota_state = OTA_FAILED; return result; }
    ota_expected = expected;
    ota_written = 0;
    result = esp_hosted_slave_ota_write((uint8_t *)data, size);
    if (result != ESP_OK) { ota_state = OTA_FAILED; return result; }
    ota_written = size;
    ota_state = OTA_WRITING;
    return ESP_OK;
}

int32_t bmx_hosted_ota_write(const uint8_t *data, uint32_t size) {
    if (ota_state != OTA_WRITING || !radios_idle()) return ESP_ERR_INVALID_STATE;
    if (!data || !size || size > 1024 || size > ota_expected - ota_written)
        return ESP_ERR_INVALID_SIZE;
    esp_err_t result = esp_hosted_slave_ota_write((uint8_t *)data, size);
    if (result != ESP_OK) { ota_state = OTA_FAILED; return result; }
    ota_written += size;
    return ESP_OK;
}

int32_t bmx_hosted_ota_finish(void) {
    if (ota_state != OTA_WRITING || !radios_idle()) return ESP_ERR_INVALID_STATE;
    if (ota_written != ota_expected) return ESP_ERR_INVALID_SIZE;
    esp_err_t result = esp_hosted_slave_ota_end();
    ota_state = result == ESP_OK ? OTA_STAGED : OTA_FAILED;
    return result;
}

int32_t bmx_hosted_ota_activate(void) {
    if (ota_state != OTA_STAGED || !radios_idle()) return ESP_ERR_INVALID_STATE;
    esp_err_t result = esp_hosted_slave_ota_activate();
    ota_state = result == ESP_OK ? OTA_ACTIVATED : OTA_FAILED;
    connected = false;
    return result;
}

int32_t bmx_hosted_ota_abandon(void) {
    if (ota_state != OTA_WRITING && ota_state != OTA_STAGED)
        return ESP_ERR_INVALID_STATE;
    /* No abort RPC exists in this version. Do not send End or Activate. */
    ota_state = OTA_FAILED;
    return ESP_OK;
}
int32_t bmx_hosted_ota_state(void) { return ota_state; }
uint32_t bmx_hosted_ota_written(void) { return ota_written; }
uint32_t bmx_hosted_ota_expected(void) { return ota_expected; }
