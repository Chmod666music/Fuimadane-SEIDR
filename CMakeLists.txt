cmake_minimum_required(VERSION 3.22)

project(GranularLab VERSION 0.1.3 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Disable JUCE splash screen / analytics for clean professional experience
add_compile_definitions(JUCE_SILENCE_GLOBAL_VBLANK_WARNING=1)

# Include JUCE from libs/JUCE
add_subdirectory(libs/JUCE)

# Apply JUCE 8 compatibility patch to clap-juce-extensions if needed
find_program(GIT_EXECUTABLE git)
if(GIT_EXECUTABLE AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/patches/clap-juce8.patch")
    execute_process(
        COMMAND ${GIT_EXECUTABLE} apply --check ${CMAKE_CURRENT_SOURCE_DIR}/patches/clap-juce8.patch
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libs/clap-juce-extensions
        RESULT_VARIABLE PATCH_CHECK_RESULT
        OUTPUT_QUIET ERROR_QUIET
    )
    if(PATCH_CHECK_RESULT EQUAL 0)
        message(STATUS "Applying JUCE 8 patch to clap-juce-extensions...")
        execute_process(
            COMMAND ${GIT_EXECUTABLE} apply ${CMAKE_CURRENT_SOURCE_DIR}/patches/clap-juce8.patch
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libs/clap-juce-extensions
        )
    endif()
endif()

# Include CLAP extensions for JUCE
add_subdirectory(libs/clap-juce-extensions EXCLUDE_FROM_ALL)

# ==============================================================================
# 1. GRANULAR LAB (Audio Effect Plugin)
# ==============================================================================
set(FX_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND FX_FORMATS AU)
endif()
if(MSVC)
    add_compile_options(/utf-8)
endif()
juce_add_plugin(GranularLab
    VERSION 0.1.3
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Source/SeidrIcon.png"
    COMPANY_NAME "Fuimadane"
    BUNDLE_ID "dk.fuimadane.seidrfx"
    PLUGIN_MANUFACTURER_CODE Fuma
    PLUGIN_CODE FsFx
    FORMATS ${FX_FORMATS}
    PRODUCT_NAME "Fuimadane - SEIDR FX"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(X11 REQUIRED)
    target_sources(GranularLab PRIVATE Source/FxNativeWindow.cpp)
    target_link_libraries(GranularLab PRIVATE X11::X11)
    target_compile_definitions(GranularLab PRIVATE FUI_X11_WINDOW_GUARD=1)
endif()

target_sources(GranularLab PRIVATE
    Source/Common/Parameters.h
    Source/Common/LockFreeQueue.h

    Source/DSP/AudioBuffer.h
    Source/DSP/AudioBuffer.cpp
    Source/DSP/Grain.h
    Source/DSP/Grain.cpp
    Source/DSP/GranularEngine.h
    Source/DSP/GranularEngine.cpp
    Source/DSP/ModulationEngine.h
    Source/DSP/ModulationEngine.cpp
    Source/DSP/EffectsEngine.h
    Source/DSP/EffectsEngine.cpp

    Source/Presets/PresetData.h

    Source/UI/CustomLookAndFeel.h
    Source/UI/CustomLookAndFeel.cpp
    Source/UI/XYPad.h
    Source/UI/XYPad.cpp
    Source/UI/WaveformView.h
    Source/UI/WaveformView.cpp
    Source/UI/ParticleView.h
    Source/UI/ParticleView.cpp
    Source/UI/EffectsPanel.h
    Source/UI/EffectsPanel.cpp
    Source/UI/ModulationPanel.h
    Source/UI/ModulationPanel.cpp
    Source/UI/PresetBar.h
    Source/UI/PresetBar.cpp

    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp
)

target_include_directories(GranularLab PRIVATE
    Source
    libs/clap-juce-extensions/include
)

target_compile_definitions(GranularLab PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    HAS_CLAP_JUCE_EXTENSIONS=1
)

target_link_libraries(GranularLab PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_audio_formats
    juce::juce_audio_basics
    juce::juce_gui_extra
    juce::juce_gui_basics
    juce::juce_graphics
    juce::juce_events
    juce::juce_core
    juce::juce_data_structures
    juce::juce_dsp
    clap_juce_extensions
)

clap_juce_extensions_plugin(
    TARGET GranularLab
    CLAP_ID "dk.fuimadane.seidrfx"
    CLAP_FEATURES audio-effect granular glitch filter delay reverb
)

# ==============================================================================
# 2. GRANULAR SYNTH LAB (Polyphonic Granular Synthesizer Plugin)
# ==============================================================================
if(MSVC)
    add_compile_options(/utf-8)
endif()
set(SEIDR_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SEIDR_FORMATS AU)
endif()
set(SEIDR_PRODUCT "Fuimadane - SEIDR")
if(SEIDR_APP_ONLY)
    set(SEIDR_FORMATS Standalone)
endif()
juce_add_plugin(GranularSynthLab
    VERSION 0.1.3
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Source/SeidrIcon.png"
    COMPANY_NAME "Fuimadane"
    BUNDLE_ID "dk.fuimadane.granularsynthlab"
    PLUGIN_MANUFACTURER_CODE Fuma
    PLUGIN_CODE FgSy
    FORMATS ${SEIDR_FORMATS}
    PRODUCT_NAME "${SEIDR_PRODUCT}"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(GranularSynthLab PRIVATE
    Source/Common/Parameters.h
    Source/Common/LockFreeQueue.h

    Source/DSP/ModulationEngine.h
    Source/DSP/ModulationEngine.cpp
    Source/DSP/EffectsEngine.h
    Source/DSP/EffectsEngine.cpp

    Source/UI/CustomLookAndFeel.h
    Source/UI/CustomLookAndFeel.cpp
    Source/UI/XYPad.h
    Source/UI/XYPad.cpp
    Source/UI/EffectsPanel.h
    Source/UI/EffectsPanel.cpp
    Source/UI/ModulationPanel.h
    Source/UI/ModulationPanel.cpp

    Source/Synth/DSP/SampleBuffer.h
    Source/Synth/DSP/SampleBuffer.cpp
    Source/Synth/DSP/SynthGrain.h
    Source/Synth/DSP/SynthGrain.cpp
    Source/Synth/DSP/SynthVoice.h
    Source/Synth/DSP/SynthVoice.cpp
    Source/Synth/DSP/SynthEngine.h
    Source/Synth/DSP/SynthEngine.cpp

    Source/Synth/Presets/SynthPresetData.h
    Source/Synth/SynthParameters.h

    Source/Synth/UI/SynthPresetBar.h
    Source/Synth/UI/SynthPresetBar.cpp
    Source/Synth/UI/SynthSourcePanel.h
    Source/Synth/UI/SynthSourcePanel.cpp
    Source/Synth/UI/SynthWaveformView.h
    Source/Synth/UI/SynthWaveformView.cpp
    Source/Synth/UI/SynthParticleView.h
    Source/Synth/UI/SynthParticleView.cpp
    Source/Synth/UI/SynthADSRPanel.h
    Source/Synth/UI/SynthADSRPanel.cpp

    Source/Synth/SynthProcessor.h
    Source/Synth/SynthProcessor.cpp
    Source/Synth/SynthEditor.h
    Source/Synth/SynthEditor.cpp
)

target_include_directories(GranularSynthLab PRIVATE
    Source
    libs/clap-juce-extensions/include
)

target_compile_definitions(GranularSynthLab PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    HAS_CLAP_JUCE_EXTENSIONS=1
)

target_link_libraries(GranularSynthLab PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_audio_formats
    juce::juce_audio_basics
    juce::juce_gui_extra
    juce::juce_gui_basics
    juce::juce_graphics
    juce::juce_events
    juce::juce_core
    juce::juce_data_structures
    juce::juce_dsp
    clap_juce_extensions
)


clap_juce_extensions_plugin(TARGET GranularSynthLab CLAP_ID "dk.fuimadane.granularsynthlab" CLAP_FEATURES instrument synthesizer granular sampler polyphonic)
