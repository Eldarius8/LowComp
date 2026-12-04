cmake_minimum_required(VERSION 3.22)
project(LowComp VERSION 1.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(LowComp
 COMPANY_NAME "LowComp Audio" BUNDLE_ID "audio.lowcomp.plugin"
 PLUGIN_MANUFACTURER_CODE Lcau PLUGIN_CODE Lc01
 PRODUCT_NAME "LowComp" FORMATS VST3
 IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
 COPY_PLUGIN_AFTER_BUILD FALSE VST3_CATEGORIES Fx Dynamics)
target_sources(LowComp PRIVATE Source/Plugin.cpp)
target_compile_definitions(LowComp PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(LowComp PRIVATE juce::juce_audio_processors juce::juce_gui_extra PUBLIC juce::juce_recommended_config_flags)
if(MSVC)
 target_compile_options(LowComp PRIVATE /utf-8)
endif()
add_executable(LowCompTests tests/test.cpp)
enable_testing()
add_test(NAME DSP COMMAND LowCompTests)
