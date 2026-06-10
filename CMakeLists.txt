cmake_minimum_required(VERSION 3.15)

project(tnt_cq_transientr VERSION 1.0.0)

# -----------------------------------------------------------------------------
# JUCE via FetchContent
# -----------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(
    juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG develop
)
FetchContent_MakeAvailable(juce)

# -----------------------------------------------------------------------------
# Plugin target
# -----------------------------------------------------------------------------
juce_add_plugin(tnt_cq_transientr
    COMPANY_NAME              "TNT AudioLabs"
    BUNDLE_ID                 "com.tntaudiolabs.tntcqtransientr"
    PLUGIN_MANUFACTURER_CODE  "IpEz"
    PLUGIN_CODE               "TRCQ"
    PRODUCT_NAME              "TNT CQ TRANSIENT RECORDWORKS"
    COPY_PLUGIN_AFTER_BUILD   TRUE
    VST3_CAN_REPLACE_VST2     FALSE
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    FORMATS                   VST3 AU
)

# -----------------------------------------------------------------------------
# Sources
# -----------------------------------------------------------------------------
target_sources(tnt_cq_transientr PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

juce_add_binary_data(tnt_cq_transientr_assets
    SOURCES
        TransientRef.png
        Logo.png
)

# -----------------------------------------------------------------------------
# Generate JuceHeader.h (required by JUCE for non-PIP plugins in develop branch)
# -----------------------------------------------------------------------------
juce_generate_juce_header(tnt_cq_transientr)

# -----------------------------------------------------------------------------
# Libraries
# -----------------------------------------------------------------------------
target_link_libraries(tnt_cq_transientr PRIVATE
    tnt_cq_transientr_assets
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

# -----------------------------------------------------------------------------
# Compile definitions
# -----------------------------------------------------------------------------
target_compile_definitions(tnt_cq_transientr PRIVATE
    JUCE_VST3_CAN_REPLACE_VST2=0
)
