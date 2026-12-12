idf_component_register(SRCS "hw_board.cpp" INCLUDE_DIRS "."
  REQUIRES waveshare__esp32_s3_touch_amoled_1_8 waveshare__qmi8658 waveshare__pcf85063a
           esp_driver_gpio esp_driver_i2c esp_timer)
