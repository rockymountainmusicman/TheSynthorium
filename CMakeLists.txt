cmake_minimum_required(VERSION 3.22)

project(TheSynthorium VERSION 0.9.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.12
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(TheSynthorium
    COMPANY_NAME "Umberfield Audio"
    PLUGIN_MANUFACTURER_CODE Ufau
    PLUGIN_CODE Synt
    FORMATS VST3 Standalone AU
    PLUGIN_NAME "The Synthorium"
    DESCRIPTION "Classic synthesizers without samples"
    PRODUCT_NAME "The Synthorium"
    BUNDLE_ID com.umberfieldaudio.thesynthorium
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/icon.png")

target_sources(TheSynthorium PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/SongView.cpp
    Source/SongView.h
    Source/Song.h
    Source/score/Engraver.cpp
    Source/score/ScoreView.cpp
    Source/score/ScoreView.h
    Source/score/Sheet.h
    Source/score/Transcriber.h
    Source/score/MusicXml.h
    Source/score/SongScore.h
    Source/score/Glyphs.h
    Source/dsp/RhythmBox.h
    Source/UserPresets.h
    Source/Fonts.h
    Source/Emblem.h
    Source/AnalogPresets.inc
    Source/dsp/Output.h
    Source/SolsticeBars.h
    Source/dsp/Analog.h
    Source/dsp/Duo.h
    Source/dsp/Voices.h
    Source/dsp/Sky.h)

target_compile_definitions(TheSynthorium PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

# ASIO drivers in the Windows standalone app. JUCE has shipped the ASIO headers since 8.0.11, so no SDK folder is needed here.
if(WIN32)
    target_compile_definitions(TheSynthorium PUBLIC JUCE_ASIO=1)
endif()

# the standalone program's own window: maximize button, and a corner grip that stops at the edges of the screen
target_sources(TheSynthorium_Standalone PRIVATE Source/StandaloneApp.cpp)
target_compile_definitions(TheSynthorium_Standalone PRIVATE JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1)

target_link_libraries(TheSynthorium
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# JUCE-free engine test (no framework needed)
enable_testing()
add_executable(SynthoriumDspTest tests/DspTest.cpp)
target_include_directories(SynthoriumDspTest PRIVATE Source/dsp)
add_test(NAME SynthoriumDspTest COMMAND SynthoriumDspTest)
add_executable(SynthoriumAnalogTest tests/AnalogTest.cpp)
target_include_directories(SynthoriumAnalogTest PRIVATE Source/dsp)
add_test(NAME SynthoriumAnalogTest COMMAND SynthoriumAnalogTest)
add_executable(SynthoriumDuoTest tests/DuoTest.cpp)
target_include_directories(SynthoriumDuoTest PRIVATE Source/dsp)
add_test(NAME SynthoriumDuoTest COMMAND SynthoriumDuoTest)

# ---- the panel to PNG, the listening clip, and the plugin's own checks ----
#   cmake --build build --target PluginTest, then run it with a folder to draw into (on Linux without a screen: xvfb-run)
juce_add_console_app(PluginTest PRODUCT_NAME "PluginTest")
set_target_properties(PluginTest PROPERTIES EXCLUDE_FROM_ALL TRUE)
target_sources(PluginTest PRIVATE tests/PluginTest.cpp tests/MidiTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/SongView.cpp Source/score/Engraver.cpp Source/score/ScoreView.cpp)
target_include_directories(PluginTest PRIVATE Source)
target_compile_definitions(PluginTest PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(PluginTest PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
