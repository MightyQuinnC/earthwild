cmake_minimum_required(VERSION 3.22)
set(PROJECT_VER "0.1.17")
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/board" "${CMAKE_CURRENT_SOURCE_DIR}/voice" "${CMAKE_CURRENT_SOURCE_DIR}/nearby")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(hearthwild)

