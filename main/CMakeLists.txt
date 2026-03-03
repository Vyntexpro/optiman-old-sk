
idf_component_register(SRCS "nvs_storage.c" "main.c" "network/network.c" "module/module.c" "queues.c"
                            "network/wi_fi/wi_fi.c" "semaphore_mutex.c"

                            "network/tcp/tcp_client_read.c" "network/tcp/tcp_client_read_bts.c"
                            "network/tcp/tcp_client_write.c" "network/tcp/tcp_client_write.c"
                            "network/tcp/tcp_connect_socket.c" "network/server_api/server_api_bts.c"

                            "network/mesh/heartbeat.c"
                            "network/mesh/node_dev_read.c" "network/mesh/node_dev_read_bts.c"
                            "network/mesh/node_dev_write.c" "network/mesh/node_dev_write_bts.c"

                            "module/buzzer/buzzer.c" "module/buzzer/buzzer_bts.c"
                            "module/led/led.c"  "module/rtc/rtc.c" "module/rtc/i2cdev.c" "module/rtc/pcf8563.c"
                            "module/rfid/rc522.c" "module/rfid/rfid.c"
                            "module/seven_segment/seven_segment.c" "module/seven_segment/seven_segment_bts.c" "module/seven_segment/max7219.c"
                            "module/energy_meter/hlw8032.c" "module/energy_meter/hlw8032_bts.c"
                            "module/display/display.c" "module/rgb_led/rgb_led.c" "module/fram/fram.c" "module/fram/fram_bts.c" "module/lis3dh/lis3dh.c" "module/lis3dh/lis3dh_reg.c" 

                            "network/Hawkbit/esp_https_ota.c" "network/Hawkbit/Hawkbit.c" "network/Hawkbit/HawkbitHttp.c" "network/Hawkbit/HawkbitJson.c"
                            "programmer/data_store_nvs.c" "programmer/hotspot.c" "programmer/http_request.c" "programmer/programmer_main.c"
                            "programmer/scan.c" "network/Parser/http_parser_wrapper.c" "network/Parser/http_parser.c"
                    INCLUDE_DIRS "" "../include" "../include/firmware_version" "../include/network" "../include/module" "../include/network/Hawkbit" "../include/programmer" "network/Parser" "../include/network/mesh"
                    REQUIRES nvs_flash json ssd1306 led_strip esp_http_client esp_http_server bootloader_support esp_common app_update lwip
)
