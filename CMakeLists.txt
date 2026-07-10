cmake_minimum_required(VERSION 3.22)

project(Chooner VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment version")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        2cdfca8feb300fb424002ba2c2751569e5bacb64 # 8.0.14
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Chooner
    COMPANY_NAME                "Chooner"
    BUNDLE_ID                   "com.chooner.Chooner"
    PLUGIN_MANUFACTURER_CODE    Chnr
    PLUGIN_CODE                 Chn1
    FORMATS                     AU VST3
    PRODUCT_NAME                "Chooner"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES             Fx Tools
    AU_MAIN_TYPE                kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD     TRUE
)

juce_generate_juce_header(Chooner)

target_sources(Chooner PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/PitchDetector.cpp
    Source/ToneEngine.cpp
    Source/NoteAnnouncer.cpp
)

if (APPLE)
    target_sources(Chooner PRIVATE Source/PlatformAnnouncer_mac.mm)
else()
    target_sources(Chooner PRIVATE Source/PlatformAnnouncer_other.cpp)
endif()

target_compile_definitions(Chooner PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Chooner PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_audio_processors
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
