cmake_minimum_required(VERSION 3.20)
project(YCL VERSION 1.0.0 LANGUAGES CXX)

# ---- Policies ----
cmake_policy(SET CMP0077 NEW)  # option() honors normal variables
cmake_policy(SET CMP0091 NEW)  # generator expressions in target_compile_definitions

# ---- C++ Standard ----
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---- Platform: Windows only ----
if(NOT WIN32)
    message(FATAL_ERROR "YCL supports Windows only")
endif()

# ---- VST3 SDK ----
# Expected at ../vst3sdk or set VST3_SDK_PATH env var / CMake var
find_path(VST3_SDK_ROOT
    NAMES pluginterfaces/vst/ivstplugindistribution.h
    PATHS
        ${CMAKE_SOURCE_DIR}/../vst3sdk
        $ENV{VST3_SDK_PATH}
        "C:/VST3_SDK"
    DOC "Path to VST3 SDK root"
)
if(NOT VST3_SDK_ROOT)
    message(FATAL_ERROR "VST3 SDK not found. Set VST3_SDK_PATH or place SDK at ../vst3sdk")
endif()
message(STATUS "VST3 SDK: ${VST3_SDK_ROOT}")

# ---- VSTGUI (git submodule) ----
set(VSTGUI_ROOT ${CMAKE_SOURCE_DIR}/vstgui)
if(NOT EXISTS ${VSTGUI_ROOT}/CMakeLists.txt)
    message(WARNING "VSTGUI not found at ${VSTGUI_ROOT}. Run: git submodule update --init --recursive")
endif()

# ---- Output directories ----
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# ---- Build types ----
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# ---- Compiler flags ----
if(MSVC)
    target_compile_options(ycl_core PRIVATE
        /W4 /WX- /permissive- /Zc:__cplusplus /Zc:inline /Zc:throwingNew
        /MP /EHsc /GR /D_SCL_SECURE_NO_WARNINGS /D_CRT_SECURE_NO_WARNINGS
    )
else()
    target_compile_options(ycl_core PRIVATE
        -Wall -Wextra -Wpedantic -Werror -Wno-unused-parameter
    )
endif()

# ---- Common includes ----
include_directories(
    ${VST3_SDK_ROOT}/pluginterfaces
    ${VST3_SDK_ROOT}/public.sdk/source
    ${CMAKE_SOURCE_DIR}/source
)

# ---- Add VSTGUI as subdirectory ----
if(EXISTS ${VSTGUI_ROOT}/CMakeLists.txt)
    add_subdirectory(${VSTGUI_ROOT} ${CMAKE_BINARY_DIR}/vstgui)
    set(HAVE_VSTGUI 1)
else()
    message(FATAL_ERROR "VSTGUI not found. Initialize submodule: git submodule update --init --recursive")
endif()

# ---- YCL Core Library ----
add_library(ycl_core STATIC
    source/dsp/Gate.cpp
    source/dsp/Compressor.cpp
    source/dsp/EQ.cpp
    source/dsp/Delay.cpp
    source/dsp/Reverb.cpp
    source/dsp/AutoMixAI.cpp
    source/dsp/Meters.cpp
    source/YCLProcessor.cpp
    source/YCLController.cpp
    source/YCLUIDescription.cpp
    source/YCLFactory.cpp
    source/YCLVersion.cpp
    source/ui/YCLView.cpp
    source/ui/Knob.cpp
    source/ui/MeterView.cpp
    source/ui/PresetManager.cpp
)

target_include_directories(ycl_core PRIVATE
    ${CMAKE_SOURCE_DIR}/source
    ${CMAKE_SOURCE_DIR}/source/dsp
    ${CMAKE_SOURCE_DIR}/source/ui
)

target_link_libraries(ycl_core PRIVATE
    vstgui
    ${VST3_SDK_ROOT}/public.sdk/source/vst/vst3sdk.lib  # linked via VST3 plugin target
)

# ---- VST3 Plugin Target ----
vst3_add_plugin(YCL
    SOURCES
        source/YCLProcessor.cpp
        source/YCLController.cpp
        source/YCLUIDescription.cpp
        source/YCLFactory.cpp
        source/YCLVersion.cpp
        source/ui/YCLView.cpp
        source/ui/Knob.cpp
        source/ui/MeterView.cpp
        source/ui/PresetManager.cpp
    HEADERS
        source/YCLProcessor.h
        source/YCLController.h
        source/YCLUIDescription.h
        source/YCLFactory.h
        source/YCLVersion.h
        source/ui/YCLView.h
        source/ui/Knob.h
        source/ui/MeterView.h
        source/ui/PresetManager.h
    RESOURCES
        resources/YCL.uidesc
        resources/presets
        resources/images
        resources/fonts
    LIBRARIES
        ycl_core
        vstgui
    PLUGIN_NAME "YCL"
    VENDOR "YCL Audio"
    URL "https://ycl-audio.example.com"
    EMAIL "support@ycl-audio.example.com"
    CATEGORY "Fx|Dynamics|EQ|Delay|Reverb"
    VERSION ${PROJECT_VERSION}
    UID "com.yclaudio.ycl"
    PROCESSOR_CLASS "YCLProcessor"
    CONTROLLER_CLASS "YCLController"
)

# ---- Install (optional) ----
install(TARGETS YCL
    BUNDLE DESTINATION "VST3"
)

# ---- Helper target: copy to FL Studio VST3 folder ----
add_custom_target(copy_to_flstudio
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/YCL.vst3
        $ENV{LOCALAPPDATA}/Programs/Common/VST3/YCL.vst3
    COMMENT "Copying YCL.vst3 to FL Studio VST3 folder"
    DEPENDS YCL
)