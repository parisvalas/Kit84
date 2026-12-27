cmake_minimum_required(VERSION 3.22)
project(Kit84 VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
endif()
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Use a local JUCE checkout with -DJUCE_DIR=/path/to/JUCE, otherwise fetch it
if(DEFINED JUCE_DIR)
  add_subdirectory(${JUCE_DIR} JUCE EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

set(FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND FORMATS AU)
endif()

option(KIT84_COPY_AFTER_BUILD "Install plugin into the user plugin folders after building" OFF)

juce_add_plugin(Kit84
  ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/installer/brand/icon.png"
  COMPANY_NAME "Paris Valas Audio"
  BUNDLE_ID "com.parisvalas.kit84"
  PLUGIN_MANUFACTURER_CODE Pvls
  PLUGIN_CODE K84d
  DESCRIPTION "Analog + digital drum machine"
  FORMATS ${FORMATS}
  PRODUCT_NAME "Kit84"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Drum
  COPY_PLUGIN_AFTER_BUILD ${KIT84_COPY_AFTER_BUILD})


target_sources(Kit84 PRIVATE Source/PluginProcessor.cpp)
target_include_directories(Kit84 PRIVATE Source Source/dsp)
target_compile_definitions(Kit84 PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Kit84
  PRIVATE juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
