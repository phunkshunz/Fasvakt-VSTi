cmake_minimum_required(VERSION 3.22)

project(FASVAKT VERSION 1.3.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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
juce_add_plugin(Fasvakt
    COMPANY_NAME "Phunkshunz AUDIO"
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
    FORMATS VST3 AU ${PHZ_EXTRA_FORMATS})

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
        juce::juce_recommended_lto_flags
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
