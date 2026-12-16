if("$ENV{EARTHWILD_WATCH_206}" STREQUAL "ON")
  set(earthwild_bsp waveshare__esp32_s3_touch_amoled_2_06)
else()
  set(earthwild_bsp waveshare__esp32_s3_touch_amoled_1_8)
endif()
idf_component_register(SRCS "hw_board.cpp" INCLUDE_DIRS "."
  REQUIRES ${earthwild_bsp} waveshare__qmi8658 waveshare__pcf85063a
           esp_driver_gpio esp_driver_i2c esp_timer nvs_flash espressif__esp_lvgl_port)
