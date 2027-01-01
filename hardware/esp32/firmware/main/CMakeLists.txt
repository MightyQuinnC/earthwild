# Native watch artwork is kept on SD; host/browser builds retain embedded art.
if(HEARTHWILD_USB_DIAGNOSTICS)
 set(hw_diagnostic_sources "../runtime/usb_diagnostics.cpp")
 set(hw_diagnostic_requirements esp_driver_usb_serial_jtag)
endif()
if(HEARTHWILD_SD_GRAPHICS)
  file(GLOB hw_graphic_inputs "${CMAKE_CURRENT_SOURCE_DIR}/../ui/generated/*" "${CMAKE_CURRENT_SOURCE_DIR}/../ui/generated/mounted-pixels/*")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${hw_graphic_inputs} "${CMAKE_CURRENT_SOURCE_DIR}/../tools/build_graphics_store.py")
  set(hw_sd_assets "${CMAKE_BINARY_DIR}/sd-assets")
  execute_process(COMMAND "${PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/../tools/build_graphics_store.py" --output "${hw_sd_assets}" COMMAND_ERROR_IS_FATAL ANY)
  set(hw_graphics_cpp "${hw_sd_assets}/sd-generated/assets.cpp" "${hw_sd_assets}/sd-generated/mood-assets.cpp" "${hw_sd_assets}/sd-generated/player-assets.cpp" "${hw_sd_assets}/sd-generated/nythera-assets.cpp" "${hw_sd_assets}/sd-generated/town-assets.cpp" "${hw_sd_assets}/sd-generated/mounted-assets.cpp")
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../ui/generated/chapter-two-manifest.json")
    list(APPEND hw_graphics_cpp "${hw_sd_assets}/sd-generated/chapter-two-assets.cpp")
  endif()
  set(hw_sd_sources "../runtime/graphics_store.cpp" "../runtime/graphics_device.cpp" "../runtime/graphics_bootstrap.cpp")
else()
  set(hw_graphics_cpp "../ui/generated/assets.cpp" "../ui/generated/mood-assets.cpp" "../ui/generated/player-assets.cpp" "../ui/generated/nythera-assets.cpp" "../ui/generated/town-assets.cpp")
endif()
idf_component_register(
  SRCS "app_main.cpp" "../core/hearthwild.cpp" "../core/chapter_two.cpp" "../core/family_archive.cpp" "../runtime/save_journal.cpp" "../runtime/factory_reset.cpp"
       "../runtime/nvs_store.cpp" "../runtime/archive_blobs.cpp" "../runtime/nvs_archive.cpp" "../runtime/archive_transaction.cpp"
       "../runtime/platform_clock.cpp" "../runtime/platform_store.cpp" "../runtime/nvs_platform.cpp" "../runtime/paired_sidecar.cpp" "../runtime/player_settings.cpp"
       "../runtime/step_detector.cpp" "../runtime/network.cpp" "../runtime/audio.cpp" "../runtime/power_mode.cpp" "../runtime/away_trail.cpp"
       "../ui/hearthwild_ui.cpp" ${hw_graphics_cpp} ${hw_sd_sources} ${hw_diagnostic_sources}
  INCLUDE_DIRS "." "../core" "../runtime" "../ui" "../ui/generated" "${hw_sd_assets}"
  REQUIRES board voice nearby nvs_flash esp_partition esp_timer app_update esp_wifi esp_netif esp_event
           esp_pm esp_http_client esp_https_ota mbedtls json esp_codec_dev lvgl
  PRIV_REQUIRES spi_flash bootloader_support fatfs ${hw_diagnostic_requirements}
  EMBED_TXTFILES "../runtime/release-public.pem")
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
if(HEARTHWILD_USB_DIAGNOSTICS)
 target_compile_definitions(${COMPONENT_LIB} PRIVATE HW_USB_DIAGNOSTICS=1)
endif()

# Keep native task-stack costs reviewable; host tests have much larger stacks.
target_compile_options(${COMPONENT_LIB} PRIVATE -fstack-usage)

if(HEARTHWILD_SD_GRAPHICS)
 target_compile_definitions(${COMPONENT_LIB} PRIVATE HW_SD_GRAPHICS=1)
endif()

if(HEARTHWILD_WATCH_206 AND NOT HEARTHWILD_SD_GRAPHICS)
 execute_process(COMMAND "${PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/../tools/build_compact_home.py" "${CMAKE_BINARY_DIR}/compact-home.inc" COMMAND_ERROR_IS_FATAL ANY)
 set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/../tools/build_compact_home.py" "${CMAKE_CURRENT_SOURCE_DIR}/../ui/generated/home-room.inc")
 target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_BINARY_DIR}")
 target_compile_definitions(${COMPONENT_LIB} PRIVATE HW_COMPACT_HOME=1)
endif()
