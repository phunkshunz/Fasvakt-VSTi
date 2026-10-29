cmake_minimum_required(VERSION 3.22)

project(KOLOSS VERSION 0.1.0)

# Hämta JUCE direkt från officiella källan
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.0 # Eller den stabila version du föredrar
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(KOLOSS
    COMPANY_NAME "KOLOSS"
    BUNDLE_ID com.koloss.vst3
    PLUGIN_NAME "KOLOSS"
    PLUGIN_CODE Kols
    FORMATS VST3
    PRODUCT_NAME "KOLOSS"
)

target_sources(KOLOSS
    PRIVATE
        # Här lägger vi till våra C++ filer sen
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
)

target_compile_definitions(KOLOSS
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
)

target_link_libraries(KOLOSS
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
