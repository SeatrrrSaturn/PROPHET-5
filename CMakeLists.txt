cmake_minimum_required(VERSION 3.22)
project(prophet VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(JUCE_DIR "D:/work/_deps/juce" CACHE PATH "JUCE source tree")
set(JUCE_BUILD_HELPER_TOOLS ON CACHE BOOL "" FORCE)
add_subdirectory(${JUCE_DIR} juce_build)

if(TARGET juceaide AND NOT TARGET juce::juceaide)
    add_executable(juce::juceaide IMPORTED GLOBAL)
    set_target_properties(juce::juceaide PROPERTIES
        IMPORTED_LOCATION "${CMAKE_BINARY_DIR}/juce_build/extras/Build/juceaide/juceaide_artefacts/Release/juceaide.exe")
endif()

if(MSVC)
    add_compile_options(/fp:fast /arch:AVX2 /utf-8 $<$<CONFIG:Release>:/O2>)
endif()

juce_add_plugin(Prophet5Plugin
    COMPANY_NAME "Seater Saturn"
    PLUGIN_MANUFACTURER_CODE Satr
    PLUGIN_CODE Prp5
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_NAME "PROPHET-5")

target_sources(Prophet5Plugin PRIVATE
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
    Source/Dsp/P5Engine.cpp
    Source/Dsp/P5Presets.cpp)

target_include_directories(Prophet5Plugin PRIVATE Source Source/Dsp Source/Plugin)

target_compile_definitions(Prophet5Plugin PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_APPLICATION_NAME_STRING="PROPHET-5"
    JUCE_APPLICATION_VERSION_STRING="1.0.0")

target_link_libraries(Prophet5Plugin PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    PUBLIC
    juce::juce_recommended_config_flags)

if(TARGET juceaide)
    add_dependencies(Prophet5Plugin juceaide)
    if(TARGET Prophet5Plugin_VST3)
        add_dependencies(Prophet5Plugin_VST3 juceaide)
    endif()
endif()

# Offline DSP test binary (plain MSVC build, no JUCE)
add_executable(p5_tests
    Tools/p5_tests.cpp
    Source/Dsp/P5Engine.cpp
    Source/Dsp/P5Presets.cpp)
target_include_directories(p5_tests PRIVATE Source/Dsp)

# UI snapshot helper: renders the editor offscreen into PNGs (needs JUCE GUI)
juce_add_console_app(P5Shot PRODUCT_NAME "p5_shot")
target_sources(P5Shot PRIVATE
    Tools/shot.cpp
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
    Source/Dsp/P5Engine.cpp
    Source/Dsp/P5Presets.cpp)
target_include_directories(P5Shot PRIVATE Source Source/Dsp Source/Plugin)
target_compile_definitions(P5Shot PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_APPLICATION_NAME_STRING="p5_shot"
    JUCE_APPLICATION_VERSION_STRING="1.0.0")
target_link_libraries(P5Shot PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags)

# Minimal GUI host: loads the installed VST3 and opens its real editor window
juce_add_console_app(P5MiniHost PRODUCT_NAME "p5_minihost")
target_sources(P5MiniHost PRIVATE Tools/minihost.cpp)
target_include_directories(P5MiniHost PRIVATE Source Source/Dsp Source/Plugin)
target_compile_definitions(P5MiniHost PRIVATE
    JUCE_PLUGINHOST_VST3=1
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_APPLICATION_NAME_STRING="p5_minihost"
    JUCE_APPLICATION_VERSION_STRING="1.0.0")
target_link_libraries(P5MiniHost PRIVATE
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags)

# Host smoke test: loads the installed VST3 via JUCE VST3PluginFormat and renders audio
juce_add_console_app(P5HostTest PRODUCT_NAME "p5_hosttest")
target_sources(P5HostTest PRIVATE Tools/hosttest.cpp)
target_include_directories(P5HostTest PRIVATE Source Source/Dsp Source/Plugin)
target_compile_definitions(P5HostTest PRIVATE
    JUCE_PLUGINHOST_VST3=1
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_APPLICATION_NAME_STRING="p5_hosttest"
    JUCE_APPLICATION_VERSION_STRING="1.0.0")
target_link_libraries(P5HostTest PRIVATE
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags)