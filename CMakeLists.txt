cmake_minimum_required(VERSION 3.22)
cmake_policy(SET CMP0091 NEW)

# Même réglages de base que Surge XT (bibliothèque C statique sous Windows, C++17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE "Release" CACHE STRING "" FORCE)
endif()

project(MS2 VERSION 1.0.0 LANGUAGES C CXX ASM)

set(MS2_BUILD 0 CACHE STRING "Numéro de build")

# ----------------------------------------------------------------------------
# Moteur : Surge XT 1.3.4 (GPL-3.0), en sous-module dans libs/surge
# ----------------------------------------------------------------------------
set(MS2_SURGE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/libs/surge" CACHE PATH "Sources de Surge XT")
set(MS2_SURGE_PATCH "${CMAKE_CURRENT_SOURCE_DIR}/surge-patch/ms2-surge.patch")

if(NOT EXISTS "${MS2_SURGE_DIR}/libs/tuning-library/README.md")
  message(FATAL_ERROR "Sous-modules absents : lance  git submodule update --init --recursive")
endif()

# Petit correctif de Surge : ajoute l'oscillateur MS2 (type, noms, types de réglages). Appliqué une seule fois.
find_package(Git REQUIRED)
execute_process(COMMAND "${GIT_EXECUTABLE}" apply --reverse --check "${MS2_SURGE_PATCH}"
                WORKING_DIRECTORY "${MS2_SURGE_DIR}" RESULT_VARIABLE MS2_PATCH_PRESENT OUTPUT_QUIET ERROR_QUIET)
if(NOT MS2_PATCH_PRESENT EQUAL 0)
  execute_process(COMMAND "${GIT_EXECUTABLE}" apply --whitespace=nowarn "${MS2_SURGE_PATCH}"
                  WORKING_DIRECTORY "${MS2_SURGE_DIR}" RESULT_VARIABLE MS2_PATCH_RESULT)
  if(NOT MS2_PATCH_RESULT EQUAL 0)
    message(FATAL_ERROR "Impossible d'appliquer ${MS2_SURGE_PATCH}")
  endif()
  message(STATUS "Correctif MS2 appliqué à Surge")
endif()

set(SURGE_BUILD_XT OFF CACHE BOOL "" FORCE)
set(SURGE_BUILD_FX OFF CACHE BOOL "" FORCE)
set(SURGE_BUILD_TESTRUNNER OFF CACHE BOOL "" FORCE)
set(SURGE_BUILD_PYTHON_BINDINGS OFF CACHE BOOL "" FORCE)
set(SURGE_BUILD_LV2 OFF CACHE BOOL "" FORCE)
set(SURGE_COPY_TO_PRODUCTS OFF CACHE BOOL "" FORCE)
set(SURGE_SKIP_WERROR ON CACHE BOOL "" FORCE)
add_subdirectory("${MS2_SURGE_DIR}" surge EXCLUDE_FROM_ALL)

# L'oscillateur MS2 et ses tables sont compilés DANS le moteur de Surge
target_sources(surge-common PRIVATE
  ms2core/MS2Oscillator.cpp
  ms2core/MS2Tables.cpp
  ms2core/TableLab.cpp
  ms2core/WavetableData.cpp)
target_include_directories(surge-common PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/ms2core")
if(MSVC)
  target_compile_options(surge-common PRIVATE /utf-8)
endif()

# ----------------------------------------------------------------------------
# Le plugin MS2 : page cockpit + moteur Surge + séquenceur MS2
# ----------------------------------------------------------------------------
juce_add_plugin(MS2
  PRODUCT_NAME "MS2"
  COMPANY_NAME "ANKS Labs"
  BUNDLE_ID "com.ankslabs.ms2"
  PLUGIN_MANUFACTURER_CODE Anks
  PLUGIN_CODE Ms02
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  VST3_CATEGORIES Instrument Synth
  FORMATS VST3 Standalone)

target_sources(MS2 PRIVATE
  Source/MS2Processor.cpp
  Source/MS2Editor.cpp
  Source/MS2Look.cpp
  Source/MS2Presets.cpp
  Source/MS2Sequencer.cpp
  Source/MS2Legacy.cpp)


target_compile_definitions(MS2 PRIVATE
  MS2_VERSION_TEXT="v${PROJECT_VERSION} b${MS2_BUILD}"
  JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(MS2 PRIVATE
  surge-common
  surge-platform
  surge-juce
  juce::juce_graphics
  juce::juce_audio_utils
  juce::juce_audio_processors
  juce::juce_audio_plugin_client)

# Outil de vérification hors plugin (rendu des presets, captures)
juce_add_console_app(MS2Tool PRODUCT_NAME "MS2Tool")
set_target_properties(MS2Tool PROPERTIES EXCLUDE_FROM_ALL TRUE)
target_sources(MS2Tool PRIVATE
  Source/MS2Tool.cpp
  Source/MS2Processor.cpp
  Source/MS2Editor.cpp
  Source/MS2Look.cpp
  Source/MS2Presets.cpp
  Source/MS2Sequencer.cpp
  Source/MS2Legacy.cpp)
target_compile_definitions(MS2Tool PRIVATE
  MS2_VERSION_TEXT="outil"
  JucePlugin_Name="MS2"
  JucePlugin_IsSynth=1
  JucePlugin_WantsMidiInput=1
  JucePlugin_ProducesMidiOutput=0
  JucePlugin_IsMidiEffect=0
  JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(MS2Tool PRIVATE
  surge-common
  surge-platform
  surge-juce
  juce::juce_graphics
  juce::juce_audio_utils
  juce::juce_audio_processors)
if(MS2_DEBUG_TOOL)
  target_compile_options(MS2Tool PRIVATE -g -O0)
endif()

if(MSVC)
  # mêmes options que Surge XT sous Windows
  foreach(t MS2 MS2Tool)
    target_compile_options(${t} PRIVATE /utf-8 /Zc:__cplusplus /Zc:alignedNew /bigobj /MP /Zc:char8_t- /wd4244 /wd4305 /wd4267 /wd4018)
    target_compile_definitions(${t} PRIVATE _SILENCE_STDEXT_ARR_ITERS_DEPRECATION_WARNING)
  endforeach()
endif()
