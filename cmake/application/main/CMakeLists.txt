set(ESP32_MODULE_ROOT "${BLITZMAX_ESP32_SDK}/mod/esp32.mod")
set(EMBEDDED_MODULE_ROOT "${BLITZMAX_ESP32_SDK}/mod/embedded.mod")
set(BRL_BLITZ_ROOT "${BLITZMAX_ESP32_SDK}/mod/brl.mod/blitz.mod")
set(GENERATED_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(GENERATED_BOOTSTRAP_C "${GENERATED_DIRECTORY}/blitzmax_esp32_modules.c")
set(GENERATED_ENTRY_C "${GENERATED_DIRECTORY}/blitzmax_esp32_entry.c")

if (NOT DEFINED BLITZMAX_ESP32_ARENA_IN_PSRAM)
    set(BLITZMAX_ESP32_ARENA_IN_PSRAM 0)
endif()

if (DEFINED BLITZMAX_ESP32_NATIVE_CMAKE)
    include("${BLITZMAX_ESP32_NATIVE_CMAKE}")
endif()

set(BLITZMAX_ESP32_NETWORK_SOURCES)
set(BLITZMAX_ESP32_NETWORK_REQUIREMENTS)
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_embedded_network_httpstls_httpstls" BLITZMAX_ESP32_HTTPSTLS_INDEX)
if (NOT BLITZMAX_ESP32_HTTPSTLS_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${EMBEDDED_MODULE_ROOT}/network.mod/httpstls.mod/native/httpstls.c")
    list(APPEND BLITZMAX_ESP32_NETWORK_REQUIREMENTS mbedtls)
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_esp32_network_zigbee_zigbee" BLITZMAX_ESP32_ZIGBEE_INDEX)
if (NOT BLITZMAX_ESP32_ZIGBEE_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${ESP32_MODULE_ROOT}/network.mod/zigbee.mod/native/esp32_zigbee_core.c")
    list(APPEND BLITZMAX_ESP32_NETWORK_REQUIREMENTS espressif__esp-zigbee-lib esp_pm nvs_flash)
endif()
set(BLITZMAX_ESP32_RMT_SOURCES)
set(BLITZMAX_ESP32_RMT_REQUIREMENTS)
set(BLITZMAX_ESP32_PULSE_COUNTER_SOURCES)
set(BLITZMAX_ESP32_GPTIMER_SOURCES)
set(BLITZMAX_ESP32_DISPLAY_REQUIREMENTS)
set(BLITZMAX_ESP32_TOUCH_REQUIREMENTS esp_driver_touch_sens)
if (BLITZMAX_ESP32_RGB_DISPLAY_ENABLED)
    list(APPEND BLITZMAX_ESP32_DISPLAY_REQUIREMENTS esp_driver_ppa esp_lcd esp_mm)
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_esp32_drivers_touch_gt1151_gt1151" BLITZMAX_ESP32_GT1151_INDEX)
if (NOT BLITZMAX_ESP32_GT1151_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_TOUCH_REQUIREMENTS bmx_gt1151_dependency espressif__esp_lcd_touch_gt1151)
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_esp32_hardware_rmt_rmt" BLITZMAX_ESP32_RMT_INDEX)
if (NOT BLITZMAX_ESP32_RMT_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_RMT_SOURCES
        "${ESP32_MODULE_ROOT}/hardware.mod/rmt.mod/native/esp32_rmt.c")
    list(APPEND BLITZMAX_ESP32_RMT_REQUIREMENTS esp_driver_rmt)
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_esp32_hardware_pulsecounter_pulsecounter" BLITZMAX_ESP32_PULSE_COUNTER_INDEX)
if (NOT BLITZMAX_ESP32_PULSE_COUNTER_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_PULSE_COUNTER_SOURCES
        "${ESP32_MODULE_ROOT}/hardware.mod/pulsecounter.mod/native/esp32_pulse_counter.c")
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_esp32_hardware_gptimer_gptimer" BLITZMAX_ESP32_GPTIMER_INDEX)
if (NOT BLITZMAX_ESP32_GPTIMER_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_GPTIMER_SOURCES
        "${ESP32_MODULE_ROOT}/hardware.mod/gptimer.mod/native/esp32_gptimer.c")
endif()
if (BLITZMAX_ESP32_BLE_ENABLED)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${ESP32_MODULE_ROOT}/network.mod/ble.mod/native/esp32_ble.c")
    list(APPEND BLITZMAX_ESP32_NETWORK_REQUIREMENTS bt nvs_flash)
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_esp32_network_hosted_hosted" BLITZMAX_ESP32_HOSTED_MANAGEMENT_INDEX)
if (NOT BLITZMAX_ESP32_HOSTED_MANAGEMENT_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${ESP32_MODULE_ROOT}/network.mod/hosted.mod/native/esp32_hosted.c")
endif()
if (BLITZMAX_ESP32_HOSTED_ENABLED)
    list(APPEND BLITZMAX_ESP32_NETWORK_REQUIREMENTS bmx_hosted_dependency espressif__esp_hosted espressif__esp_wifi_remote)
endif()
if (BLITZMAX_ESP32_WIFI_ENABLED)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${ESP32_MODULE_ROOT}/network.mod/wifi.mod/native/esp32_wifi.c")
    list(APPEND BLITZMAX_ESP32_NETWORK_REQUIREMENTS esp_event esp_netif esp_wifi nvs_flash)
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_esp32_network_espnow_espnow" BLITZMAX_ESP32_ESPNOW_INDEX)
if (NOT BLITZMAX_ESP32_ESPNOW_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${ESP32_MODULE_ROOT}/network.mod/espnow.mod/native/esp32_espnow.c")
    list(APPEND BLITZMAX_ESP32_NETWORK_REQUIREMENTS esp_wifi)
endif()
if (BLITZMAX_ESP32_ETHERNET_ENABLED)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${ESP32_MODULE_ROOT}/network.mod/ethernet.mod/native/esp32_ethernet.c")
    list(APPEND BLITZMAX_ESP32_NETWORK_REQUIREMENTS esp_eth esp_event esp_netif)
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_embedded_network_thread_thread" BLITZMAX_ESP32_THREAD_INDEX)
if (NOT BLITZMAX_ESP32_THREAD_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${EMBEDDED_MODULE_ROOT}/network.mod/thread.mod/native/thread_openthread.c"
        "${ESP32_MODULE_ROOT}/network.mod/thread.mod/native/esp32_thread.c")
    list(APPEND BLITZMAX_ESP32_NETWORK_REQUIREMENTS openthread esp_event esp_netif lwip nvs_flash)
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_esp32_network_threadborderrouter_threadborderrouter" BLITZMAX_ESP32_BORDER_ROUTER_INDEX)
if (NOT BLITZMAX_ESP32_BORDER_ROUTER_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${ESP32_MODULE_ROOT}/network.mod/threadborderrouter.mod/native/esp32_thread_border_router.c")
    list(APPEND BLITZMAX_ESP32_NETWORK_REQUIREMENTS espressif__mdns)
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_embedded_network_threaddiscovery_threaddiscovery" BLITZMAX_ESP32_DISCOVERY_INDEX)
if (NOT BLITZMAX_ESP32_DISCOVERY_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${EMBEDDED_MODULE_ROOT}/network.mod/thread.mod/native/thread_discovery.c")
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_embedded_network_threadcoap_threadcoap" BLITZMAX_ESP32_COAP_INDEX)
if (NOT BLITZMAX_ESP32_COAP_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${EMBEDDED_MODULE_ROOT}/network.mod/thread.mod/native/thread_coap.c")
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_embedded_network_threadcoapblock_threadcoapblock" BLITZMAX_ESP32_COAP_BLOCK_INDEX)
if (NOT BLITZMAX_ESP32_COAP_BLOCK_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${EMBEDDED_MODULE_ROOT}/network.mod/thread.mod/native/thread_coap_block.c")
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_embedded_network_threadcoapobserve_threadcoapobserve" BLITZMAX_ESP32_COAP_OBSERVE_INDEX)
if (NOT BLITZMAX_ESP32_COAP_OBSERVE_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${EMBEDDED_MODULE_ROOT}/network.mod/thread.mod/native/thread_coap_observe.c")
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_embedded_network_threadcoapsecure_threadcoapsecure" BLITZMAX_ESP32_COAP_SECURE_INDEX)
if (NOT BLITZMAX_ESP32_COAP_SECURE_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${EMBEDDED_MODULE_ROOT}/network.mod/thread.mod/native/thread_coap_secure.c")
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_embedded_network_threadtcp_threadtcp" BLITZMAX_ESP32_TCP_INDEX)
if (NOT BLITZMAX_ESP32_TCP_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${EMBEDDED_MODULE_ROOT}/network.mod/thread.mod/native/thread_tcp.c")
endif()
list(FIND BLITZMAX_ESP32_MODULE_INITIALIZERS "__bb_embedded_network_mqtt_mqtt" BLITZMAX_ESP32_MQTT_INDEX)
if (NOT BLITZMAX_ESP32_MQTT_INDEX EQUAL -1)
    list(APPEND BLITZMAX_ESP32_NETWORK_SOURCES
        "${ESP32_MODULE_ROOT}/network.mod/mqtt.mod/native/esp32_mqtt.c")
    list(APPEND BLITZMAX_ESP32_NETWORK_REQUIREMENTS bmx_mqtt_dependency esp_event)
endif()
file(MAKE_DIRECTORY "${GENERATED_DIRECTORY}")
file(WRITE "${GENERATED_BOOTSTRAP_C}" "/* Generated ESP32 module initialization order. */\n")
foreach(module_initializer IN LISTS BLITZMAX_ESP32_MODULE_INITIALIZERS)
    file(APPEND "${GENERATED_BOOTSTRAP_C}" "extern int ${module_initializer}(void);\n")
endforeach()
file(APPEND "${GENERATED_BOOTSTRAP_C}" "void bmx_embedded_modules_init(void) {\n")
foreach(module_initializer IN LISTS BLITZMAX_ESP32_MODULE_INITIALIZERS)
    file(APPEND "${GENERATED_BOOTSTRAP_C}" "    (void)${module_initializer}();\n")
endforeach()
file(APPEND "${GENERATED_BOOTSTRAP_C}" "}\n")

file(WRITE "${GENERATED_ENTRY_C}"
    "extern int main(void);\n"
    "void app_main(void) { (void)main(); }\n")

set(BLITZMAX_ESP32_SOURCES
    ${BLITZMAX_GENERATED_C}
    ${BLITZMAX_ESP32_GENERATED_SOURCES}
    ${BLITZMAX_PICO_NATIVE_SOURCES}
    "${GENERATED_BOOTSTRAP_C}"
    "${GENERATED_ENTRY_C}"
    "${EMBEDDED_MODULE_ROOT}/runtime.mod/native/embedded_runtime.c"
    "${EMBEDDED_MODULE_ROOT}/runtime.mod/native/embedded_string_integer.c"
    "${EMBEDDED_MODULE_ROOT}/runtime.mod/native/embedded_string_float.cpp"
    "${EMBEDDED_MODULE_ROOT}/runtime.mod/native/embedded_unicode.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_adc.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_calendar.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_device.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_runtime.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_events.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_gpio.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_i2c.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_nvs.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_ota.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_partition.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_random.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_pwm.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_power.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_spi.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_time.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_uart.c"
    "${ESP32_MODULE_ROOT}/runtime.mod/native/esp32_watchdog.c"
    ${BLITZMAX_ESP32_NETWORK_SOURCES}
    ${BLITZMAX_ESP32_RMT_SOURCES}
    ${BLITZMAX_ESP32_PULSE_COUNTER_SOURCES}
    ${BLITZMAX_ESP32_GPTIMER_SOURCES}
    "${BRL_BLITZ_ROOT}/ryu/ryu/f2s.c"
    "${BRL_BLITZ_ROOT}/ryu/ryu/d2s.c"
)

set(BLITZMAX_ESP32_LP_REQUIREMENTS)
if (BLITZMAX_ESP32_LP_C)
    list(APPEND BLITZMAX_ESP32_SOURCES "${CMAKE_CURRENT_LIST_DIR}/lp_support.c")
    list(APPEND BLITZMAX_ESP32_LP_REQUIREMENTS ulp)
endif()

option(BLITZMAX_ESP32_GC_MULTICORE "Enable the internal two-task managed GC prototype" OFF)
if (BLITZMAX_ESP32_GC_MULTICORE)
    list(APPEND BLITZMAX_ESP32_SOURCES
        "${EMBEDDED_MODULE_ROOT}/runtime.mod/native/embedded_gc_handshake.c")
endif()

idf_component_register(
    SRCS ${BLITZMAX_ESP32_SOURCES}
    INCLUDE_DIRS
        "${EMBEDDED_MODULE_ROOT}/runtime.mod/native/include"
        "${ESP32_MODULE_ROOT}/runtime.mod/native/include"
        "${BLITZMAX_ESP32_SDK}/mod"
        "${BLITZMAX_APPLICATION_ROOT}"
        "${BRL_BLITZ_ROOT}"
        "${BRL_BLITZ_ROOT}/ryu"
    REQUIRES ${BLITZMAX_ESP32_LP_REQUIREMENTS}
    PRIV_REQUIRES app_update bootloader_support esp_adc esp_driver_gpio esp_driver_gptimer esp_driver_i2c esp_driver_ledc esp_driver_pcnt esp_driver_sdmmc esp_driver_spi esp_driver_uart esp_hw_support esp_partition esp_psram esp_system esp_timer fatfs freertos heap joltwallet__littlefs nvs_flash sdmmc ${BLITZMAX_ESP32_NETWORK_REQUIREMENTS} ${BLITZMAX_ESP32_RMT_REQUIREMENTS} ${BLITZMAX_ESP32_DISPLAY_REQUIREMENTS} ${BLITZMAX_ESP32_TOUCH_REQUIREMENTS}
)
if (BLITZMAX_ESP32_LP_C)
    if (IDF_TARGET STREQUAL "esp32p4")
        target_include_directories(${COMPONENT_LIB} PRIVATE
            "${IDF_PATH}/components/esp_driver_touch_sens/common")
    endif()
    # ulp_embed_binary passes this component's public includes into the LP
    # external project. The ordinary HP source graph keeps most HAL includes
    # private, so expose the LP dependencies explicitly for that sub-build.
    foreach(lp_dependency IN ITEMS
            esp_adc esp_driver_gpio esp_driver_i2s esp_driver_uart
            esp_hal_clock esp_hal_gpspi esp_hal_i2c esp_hal_i2s
            esp_hal_rtc_timer esp_hal_touch_sens vfs ulp)
        idf_component_get_property(lp_dependency_lib ${lp_dependency} COMPONENT_LIB)
        target_include_directories(${COMPONENT_LIB} PUBLIC
            "$<TARGET_PROPERTY:${lp_dependency_lib},INTERFACE_INCLUDE_DIRECTORIES>")
    endforeach()
    set(BLITZMAX_ESP32_LP_SOURCES
        "${BLITZMAX_ESP32_LP_C}"
        ${BLITZMAX_ESP32_LP_MODULES}
        "${CMAKE_CURRENT_LIST_DIR}/lp_gpio.c"
        "${CMAKE_CURRENT_LIST_DIR}/lp_api.c"
        "${CMAKE_CURRENT_LIST_DIR}/lp_i2c.c"
        "${CMAKE_CURRENT_LIST_DIR}/lp_irq.c"
        "${CMAKE_CURRENT_LIST_DIR}/lp_uart.c")
    if (BLITZMAX_ESP32_LP_ADC)
        target_compile_definitions(${COMPONENT_LIB} PRIVATE BMX_ESP32_LP_ADC=1)
        list(APPEND BLITZMAX_ESP32_LP_SOURCES "${CMAKE_CURRENT_LIST_DIR}/lp_adc.c")
    endif()
    if (BLITZMAX_ESP32_LP_SPI)
        target_compile_definitions(${COMPONENT_LIB} PRIVATE BMX_ESP32_LP_SPI=1)
        list(APPEND BLITZMAX_ESP32_LP_SOURCES "${CMAKE_CURRENT_LIST_DIR}/lp_spi.c")
    endif()
    if (BLITZMAX_ESP32_LP_SYNC)
        target_compile_definitions(${COMPONENT_LIB} PRIVATE BMX_ESP32_LP_SYNC=1)
        list(APPEND BLITZMAX_ESP32_LP_SOURCES "${CMAKE_CURRENT_LIST_DIR}/lp_sync.c")
    endif()
    # Use the IDF LP project setup with a local LP CMake project so math
    # operators can link libm without adding HP runtime dependencies.
    set(BLITZMAX_ESP32_LP_PROJECT "${CMAKE_CURRENT_LIST_DIR}/lp_project")
    set(BLITZMAX_ESP32_LP_CACHE "${CMAKE_CURRENT_BINARY_DIR}/lp_core_main/CMakeCache.txt")
    if (EXISTS "${BLITZMAX_ESP32_LP_CACHE}")
        file(STRINGS "${BLITZMAX_ESP32_LP_CACHE}" BLITZMAX_ESP32_LP_HOME
            REGEX "^CMAKE_HOME_DIRECTORY:INTERNAL=")
        if (BLITZMAX_ESP32_LP_HOME AND
                NOT BLITZMAX_ESP32_LP_HOME STREQUAL
                "CMAKE_HOME_DIRECTORY:INTERNAL=${BLITZMAX_ESP32_LP_PROJECT}")
            file(REMOVE_RECURSE "${CMAKE_CURRENT_BINARY_DIR}/lp_core_main")
            file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/lp_core_main")
        endif()
    endif()
    __setup_ulp_project(lp_core_main "${BLITZMAX_ESP32_LP_PROJECT}"
        "ulp_" "" "${BLITZMAX_ESP32_LP_SOURCES}" "${CMAKE_CURRENT_LIST_DIR}/lp_support.c")
endif()
if (NOT BLITZMAX_ESP32_HTTPSTLS_INDEX EQUAL -1)
    idf_component_get_property(BLITZMAX_ESP32_MBEDTLS_LIB mbedtls COMPONENT_LIB)
    target_link_libraries(${COMPONENT_LIB} PRIVATE ${BLITZMAX_ESP32_MBEDTLS_LIB})
endif()
if (BLITZMAX_ESP32_RGB_DISPLAY_ENABLED)
    # The project seeds these drivers during component discovery. Link their
    # component targets explicitly so public headers reach imported native code.
    idf_component_get_property(BLITZMAX_ESP32_LCD_LIB esp_lcd COMPONENT_LIB)
    idf_component_get_property(BLITZMAX_ESP32_PPA_LIB esp_driver_ppa COMPONENT_LIB)
    idf_component_get_property(BLITZMAX_ESP32_MM_LIB esp_mm COMPONENT_LIB)
    target_link_libraries(${COMPONENT_LIB} PRIVATE ${BLITZMAX_ESP32_MM_LIB} ${BLITZMAX_ESP32_LCD_LIB})
    target_link_libraries(${COMPONENT_LIB} PRIVATE ${BLITZMAX_ESP32_PPA_LIB})
endif()
if (NOT BLITZMAX_ESP32_GT1151_INDEX EQUAL -1)
    idf_component_get_property(BLITZMAX_ESP32_GT1151_LIB espressif__esp_lcd_touch_gt1151 COMPONENT_LIB)
    target_link_libraries(${COMPONENT_LIB} PRIVATE ${BLITZMAX_ESP32_GT1151_LIB})
endif()
if (NOT BLITZMAX_ESP32_MQTT_INDEX EQUAL -1)
    idf_component_get_property(BLITZMAX_ESP32_MQTT_DIR espressif__mqtt COMPONENT_DIR)
    idf_component_get_property(BLITZMAX_ESP32_MQTT_LIB espressif__mqtt COMPONENT_LIB)
    target_include_directories(${COMPONENT_LIB} PRIVATE "${BLITZMAX_ESP32_MQTT_DIR}/include")
    target_link_libraries(${COMPONENT_LIB} PRIVATE ${BLITZMAX_ESP32_MQTT_LIB})
endif()
if (NOT BLITZMAX_ESP32_ZIGBEE_INDEX EQUAL -1)
    idf_component_get_property(BLITZMAX_ESP32_ZIGBEE_DIR espressif__esp-zigbee-lib COMPONENT_DIR)
    idf_component_get_property(BLITZMAX_ESP32_ZIGBEE_LIB espressif__esp-zigbee-lib COMPONENT_LIB)
    target_include_directories(${COMPONENT_LIB} PRIVATE "${BLITZMAX_ESP32_ZIGBEE_DIR}/include")
    target_link_libraries(${COMPONENT_LIB} PRIVATE ${BLITZMAX_ESP32_ZIGBEE_LIB})
endif()

if (BLITZMAX_ESP32_NET_ENABLED)
    idf_component_get_property(BLITZMAX_ESP32_LWIP_LIB lwip COMPONENT_LIB)
    idf_component_get_property(BLITZMAX_ESP32_NETIF_LIB esp_netif COMPONENT_LIB)
    target_link_libraries(${COMPONENT_LIB} PRIVATE
        ${BLITZMAX_ESP32_LWIP_LIB}
        ${BLITZMAX_ESP32_NETIF_LIB})
endif()
if (NOT BLITZMAX_ESP32_THREAD_INDEX EQUAL -1)
    idf_component_get_property(BLITZMAX_ESP32_OT_LIB openthread COMPONENT_LIB)
    target_link_libraries(${COMPONENT_LIB} PRIVATE ${BLITZMAX_ESP32_OT_LIB})
endif()
if (NOT BLITZMAX_ESP32_BORDER_ROUTER_INDEX EQUAL -1)
    idf_component_get_property(BLITZMAX_ESP32_MDNS_LIB espressif__mdns COMPONENT_LIB)
    # The prebuilt OpenThread border-router archive uses mDNS symbols. Keep
    # mDNS after that archive for the static linker.
    target_link_libraries(openthread_br INTERFACE ${BLITZMAX_ESP32_MDNS_LIB})
endif()

if (BLITZMAX_ESP32_HOSTED_ENABLED)
    idf_component_get_property(BLITZMAX_ESP32_HOSTED_LIB espressif__esp_hosted COMPONENT_LIB)
    target_link_libraries(${COMPONENT_LIB} PRIVATE ${BLITZMAX_ESP32_HOSTED_LIB})
endif()

if (BLITZMAX_ESP32_WIFI_ENABLED)
    idf_component_get_property(BLITZMAX_ESP32_ESP_EVENT_LIB esp_event COMPONENT_LIB)
    idf_component_get_property(BLITZMAX_ESP32_ESP_NETIF_LIB esp_netif COMPONENT_LIB)
    idf_component_get_property(BLITZMAX_ESP32_ESP_WIFI_LIB esp_wifi COMPONENT_LIB)
    idf_component_get_property(BLITZMAX_ESP32_NVS_FLASH_LIB nvs_flash COMPONENT_LIB)
    target_link_libraries(${COMPONENT_LIB} PRIVATE
        ${BLITZMAX_ESP32_ESP_EVENT_LIB}
        ${BLITZMAX_ESP32_ESP_NETIF_LIB}
        ${BLITZMAX_ESP32_ESP_WIFI_LIB}
        ${BLITZMAX_ESP32_NVS_FLASH_LIB})
endif()

if (BLITZMAX_ESP32_ETHERNET_ENABLED)
    idf_component_get_property(BLITZMAX_ESP32_ESP_ETH_LIB esp_eth COMPONENT_LIB)
    idf_component_get_property(BLITZMAX_ESP32_ESP_EVENT_LIB esp_event COMPONENT_LIB)
    idf_component_get_property(BLITZMAX_ESP32_ESP_NETIF_LIB esp_netif COMPONENT_LIB)
    target_link_libraries(${COMPONENT_LIB} PRIVATE
        ${BLITZMAX_ESP32_ESP_ETH_LIB}
        ${BLITZMAX_ESP32_ESP_EVENT_LIB}
        ${BLITZMAX_ESP32_ESP_NETIF_LIB})
endif()

if (BLITZMAX_ESP32_BLE_ENABLED)
    idf_component_get_property(BLITZMAX_ESP32_BT_LIB bt COMPONENT_LIB)
    idf_component_get_property(BLITZMAX_ESP32_NVS_FLASH_LIB nvs_flash COMPONENT_LIB)
    target_link_libraries(${COMPONENT_LIB} PRIVATE
        ${BLITZMAX_ESP32_BT_LIB}
        ${BLITZMAX_ESP32_NVS_FLASH_LIB})
endif()

if (NOT BLITZMAX_ESP32_RMT_INDEX EQUAL -1)
    idf_component_get_property(BLITZMAX_ESP32_RMT_LIB esp_driver_rmt COMPONENT_LIB)
    target_link_libraries(${COMPONENT_LIB} PRIVATE ${BLITZMAX_ESP32_RMT_LIB})
endif()

if (DEFINED BLITZMAX_ESP32_BOARD_INCLUDE)
    target_include_directories(${COMPONENT_LIB} PRIVATE "${BLITZMAX_ESP32_BOARD_INCLUDE}")
endif()

target_compile_definitions(${COMPONENT_LIB} PRIVATE
    BMX_EMBEDDED=1
    BMX_ESP32=1
    RYU_OPTIMIZE_SIZE=1
    BMX_EMBEDDED_ARENA_SIZE=${BLITZMAX_ESP32_ARENA_SIZE}u
    BMX_EMBEDDED_ARENA_IN_PSRAM=${BLITZMAX_ESP32_ARENA_IN_PSRAM}
)
if (BLITZMAX_ESP32_GC_MULTICORE)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE BMX_EMBEDDED_MULTICORE=1)
    if ("$ENV{BMX_EMBEDDED_GC_PERF_COUNTERS}" STREQUAL "1")
        target_compile_definitions(${COMPONENT_LIB} PRIVATE BMX_EMBEDDED_GC_PERF_COUNTERS=1)
    endif()
    if ("$ENV{BMX_EMBEDDED_GC_PHASE_TIME}" STREQUAL "1")
        target_compile_definitions(${COMPONENT_LIB} PRIVATE BMX_EMBEDDED_GC_PHASE_TIME=1)
    endif()
endif()
target_compile_options(${COMPONENT_LIB} PRIVATE
    -Wno-error=unused-const-variable
    -Wno-error=clobbered
    -Wno-error=misleading-indentation
    -Wno-error=type-limits
)

if (BLITZMAX_PICO_NATIVE_LINK_OPTIONS)
    target_link_options(${COMPONENT_LIB} PRIVATE ${BLITZMAX_PICO_NATIVE_LINK_OPTIONS})
endif()
