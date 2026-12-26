cmake_minimum_required(VERSION 3.22)

project(FASVAKT VERSION 1.4.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Closed-source VST3 replacement lane. Existing verified AU/CLAP bytes are not rebuilt.
option(PHZ_MIT_VST3_ONLY "Build only VST3 against verified MIT VST3 SDK 3.8.0" ON)
if(PHZ_MIT_VST3_ONLY)
    include(FetchContent)
    if(DEFINED FETCHCONTENT_SOURCE_DIR_JUCE AND NOT "${FETCHCONTENT_SOURCE_DIR_JUCE}" STREQUAL "")
        message(FATAL_ERROR "MIT VST3 lane requires the exact pinned official archive, not a local override")
    endif()
    FetchContent_Declare(JUCE
        URL https://codeload.github.com/juce-framework/JUCE/tar.gz/e929d107f59a7d14d826236bbe66fcc4ee46fdc8
        URL_HASH SHA256=80de37d536220c7aefa9fc511d4a506dcf2bafc621ee7c0d7410ddd3ac7998db
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    add_compile_definitions(JUCE_ASIO=0)
    FetchContent_MakeAvailable(JUCE)
    set(PHZ_MIT_SDK_DIR "${juce_SOURCE_DIR}/modules/juce_audio_processors_headless/format_types/VST3_SDK")
    file(SHA256 "${PHZ_MIT_SDK_DIR}/LICENSE.txt" PHZ_SDK_LICENSE_SHA)
    if(NOT PHZ_SDK_LICENSE_SHA STREQUAL "d6115b263faa1cdf8c7372d70889c833dde1cec95252e7ee93e4f7d599ec96ca")
        message(FATAL_ERROR "Unexpected VST3 SDK license bytes")
    endif()
    file(READ "${PHZ_MIT_SDK_DIR}/pluginterfaces/vst/vsttypes.h" PHZ_SDK_TYPES)
    if(NOT PHZ_SDK_TYPES MATCHES "VST 3[.]8[.]0")
        message(FATAL_ERROR "Expected VST3 SDK 3.8.0")
    endif()
else()
# JUCE hämtas automatiskt vid bygget (eller från JUCE_DIR om den finns lokalt)
if(DEFINED JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory(${JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()
endif()

# FASVAKT är en ljudeffekt (fasrättning av bas mot kick). Linux: bygg även LV2
set(PHZ_EXTRA_FORMATS "")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(PHZ_EXTRA_FORMATS LV2)
endif()
# DEMO: cmake -DFASVAKT_DEMO=ON ger FASVAKT DEMO, ett eget plugin som kan ligga bredvid fullversionen
option(FASVAKT_DEMO "Bygg demoversionen" OFF)
if(FASVAKT_DEMO)
    set(PHZ_NAME "FASVAKT DEMO")
    set(PHZ_BUNDLE "com.phunkshunz.fasvaktdemo")
    set(PHZ_CODE Fsvd)
    set(PHZ_LV2 "https://phunkshunz.github.io/lv2/FasvaktDemo")
else()
    set(PHZ_NAME "FASVAKT")
    set(PHZ_BUNDLE "com.phunkshunz.fasvakt")
    set(PHZ_CODE Fsvk)
    set(PHZ_LV2 "https://phunkshunz.github.io/lv2/Fasvakt")
endif()
set(FASVAKT_FORMATS "VST3;AU;${PHZ_EXTRA_FORMATS}" CACHE STRING "Formats")
if(PHZ_MIT_VST3_ONLY)
    set(FASVAKT_FORMATS VST3)
elseif("VST3" IN_LIST FASVAKT_FORMATS)
    message(FATAL_ERROR "Legacy pre-MIT VST3 SDK builds are disabled in this migration branch")
endif()
juce_add_plugin(Fasvakt
    COMPANY_NAME "Phunkshunz Audio"
    PRODUCT_NAME "${PHZ_NAME}"
    BUNDLE_ID "${PHZ_BUNDLE}"
    PLUGIN_MANUFACTURER_CODE Phnk
    PLUGIN_CODE ${PHZ_CODE}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Tools
    AU_MAIN_TYPE kAudioUnitType_Effect
    LV2URI "${PHZ_LV2}"
    FORMATS ${FASVAKT_FORMATS})

target_sources(Fasvakt
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp)

target_compile_definitions(Fasvakt
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        FASVAKT_DEMO=$<BOOL:${FASVAKT_DEMO}>)

# Inbyggda typsnitt: IBM Plex Sans Condensed + Plex Mono (SIL Open Font License, se fonts/OFL.txt)
file(GLOB MH_FONTS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/fonts/*.ttf)
juce_add_binary_data(FasvaktData SOURCES ${MH_FONTS})
set_target_properties(FasvaktData PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_link_libraries(Fasvakt
    PRIVATE
        FasvaktData
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# Linux: inget ljudkort och inga X-tillägg behövs för en plugin
if(UNIX AND NOT APPLE AND TARGET Fasvakt)
    target_compile_definitions(Fasvakt PUBLIC JUCE_ALSA=0 JUCE_JACK=0
        JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0 JUCE_USE_XSHM=0)
endif()

# Panelbild: cmake -B build -DFASVAKT_SNAPSHOT=ON
option(FASVAKT_SNAPSHOT "Bygg verktyget som ritar panelen" OFF)
if(FASVAKT_SNAPSHOT)
    juce_add_console_app(FasvaktSnapshot PRODUCT_NAME "FasvaktSnapshot")
    target_sources(FasvaktSnapshot PRIVATE tests/gui_snapshot.cpp src/PluginProcessor.cpp src/PluginEditor.cpp)
    target_compile_definitions(FasvaktSnapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=0
        JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0 JUCE_USE_XSHM=0 JUCE_ALSA=0 JUCE_JACK=0)
    target_link_libraries(FasvaktSnapshot PRIVATE FasvaktData juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags)
endif()

if(NOT PHZ_MIT_VST3_ONLY)
set(CLAP_JUCE_EXTENSIONS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(clapjuce GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git GIT_TAG cacbc07d54a86f35c2c4430ab37cdb57b6b746da GIT_SUBMODULES_RECURSE TRUE)
FetchContent_MakeAvailable(clapjuce)
clap_juce_extensions_plugin(TARGET Fasvakt CLAP_ID "${PHZ_BUNDLE}" CLAP_FEATURES audio-effect utility stereo)
endif()
option(FASVAKT_TESTS "Build host and format diagnostics" OFF)
if(FASVAKT_SNAPSHOT)
  target_include_directories(FasvaktSnapshot PRIVATE src)
  target_compile_definitions(FasvaktSnapshot PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 FASVAKT_DEMO=0 JUCE_USE_UTF8=1)
endif()
if(MSVC)
  target_compile_options(Fasvakt PRIVATE /utf-8 /bigobj)
endif()
if(FASVAKT_TESTS)
  juce_add_console_app(FasvaktHostTest PRODUCT_NAME FasvaktHostTest)
  target_sources(FasvaktHostTest PRIVATE tests/host_test.cpp src/PluginProcessor.cpp src/PluginEditor.cpp)
  target_include_directories(FasvaktHostTest PRIVATE src)
  target_compile_definitions(FasvaktHostTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=0 JUCE_MODAL_LOOPS_PERMITTED=1 FASVAKT_DEMO=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0 JUCE_USE_XSHM=0)
  target_link_libraries(FasvaktHostTest PRIVATE FasvaktData juce::juce_audio_utils juce::juce_dsp)
  add_executable(fasvakt_engine_test tests/engine_test.cpp)
  target_include_directories(fasvakt_engine_test PRIVATE src)
  find_package(Threads REQUIRED)
  target_link_libraries(fasvakt_engine_test PRIVATE Threads::Threads)
  if(MSVC)
    target_compile_options(fasvakt_engine_test PRIVATE /utf-8)
  endif()
  if(NOT PHZ_MIT_VST3_ONLY)
  add_executable(fasvakt_format_smoke tests/FormatSmoke.cpp)
  target_include_directories(fasvakt_format_smoke PRIVATE "${JUCE_MODULES_DIR}/juce_audio_processors/format_types/VST3_SDK")
  target_link_libraries(fasvakt_format_smoke PRIVATE clap-core ${CMAKE_DL_LIBS})
  endif()
endif()

# Preserve the legacy compatibility factory class without introducing foreign IDs.
if(PHZ_MIT_VST3_ONLY)
    target_compile_definitions(Fasvakt PUBLIC JUCE_VST3_COMPATIBLE_CLASSES=)
    add_executable(PhzVst3SdkSmoke tests/Vst3MitSmoke.cpp)
    target_include_directories(PhzVst3SdkSmoke PRIVATE "${PHZ_MIT_SDK_DIR}")
    target_compile_definitions(PhzVst3SdkSmoke PRIVATE PHZ_VST3_CLASS_WORD=0x4673766B)
    target_link_libraries(PhzVst3SdkSmoke PRIVATE ${CMAKE_DL_LIBS})
    if(APPLE)
        target_link_libraries(PhzVst3SdkSmoke PRIVATE "-framework CoreFoundation")
    endif()
endif()
