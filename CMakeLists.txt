cmake_minimum_required(VERSION 3.22)

project(ENSEMBLE_X VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

# Switch ENSEMBLE_CREATOR_MODE to OFF for future Commercial Release (hides SOURCE page)
option(ENSEMBLE_CREATOR_MODE "Enable Creator SOURCE page" ON)

juce_add_plugin(ENSEMBLE_X
    COMPANY_NAME "Noise Mu6ix Studio"
    COMPANY_WEBSITE "https://noisemu6ix.studio"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Nm6x
    PLUGIN_CODE Enx1
    FORMATS VST3
    PRODUCT_NAME "ENSEMBLE X"
)

target_sources(ENSEMBLE_X PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp
)

target_compile_definitions(ENSEMBLE_X
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        ENSEMBLE_CREATOR_MODE=$<IF:$<BOOL:${ENSEMBLE_CREATOR_MODE}>,1,0>
)

target_link_libraries(ENSEMBLE_X
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_audio_processors
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
)
