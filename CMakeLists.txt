cmake_minimum_required(VERSION 3.25)
project(Endfield120FPS LANGUAGES CXX)

if(NOT CMAKE_CXX_COMPILER_TARGET STREQUAL "arm64-apple-ios15.0-macabi")
  message(FATAL_ERROR "Configure with --toolchain cmake/MacCatalyst.cmake")
endif()

add_library(Endfield120FPS SHARED src/Endfield120FPS.cpp)
target_compile_features(Endfield120FPS PRIVATE cxx_std_17)
target_compile_options(Endfield120FPS PRIVATE -Wall -Wextra -Werror)
target_link_libraries(Endfield120FPS PRIVATE objc)
target_link_options(Endfield120FPS PRIVATE "LINKER:-exported_symbols_list,/dev/null")
set_target_properties(Endfield120FPS PROPERTIES
  PREFIX ""
  CXX_VISIBILITY_PRESET hidden
  INSTALL_NAME_DIR "@rpath"
  BUILD_WITH_INSTALL_NAME_DIR TRUE
)
