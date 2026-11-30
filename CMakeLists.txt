cmake_minimum_required(VERSION 3.22)

project(VocalPureNR VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8 /W3 /O2)
endif()

include(FetchContent)

if(DEFINED JUCE_PATH AND EXISTS "${JUCE_PATH}/CMakeLists.txt")
    add_subdirectory("${JUCE_PATH}" JUCE)
else()
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.6
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(VocalPureNR
    COMPANY_NAME "Nguyen Phong Audio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE NpAu
    PLUGIN_CODE Vpnr
    FORMATS VST3 Standalone
    VST3_CATEGORIES "Fx" "Restoration"
    PRODUCT_NAME "VocalPure NR"
)

target_sources(VocalPureNR
    PRIVATE
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/dsp/VocalNoiseReducer.h
        Source/dsp/VocalNoiseReducer.cpp
        Source/ui/Localization.h
        Source/ui/StudioLookAndFeel.h
        Source/ui/SpectrumDisplay.h
        Source/ui/LevelMeters.h
        Source/ui/PluginEditor.h
        Source/ui/PluginEditor.cpp
)

target_include_directories(VocalPureNR
    PRIVATE
        Source
        Source/dsp
        Source/ui
)

target_compile_definitions(VocalPureNR
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(VocalPureNR
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)