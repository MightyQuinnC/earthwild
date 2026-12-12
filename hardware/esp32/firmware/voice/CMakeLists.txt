idf_component_register(SRCS "hw_voice.cpp" INCLUDE_DIRS "." "../runtime"
  REQUIRES espressif__esp-sr esp_timer)

if(CONFIG_HW_VOICE_ENGLISH)
  if(NOT CONFIG_SR_MN_EN_MULTINET7_QUANT)
    message(FATAL_ERROR "Earthwild English PTT requires the pinned MultiNet7 English model.")
  endif()
  idf_component_get_property(sr_dir espressif__esp-sr COMPONENT_DIR)
  idf_build_get_property(build_dir BUILD_DIR)
  set(model_bin "${build_dir}/hw_voice_model.bin")
  file(GLOB model_inputs "${sr_dir}/model/multinet_model/mn7_en/*" "${sr_dir}/model/multinet_model/fst/*")
  add_custom_command(OUTPUT "${model_bin}"
    COMMAND "${PYTHON}" "${sr_dir}/model/movemodel.py" -d1 "${SDKCONFIG}" -d2 "${sr_dir}" -d3 "${build_dir}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${build_dir}/srmodels/srmodels.bin" "${model_bin}"
    DEPENDS "${SDKCONFIG}" ${model_inputs} "${sr_dir}/model/movemodel.py" "${sr_dir}/model/pack_model.py"
    COMMENT "Packing the offline English model inside the OTA application"
    VERBATIM)
  target_add_binary_data(${COMPONENT_LIB} "${model_bin}" BINARY RENAME_TO hw_voice_model_bin)
endif()
