cmake_minimum_required(VERSION 3.22)

project(AutoLevel VERSION 0.6.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: usa ruta local si se proporciona; si no, lo descarga (útil para CI).
# Local: -DJUCE_DIR=C:/SDKs/JUCE
# CI:    se usa FetchContent automáticamente.
include(FetchContent)

if(DEFINED JUCE_DIR AND NOT JUCE_DIR STREQUAL "" AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(STATUS "Usando JUCE local: ${JUCE_DIR}")
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    message(STATUS "JUCE_DIR no definido/encontrado; descargando JUCE con FetchContent...")
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_binary_data(AutoLevelAssets
    SOURCES
        ../../shared/ui/assets/faceplate.png
        ../../shared/ui/assets/knob_base.png
)

juce_add_plugin(AutoLevel
    COMPANY_NAME "Shapes"
    PLUGIN_MANUFACTURER_CODE Prtp
    PLUGIN_CODE Alvl
    FORMATS VST3
    PRODUCT_NAME "AutoLevel"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    SHOULD_COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES "Fx" "Dynamics"
)

target_sources(AutoLevel
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp
        src/dsp/LevelMeter.cpp
)

target_include_directories(AutoLevel
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(AutoLevel
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        AUTOLEVEL_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(AutoLevel
    PRIVATE
        AutoLevelAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Herramienta de preview UI (capturas PNG). No afecta el plugin ni el audio.
juce_add_console_app(AutoLevelPreview
    PRODUCT_NAME "AutoLevelPreview"
)

target_sources(AutoLevelPreview
    PRIVATE
        tools/Preview.cpp
        src/PluginProcessor.cpp
        src/PluginEditor.cpp
        src/dsp/LevelMeter.cpp
)

target_include_directories(AutoLevelPreview PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_compile_definitions(AutoLevelPreview
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_MODAL_LOOPS_PERMITTED=1
        AUTOLEVEL_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(AutoLevelPreview
    PRIVATE
        AutoLevelAssets
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_basics
        juce::juce_recommended_config_flags
)

# Prueba automatizada de bypass sobre el AutoLevelAudioProcessor real.
juce_add_console_app(AutoLevelBypassTest
    PRODUCT_NAME "AutoLevelBypassTest"
)

target_sources(AutoLevelBypassTest
    PRIVATE
        tests/bypass_test.cpp
        src/PluginProcessor.cpp
        src/PluginEditor.cpp
        src/dsp/LevelMeter.cpp
)

target_include_directories(AutoLevelBypassTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_compile_definitions(AutoLevelBypassTest
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        AUTOLEVEL_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(AutoLevelBypassTest
    PRIVATE
        AutoLevelAssets
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_basics
        juce::juce_recommended_config_flags
)
