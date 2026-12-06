cmake_minimum_required(VERSION 3.22)

# Universal binary for macOS (Apple Silicon + Intel). Must be set before project().
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

# Static MSVC runtime so the Windows VST3 has no VC++ redistributable dependency.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(Warmline VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.15
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(JUCE)

set(WARMLINE_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND WARMLINE_FORMATS AU)
endif()

juce_add_plugin(Warmline
    PRODUCT_NAME                 "Warmline"
    COMPANY_NAME                 "Meskill Audio"
    BUNDLE_ID                    com.meskillaudio.warmline
    PLUGIN_MANUFACTURER_CODE     Mskl
    PLUGIN_CODE                  Wrml
    FORMATS                      ${WARMLINE_FORMATS}
    IS_SYNTH                     TRUE
    NEEDS_MIDI_INPUT             TRUE
    NEEDS_MIDI_OUTPUT            FALSE
    IS_MIDI_EFFECT               FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS  FALSE
    COPY_PLUGIN_AFTER_BUILD      FALSE
    VST3_CATEGORIES              Instrument Synth
    AU_MAIN_TYPE                 kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE
)

target_sources(Warmline PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Parameters.cpp
    Source/Presets.cpp
)

target_include_directories(Warmline PRIVATE Source)

target_compile_definitions(Warmline PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Warmline
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Optional offline render test:  cmake -DWARMLINE_BUILD_TESTS=ON ...
option(WARMLINE_BUILD_TESTS "Build the offline render smoke test" OFF)
if(WARMLINE_BUILD_TESTS)
    juce_add_console_app(WarmlineRenderTest PRODUCT_NAME "WarmlineRenderTest")
    target_sources(WarmlineRenderTest PRIVATE
        Tests/RenderTest.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Parameters.cpp
        Source/Presets.cpp)
    target_include_directories(WarmlineRenderTest PRIVATE Source)
    target_compile_definitions(WarmlineRenderTest PRIVATE
        JucePlugin_Name="Warmline" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(WarmlineRenderTest PRIVATE
        juce::juce_audio_utils juce::juce_dsp
        juce::juce_recommended_config_flags)
endif()
