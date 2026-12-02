cmake_minimum_required(VERSION 3.22)
project(WarpsPlugin VERSION 0.3.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
  # Native Apple silicon by default; uncomment for a universal binary.
  # set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
endif()

option(WARPS_BUILD_PLUGIN "Build the AU/VST3 plugin (needs JUCE)" ON)
option(WARPS_BUILD_CHECK  "Build WarpsCheck, the host-less test of the plugin layer and panel (needs JUCE)" OFF)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.6
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# The panel's fonts (built into the plugin so it looks and measures the same on every Mac and in the check).
juce_add_binary_data(CwFonts
  HEADER_NAME AnmFontData.h
  NAMESPACE   AnmFontData
  SOURCES
    fonts/SpaceGrotesk-Regular.ttf
    fonts/SpaceGrotesk-Medium.ttf
    fonts/Marcellus-Regular.ttf)

# --- DSP core: vendored Warps/stmlib code + our JUCE-free wrapper, built with plain flags ---
add_library(warps_core STATIC
  src/WarpsEngine.cpp
  third_party/warps/dsp/filter_bank.cc
  third_party/warps/dsp/modulator.cc
  third_party/warps/dsp/oscillator.cc
  third_party/warps/dsp/vocoder.cc
  third_party/warps/resources.cc
  third_party/stmlib/utils/random.cc
  third_party/stmlib/dsp/units.cc)
target_include_directories(warps_core PUBLIC src third_party)
target_compile_definitions(warps_core PRIVATE TEST=1)
set_target_properties(warps_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
# Some upstream headers rely on <cstdio>/<cstdlib>/<cmath> being pulled in transitively.
if(MSVC)
  target_compile_options(warps_core PRIVATE /FIcstdio /FIcstdlib /FIcmath)
else()
  target_compile_options(warps_core PRIVATE "SHELL:-include cstdio" "SHELL:-include cstdlib" "SHELL:-include cmath" -Wno-unused-local-typedef)
endif()

# --- Headless test of the DSP wrapper:  cmake --build build --target engine_test && build/engine_test ---
add_executable(engine_test EXCLUDE_FROM_ALL src/engine_test.cpp)
target_link_libraries(engine_test PRIVATE warps_core)

# --- Pitch Snap test (function, the oscillator's pitch, all carriers; JUCE-free):
#     cmake --build build --target pitch_snap_test && build/pitch_snap_test ---
add_executable(pitch_snap_test EXCLUDE_FROM_ALL src/pitch_snap_test.cpp)
target_link_libraries(pitch_snap_test PRIVATE warps_core)

if(WARPS_BUILD_PLUGIN)
# Plugin formats: AU + VST3 (+ Standalone for quick testing).
set(FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND FORMATS AU)
endif()

juce_add_plugin(Warps
  COMPANY_NAME "particledots"
  PLUGIN_MANUFACTURER_CODE Ptdt
  PLUGIN_CODE Warp
  FORMATS ${FORMATS}
  PRODUCT_NAME "CrossWeave"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  AU_MAIN_TYPE kAudioUnitType_MusicEffect   # lets Logic route MIDI to it as a "MIDI-controlled effect"
  COPY_PLUGIN_AFTER_BUILD TRUE)

# --- The plugin ---
target_sources(Warps PRIVATE src/PluginProcessor.cpp src/PluginEditor.cpp src/Controls.cpp)
target_compile_definitions(Warps PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Warps PRIVATE
  warps_core
  CwFonts
  juce::juce_audio_utils
  juce::juce_recommended_config_flags
  juce::juce_recommended_warning_flags)

# --- Processor-level test (the real parameters -> engine wiring, MIDI, state; no host or window):  build/plugin_test ---
add_executable(plugin_test EXCLUDE_FROM_ALL src/plugin_test.cpp)
target_compile_definitions(plugin_test PRIVATE JucePlugin_Name="CrossWeave" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(plugin_test PRIVATE Warps juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()

# --- WarpsCheck: the plugin layer and the panel without a host (controls, saved projects, the panel and its pictures,
#     drawing cost). Not part of the plugin; the build workflow runs it on every push. ---
if(WARPS_BUILD_CHECK)
juce_add_console_app(WarpsCheck PRODUCT_NAME "WarpsCheck")
set_target_properties(WarpsCheck PROPERTIES EXCLUDE_FROM_ALL TRUE)
target_sources(WarpsCheck PRIVATE
  check/Check.cpp
  src/PluginProcessor.cpp
  src/PluginEditor.cpp
  src/Controls.cpp)
target_include_directories(WarpsCheck PRIVATE src check)
target_compile_definitions(WarpsCheck PRIVATE
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_MODAL_LOOPS_PERMITTED=0
  WARPS_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/check/golden"
  JucePlugin_Name="CrossWeave")
target_link_libraries(WarpsCheck
  PRIVATE
    warps_core
    CwFonts
    juce::juce_audio_processors
    juce::juce_gui_basics
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
endif()
