cmake_minimum_required(VERSION 3.22)
project(LowballerFromUlaniv VERSION 1.0.0)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(LowballerFromUlaniv
    COMPANY_NAME "givenchyshellz"
    PLUGIN_MANUFACTURER_CODE Gvnc
    PLUGIN_CODE Lwbl
    FORMATS VST3
    PRODUCT_NAME "Lowballer From Ulaniv"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx)

juce_add_binary_data(LowballerAssets SOURCES Assets/logo.png Assets/star.png)

target_sources(LowballerFromUlaniv PRIVATE
    Source/PluginProcessor.cpp Source/PluginEditor.cpp)

target_compile_definitions(LowballerFromUlaniv PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(LowballerFromUlaniv PRIVATE
    LowballerAssets
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
