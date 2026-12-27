cmake_minimum_required(VERSION 3.22)
project(OrdReverseX VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(JUCE_DIR_LOCAL)
  add_subdirectory(${JUCE_DIR_LOCAL} juce)
else()
  include(FetchContent)
  FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.7)
  FetchContent_MakeAvailable(juce)
endif()

juce_add_plugin(OrdReverseX
  PRODUCT_NAME "ORD REVERSE X"
  COMPANY_NAME "ORD MUSIC"
  PLUGIN_MANUFACTURER_CODE Ordm
  PLUGIN_CODE Orvx
  FORMATS VST3
  VST3_CATEGORIES Fx Delay Reverb
  NEEDS_MIDI_INPUT TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE)

set(ORD_DEFS JUCE_MODAL_LOOPS_PERMITTED=$<BOOL:${ORD_UI_SHOT}> JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
if(UNIX AND NOT APPLE) # solo para compilar de prueba en Linux
  list(APPEND ORD_DEFS JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XINPUT=0 JUCE_USE_XRENDER=0)
endif()

target_sources(OrdReverseX PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(OrdReverseX PUBLIC ${ORD_DEFS})
target_link_libraries(OrdReverseX PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_gui_basics
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

option(ORD_UI_SHOT "Herramienta de captura de la interfaz" OFF)
if(ORD_UI_SHOT)
  add_executable(ui_shot tests/ui_shot.cpp)
  target_link_libraries(ui_shot PRIVATE OrdReverseX)
  target_include_directories(ui_shot PRIVATE $<TARGET_PROPERTY:OrdReverseX,INCLUDE_DIRECTORIES>)
  target_compile_definitions(ui_shot PRIVATE $<TARGET_PROPERTY:OrdReverseX,COMPILE_DEFINITIONS>)
endif()
