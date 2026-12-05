cmake_minimum_required(VERSION 3.22)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # static CRT: no VC++ redistributable needed
project(HottieFruttie VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(HF_BUILD_TESTS "Build the JUCE-free engine self-test" ON)

# ---- JUCE (AGPLv3 / commercial). Pinned tag; see THIRD_PARTY_LICENSES.txt
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                          GIT_TAG 8.0.4 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

set(ENGINE_SOURCES
    Source/Engine/WaveTables.cpp Source/Engine/Voice.cpp Source/Engine/Effects.cpp
    Source/Engine/Synth.cpp Source/Engine/Generator.cpp Source/Engine/SampleData.cpp)

juce_add_plugin(HottieFruttie
    COMPANY_NAME "U2U"
    PLUGIN_MANUFACTURER_CODE U2Uu
    PLUGIN_CODE HtFr
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    PRODUCT_NAME "Hottie Fruttie by U2U"
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(HottieFruttie PRIVATE
    ${ENGINE_SOURCES}
    Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/PresetManager.cpp)

target_compile_definitions(HottieFruttie PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(HottieFruttie PRIVATE
    juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

if(HF_BUILD_TESTS)
    enable_testing()
    add_executable(engine_test Tests/engine_test.cpp ${ENGINE_SOURCES})
    add_test(NAME engine_test COMMAND engine_test)
endif()
