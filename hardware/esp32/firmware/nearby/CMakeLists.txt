idf_component_register(SRCS "hw_nearby.cpp" "link_ble.cpp" "nearby_protocol.cpp"
  INCLUDE_DIRS "." REQUIRES bt esp_timer nvs_flash)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
if(CONFIG_HW_NEARBY_BLE AND CONFIG_BT_NIMBLE_SECURITY_ENABLE
   AND NOT CONFIG_BT_NIMBLE_ROLE_CENTRAL AND NOT CONFIG_BT_NIMBLE_ROLE_PERIPHERAL)
  message(FATAL_ERROR "Observer/broadcaster-only ESP-IDF 5.5.5 nearby builds require BT_NIMBLE_SECURITY_ENABLE=n; no pairing is used.")
endif()
