cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
project(Konfekte VERSION 0.1.3 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE" CACHE PATH "JUCE 9 source folder")
if(EXISTS "${JUCE_DIR}/CMakeLists.txt")
  add_subdirectory("${JUCE_DIR}" JUCE EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.7 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
  enable_language(OBJCXX)
  set(FORMATS AU VST3 Standalone)
else()
  set(FORMATS VST3 Standalone)
endif()

set(CURL_DEF JUCE_USE_CURL=0)

# Where new versions are published, as "owner/name" on GitHub. Empty: no update notice, and nothing touches the network.
set(KONFEKTE_UPDATE_REPO "graavis/konfekte")

# The maker that DAWs list Konfekte under. The installer and the tests read it from here; README.md and installer/notes.md mention it too.
set(KONFEKTE_MAKER "internetadraugi")

juce_add_plugin(Konfekte
  COMPANY_NAME "${KONFEKTE_MAKER}" BUNDLE_ID "lv.konfekte.drums"
  PLUGIN_MANUFACTURER_CODE Knfk PLUGIN_CODE Kon1
  FORMATS ${FORMATS} PRODUCT_NAME "Konfekte"
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE NEEDS_CURL FALSE
  VST3_CATEGORIES Instrument Drum AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(KonfekteData SOURCES assets/factory.zip assets/grooves.bin assets/back.svg assets/front.svg
  assets/Fredoka-Medium.ttf assets/Fredoka-Bold.ttf)

set(SRC Source/Library.cpp Source/Engine.cpp Source/Processor.cpp Source/Chaos.cpp Source/Editor.cpp)
target_sources(Konfekte PRIVATE ${SRC})
set(DEFS JUCE_WEB_BROWSER=0 ${CURL_DEF} JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_REPORT_APP_USAGE=0)
target_compile_definitions(Konfekte PUBLIC ${DEFS} PRIVATE KONFEKTE_UPDATE_REPO="${KONFEKTE_UPDATE_REPO}")
set(LIBS KonfekteData juce::juce_audio_utils juce::juce_dsp)
target_link_libraries(Konfekte PRIVATE ${LIBS} PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
if(MSVC)
  target_compile_options(Konfekte PUBLIC /utf-8)
endif()

if(UNIX AND NOT APPLE)
  # the C++ library goes inside and only the VST3 functions are visible, so Konfekte runs on many systems and can't clash with the DAW
  file(WRITE "${CMAKE_BINARY_DIR}/exports" "{ global: ModuleEntry; ModuleExit; GetPluginFactory; local: *; };\n")
  target_link_options(Konfekte_VST3 PRIVATE -static-libstdc++ -static-libgcc "-Wl,--version-script=${CMAKE_BINARY_DIR}/exports" -Wl,-z,defs -Wl,--as-needed)
endif()

option(KONFEKTE_TESTS "Build the test program" OFF)
if(KONFEKTE_TESTS)
  target_compile_definitions(Konfekte PUBLIC JUCE_MODAL_LOOPS_PERMITTED=1)
  add_executable(KonfekteTest tests/test.cpp)
  target_link_libraries(KonfekteTest PRIVATE Konfekte)
  target_include_directories(KonfekteTest PRIVATE $<TARGET_PROPERTY:Konfekte,INCLUDE_DIRECTORIES>)
  target_compile_definitions(KonfekteTest PRIVATE $<TARGET_PROPERTY:Konfekte,COMPILE_DEFINITIONS>)
  if(NOT MSVC)
    target_compile_options(KonfekteTest PRIVATE -Wno-everything)
  endif()
  # the update notice, against a fake server on this computer
  juce_add_console_app(KonfekteUpdates PRODUCT_NAME "KonfekteUpdates" NEEDS_CURL TRUE)
  target_sources(KonfekteUpdates PRIVATE tests/updates.cpp)
  target_compile_definitions(KonfekteUpdates PRIVATE JUCE_WEB_BROWSER=0)
  target_link_libraries(KonfekteUpdates PRIVATE juce::juce_events juce::juce_recommended_config_flags)

  # loads the installed plugin like a music app does
  juce_add_console_app(KonfekteHost PRODUCT_NAME "KonfekteHost")
  target_sources(KonfekteHost PRIVATE tests/host.cpp)
  target_compile_definitions(KonfekteHost PRIVATE KONFEKTE_MAKER="${KONFEKTE_MAKER}" JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_AU=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
  target_link_libraries(KonfekteHost PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags $<$<PLATFORM_ID:Linux>:dl>)
endif()
