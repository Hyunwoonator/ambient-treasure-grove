cmake_minimum_required(VERSION 3.22)
project(AmbientTreasureGrove VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary" FORCE)
endif()

add_subdirectory(libs/JUCE)

juce_add_plugin(AmbientTreasureGrove
    COMPANY_NAME                "Treasure Grove Audio"
    BUNDLE_ID                   "com.treasuregrove.ambienttreasuregrove"
    PLUGIN_MANUFACTURER_CODE    Tgrv
    PLUGIN_CODE                 Atgv
    PRODUCT_NAME                "Ambient Treasure Grove"
    DESCRIPTION                 "Frutiger Aero ambient soundscape generator"
    FORMATS                     AU VST3 Standalone
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     TRUE
    AU_MAIN_TYPE                kAudioUnitType_MusicDevice
    VST3_CATEGORIES             Instrument Synth
    ICON_BIG                    "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon.png"
    VERSION                     1.1.0)

target_sources(AmbientTreasureGrove PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ui/AeroLookAndFeel.cpp
    Source/dsp/Engine.cpp)

target_include_directories(AmbientTreasureGrove PRIVATE Source)

target_compile_definitions(AmbientTreasureGrove PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(AmbientTreasureGrove
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Optional helper that renders resources/icon.png with the plugin's own Aero drawing code.
option(ATG_BUILD_TOOLS "Build the icon renderer" OFF)
if(ATG_BUILD_TOOLS)
    juce_add_console_app(IconRender PRODUCT_NAME "IconRender")
    target_sources(IconRender PRIVATE tools/IconRender.cpp Source/ui/AeroLookAndFeel.cpp)
    target_include_directories(IconRender PRIVATE Source)
    target_compile_definitions(IconRender PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(IconRender PRIVATE juce::juce_gui_basics juce::juce_recommended_config_flags)
endif()
