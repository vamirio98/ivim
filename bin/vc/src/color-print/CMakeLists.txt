cmake_minimum_required(VERSION 3.16)
project(color_print VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)

# 独立构建默认包含程序和测试；通过 add_subdirectory 嵌入时默认仅构建库。
set(COLOR_PRINT_STANDALONE OFF)
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
  set(COLOR_PRINT_STANDALONE ON)
endif()
option(COLOR_PRINT_BUILD_CLI "Build the pipe-driven command line program" ${COLOR_PRINT_STANDALONE})
option(COLOR_PRINT_BUILD_TESTS "Build tests" ${COLOR_PRINT_STANDALONE})

# 使用固定位置的子模块，并检查锁定版本；配置阶段不自动下载或更新依赖。
set(FMT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../lib/fmt")
if(NOT EXISTS "${FMT_DIR}/include/fmt/base.h")
  message(FATAL_ERROR "Missing fmt submodule. Run git submodule update --init from the repository root.")
endif()
file(STRINGS "${FMT_DIR}/include/fmt/base.h" FMT_VERSION_LINE REGEX "^#define FMT_VERSION ")
if(NOT FMT_VERSION_LINE STREQUAL "#define FMT_VERSION 120200")
  message(FATAL_ERROR "color-print requires fmt 12.2.0; do not update the dependency.")
endif()
if(NOT TARGET fmt::fmt)
  add_subdirectory("${FMT_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/fmt" EXCLUDE_FROM_ALL)
endif()

# main.cpp 仅属于命令行目标，库本身始终不包含入口函数。
add_library(color_print color_print.cpp)
add_library(color_print::color_print ALIAS color_print)
target_compile_features(color_print PUBLIC cxx_std_17)
target_include_directories(color_print PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(color_print PUBLIC fmt::fmt)
set_target_properties(color_print PROPERTIES CXX_EXTENSIONS OFF)

if(COLOR_PRINT_BUILD_CLI)
  add_executable(color_print_cli main.cpp)
  set_target_properties(color_print_cli PROPERTIES OUTPUT_NAME color-print)
  target_link_libraries(color_print_cli PRIVATE color_print::color_print)
endif()

if(COLOR_PRINT_BUILD_TESTS)
  enable_testing()
  add_executable(color_print_tests tests.cpp)
  target_link_libraries(color_print_tests PRIVATE color_print::color_print)
  add_test(NAME color_print_tests COMMAND color_print_tests)
  if(COLOR_PRINT_BUILD_CLI)
    add_test(NAME color_print_cli_tests COMMAND "${CMAKE_COMMAND}"
      "-DCLI=$<TARGET_FILE:color_print_cli>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/cli_tests.cmake")
  endif()
endif()
