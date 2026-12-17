idf_component_register(
  SRCS "app_main.cpp" "../core/hearthwild.cpp" "../core/family_archive.cpp" "../runtime/save_journal.cpp" "../runtime/factory_reset.cpp"
       "../runtime/nvs_store.cpp" "../runtime/archive_blobs.cpp" "../runtime/nvs_archive.cpp" "../runtime/archive_transaction.cpp"
       "../runtime/platform_clock.cpp" "../runtime/platform_store.cpp" "../runtime/nvs_platform.cpp" "../runtime/paired_sidecar.cpp" "../runtime/player_settings.cpp"
       "../runtime/step_detector.cpp" "../runtime/network.cpp" "../runtime/audio.cpp" "../runtime/power_mode.cpp" "../runtime/away_trail.cpp"
       "../ui/hearthwild_ui.cpp" "../ui/generated/assets.cpp" "../ui/generated/mood-assets.cpp" "../ui/generated/player-assets.cpp" "../ui/generated/nythera-assets.cpp"
  INCLUDE_DIRS "." "../core" "../runtime" "../ui"
  REQUIRES board voice nearby nvs_flash esp_partition esp_timer app_update esp_wifi esp_netif esp_event
           esp_pm esp_http_client esp_https_ota mbedtls json esp_codec_dev lvgl
  EMBED_TXTFILES "../runtime/release-public.pem")
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)

# Keep native task-stack costs reviewable; host tests have much larger stacks.
target_compile_options(${COMPONENT_LIB} PRIVATE -fstack-usage)
