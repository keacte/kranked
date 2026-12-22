cmake_minimum_required(VERSION 3.22)
project(TriCircuitGT VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    # Static runtime: the plugin works on any Windows PC without installing the VC++ redistributable
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# JUCE is downloaded automatically the first time you configure (needs Git and an internet connection).
# If you already have JUCE on disk, configure with: -DJUCE_DIR=C:/path/to/JUCE
include(FetchContent)
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.12
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(TriCircuitGT
    COMPANY_NAME "Tri-Circuit"
    PRODUCT_NAME "Tri-Circuit GT"
    PLUGIN_MANUFACTURER_CODE Trci
    PLUGIN_CODE Tcgt
    FORMATS VST3 Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Distortion)

juce_add_binary_data(TriCircuitGTData SOURCES
    art/faceplate_0.jpg
    art/faceplate_1.jpg
    art/faceplate_2.jpg
    art/faceplate_3.jpg
    art/valveglow_0.jpg
    art/valveglow_1.jpg
    art/valveglow_2.jpg
    art/valveglow_3.jpg
    fonts/ArchivoNarrow.ttf)

target_sources(TriCircuitGT PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(TriCircuitGT PRIVATE Source)

target_compile_definitions(TriCircuitGT PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(TriCircuitGT
    PRIVATE
        TriCircuitGTData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
