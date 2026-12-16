cmake_minimum_required(VERSION 3.22)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(PROJECT_NAME "LostWorld")
set(CURRENT_VERSION "0.1.0")

set(BUNDLE_ID "com.tonalvalleyaudio.lostworld")
set(COMPANY_NAME "Tonal Valley Audio")
set(PLUGIN_FORMATS Standalone VST3)       # + AU on macOS, added below

project(${PROJECT_NAME} VERSION ${CURRENT_VERSION} LANGUAGES C CXX)

# Universal binary on macOS (Apple Silicon + Intel)
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
endif()

# Static MSVC runtime so the plugin doesn't depend on the VC++ redistributable
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

if(MINGW)
    message(FATAL_ERROR "JUCE does not support MinGW/GCC on Windows - use MSVC (Visual Studio 2022 / Build Tools).")
endif()

# ------------------------------------------------------------------------------
# JUCE (git submodule at ./JUCE)
#   git submodule update --init --recursive
# ------------------------------------------------------------------------------
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    message(FATAL_ERROR
        "JUCE submodule is missing. Run:\n"
        "  git submodule update --init --recursive")
endif()

add_subdirectory(JUCE)

# ------------------------------------------------------------------------------
# Third-party JUCE modules (git submodules in ./modules).
# They must be added after JUCE and before juce_add_plugin.
#   melatonin_blur - fast cached drop/inner shadows and blurs (MIT)
# ------------------------------------------------------------------------------
foreach(_module melatonin_blur)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/modules/${_module}/CMakeLists.txt")
        message(FATAL_ERROR "${_module} submodule is missing. Run:\n  git submodule update --init --recursive")
    endif()
    add_subdirectory(modules/${_module})
endforeach()

# ------------------------------------------------------------------------------
# Plugin target
# ------------------------------------------------------------------------------
if(APPLE)
    list(APPEND PLUGIN_FORMATS AU)
endif()

juce_add_plugin(LostWorld
    COMPANY_NAME                "${COMPANY_NAME}"
    BUNDLE_ID                   "${BUNDLE_ID}"
    PLUGIN_MANUFACTURER_CODE    ToVa          # 4 chars, at least one uppercase
    PLUGIN_CODE                 LstW          # 4 chars, unique per plugin
    PRODUCT_NAME                "${PROJECT_NAME}"
    FORMATS                     ${PLUGIN_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE         # set TRUE to auto-install to the system plugin folder
    VST3_CATEGORIES             Fx
    AU_MAIN_TYPE                kAudioUnitType_Effect
    # Standalone on macOS: without a usage string in Info.plist, macOS gives the app no audio input.
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT  "${PROJECT_NAME} processes the audio input from your microphone or audio interface."
)

juce_generate_juce_header(LostWorld)

# ------------------------------------------------------------------------------
# Sources
# ------------------------------------------------------------------------------

# The plugin
target_sources(LostWorld PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Params/ParamLayout.cpp
    # Source/UI/<Component>/<Component>.cpp
)

# The DSP: the main effect, and the modules it runs.
# To add a module: its .cpp here and its folder in the include directories below.
target_sources(LostWorld PRIVATE
    modules/LostWorld/LostWorld.cpp
    modules/Modules/Gain/Gain.cpp
    modules/Modules/DelayLine/DelayLine.cpp
    modules/Modules/Degeneration/Soften/Soften.cpp
    modules/Modules/Degeneration/Drift/Drift.cpp
    modules/Modules/Degeneration/Blur/Blur.cpp
    modules/Modules/Degeneration/Fade/Fade.cpp
    modules/Modules/Degeneration/Grit/Grit.cpp
)

target_include_directories(LostWorld PRIVATE
    Source
    modules/LostWorld
    modules/Modules/utils
    modules/Modules/Gain
    modules/Modules/DelayLine
    modules/Modules/Degeneration/Soften
    modules/Modules/Degeneration/Drift
    modules/Modules/Degeneration/Blur
    modules/Modules/Degeneration/Fade
    modules/Modules/Degeneration/Grit
)

target_compile_definitions(LostWorld
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(LostWorld
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        melatonin_blur
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
