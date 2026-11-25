cmake_minimum_required(VERSION 3.25)
project(endfield-fps-plugin LANGUAGES CXX)

if(NOT CMAKE_CXX_COMPILER_TARGET STREQUAL "arm64-apple-ios15.0-macabi")
  message(FATAL_ERROR "Configure with --toolchain cmake/MacCatalyst.cmake")
endif()

add_library(endfield-fps-plugin SHARED src/endfield-fps-plugin.cpp)
target_compile_features(endfield-fps-plugin PRIVATE cxx_std_17)
target_compile_options(endfield-fps-plugin PRIVATE -Wall -Wextra -Werror)
target_link_libraries(endfield-fps-plugin PRIVATE objc)
target_link_options(endfield-fps-plugin PRIVATE "LINKER:-exported_symbols_list,/dev/null")
set_target_properties(endfield-fps-plugin PROPERTIES
  PREFIX ""
  CXX_VISIBILITY_PRESET hidden
  INSTALL_NAME_DIR "@rpath"
  BUILD_WITH_INSTALL_NAME_DIR TRUE
)
