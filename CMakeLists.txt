cmake_minimum_required(VERSION 3.22)

project(EQPlugin VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Default is the submodule. Point this at a DSPlib checkout to try uncommitted library changes.
set(DSPLIB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/external/DSPlib" CACHE PATH "DSPlib source")

add_subdirectory(external/JUCE)
add_subdirectory(external/clap-juce-extensions EXCLUDE_FROM_ALL)
add_subdirectory(${DSPLIB_ROOT} "${CMAKE_BINARY_DIR}/DSPlib-build")

juce_add_plugin(EQPlugin
    COMPANY_NAME "DSPStuff"
    PLUGIN_MANUFACTURER_CODE Dsps
    PLUGIN_CODE Eq01
    FORMATS Standalone
    PRODUCT_NAME "EQ"
    NEEDS_CURL FALSE
    NEEDS_WEB_BROWSER FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE)

target_sources(EQPlugin
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp
        src/BandRowComponent.cpp
        src/EQPlotComponent.cpp)

target_compile_definitions(EQPlugin
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0)

target_link_libraries(EQPlugin
    PRIVATE
        DSP::DSPlib
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

clap_juce_extensions_plugin(
    TARGET EQPlugin
    CLAP_ID "com.aaronstrachardt.eq"
    CLAP_FEATURES audio-effect equalizer)
