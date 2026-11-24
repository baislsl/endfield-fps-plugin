cmake_minimum_required(VERSION 3.25)
project(Endfield120FPS LANGUAGES C CXX ASM)

if(NOT CMAKE_CXX_COMPILER_TARGET STREQUAL "arm64-apple-ios15.0-macabi")
  message(FATAL_ERROR "Configure with --toolchain cmake/MacCatalyst.cmake")
endif()

include(FetchContent)
find_package(Git REQUIRED)

# Dobby declares compatibility with CMake 3.5. Retain that policy baseline
# when configuring this dependency with CMake 4.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(DOBBY_DEBUG OFF CACHE BOOL "")
set(DOBBY_BUILD_EXAMPLE OFF CACHE BOOL "")
set(DOBBY_BUILD_TEST OFF CACHE BOOL "")
FetchContent_Declare(dobby
  GIT_REPOSITORY https://github.com/jmpews/Dobby.git
  GIT_TAG 5dfc8546954ce3b3198132ab13fddb89ee92cdd7
  PATCH_COMMAND "${GIT_EXECUTABLE}" apply
                "${CMAKE_CURRENT_SOURCE_DIR}/cmake/dobby-maccatalyst.patch"
)
FetchContent_MakeAvailable(dobby)

add_library(Endfield120FPS SHARED src/Endfield120FPS.cpp)
target_compile_features(Endfield120FPS PRIVATE cxx_std_17)
target_compile_options(Endfield120FPS PRIVATE -Wall -Wextra -Werror)
target_link_libraries(Endfield120FPS PRIVATE dobby_static objc)
target_link_options(Endfield120FPS PRIVATE "LINKER:-exported_symbols_list,/dev/null")
set_target_properties(Endfield120FPS PROPERTIES
  PREFIX ""
  CXX_VISIBILITY_PRESET hidden
  INSTALL_NAME_DIR "@rpath"
  BUILD_WITH_INSTALL_NAME_DIR TRUE
)
