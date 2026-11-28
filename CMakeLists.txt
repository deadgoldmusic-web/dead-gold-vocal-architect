cmake_minimum_required(VERSION 3.22)

project(DeadGoldVocalArchitect VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
    # Universal binary by default (Apple Silicon + Intel)
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
endif()

if(MSVC)
    # Static runtime so the VST3 does not depend on the VC++ redistributable
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
set(DGVA_JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout (leave empty to download JUCE 8.0.4)")
set(DGVA_AAX_SDK_DIR "" CACHE PATH "Path to the Avid AAX SDK (enables the AAX format when set)")
option(DGVA_BUILD_STANDALONE "Also build a Standalone app (handy for testing Recipe Mode)" ON)
option(DGVA_BUILD_CLI "Build the dgva_cli template validator / recipe printer" ON)
option(DGVA_COPY_AFTER_BUILD "Copy the plugin into the system plugin folders after building" OFF)

# ---------------------------------------------------------------------------
# JUCE
# ---------------------------------------------------------------------------
if(DGVA_JUCE_DIR)
    add_subdirectory(${DGVA_JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

# ---------------------------------------------------------------------------
# Plugin formats
# ---------------------------------------------------------------------------
set(DGVA_FORMATS VST3)
if(APPLE)
    list(APPEND DGVA_FORMATS AU)
endif()
if(DGVA_AAX_SDK_DIR)
    juce_set_aax_sdk_path(${DGVA_AAX_SDK_DIR})
    list(APPEND DGVA_FORMATS AAX)
endif()
if(DGVA_BUILD_STANDALONE)
    list(APPEND DGVA_FORMATS Standalone)
endif()

juce_add_plugin(DeadGoldVocalArchitect
    COMPANY_NAME                "Dead Gold Plugins"
    COMPANY_WEBSITE             "https://deadgoldplugins.com"
    BUNDLE_ID                   com.deadgoldplugins.vocalarchitect
    PRODUCT_NAME                "Dead Gold Vocal Architect"
    PLUGIN_MANUFACTURER_CODE    DGld
    PLUGIN_CODE                 DgVA
    FORMATS                     ${DGVA_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     ${DGVA_COPY_AFTER_BUILD}
    VST3_CATEGORIES             Fx Tools
    AU_MAIN_TYPE                kAudioUnitType_Effect
    AAX_CATEGORY                AAX_ePlugInCategory_None
    HARDENED_RUNTIME_ENABLED    TRUE)

juce_generate_juce_header(DeadGoldVocalArchitect)

# Factory data (templates + plugin palette) is embedded, and can be overridden
# by JSON files in the user templates folder (see README).
juce_add_binary_data(DGVA_BinaryData
    NAMESPACE DGVAData
    SOURCES
        Resources/templates.json
        Resources/palette.json)

# Core (UI-free) sources: only depend on juce_core so the CLI can share them.
set(DGVA_CORE_SOURCES
    Source/Model/VocalTemplate.cpp
    Source/Model/TemplateLibrary.cpp
    Source/Model/Palette.cpp
    Source/Model/TemplateWriter.cpp
    Source/Model/SettingValue.cpp
    Source/Engine/MusicTheory.cpp
    Source/Engine/DelayCalculator.cpp
    Source/Engine/RecipeBuilder.cpp
    Source/Export/RecipeExporter.cpp
    Source/Export/SimplePdfWriter.cpp
    Source/Analysis/KeyDetector.cpp
    Source/Analysis/SpectrumAnalyzer.cpp
    Source/Analysis/VocalAssistant.cpp)

target_sources(DeadGoldVocalArchitect PRIVATE
    ${DGVA_CORE_SOURCES}
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/UI/DeadGoldLookAndFeel.cpp
    Source/UI/StyleBrowser.cpp
    Source/UI/ChainView.cpp
    Source/UI/SendsPanel.cpp
    Source/UI/AssistantPanel.cpp
    Source/UI/RackView.cpp
    Source/UI/PluginEditPanel.cpp
    Source/Analysis/AnalysisService.cpp
    Source/Host/PluginInventory.cpp
    Source/Host/HostEngine.cpp)

target_include_directories(DeadGoldVocalArchitect PRIVATE Source)

target_compile_definitions(DeadGoldVocalArchitect PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_AU=$<IF:$<BOOL:${APPLE}>,1,0>
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    DGVA_VERSION_STRING="${PROJECT_VERSION}")

target_link_libraries(DeadGoldVocalArchitect
    PRIVATE
        DGVA_BinaryData
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# CLI: validates templates.json and prints / exports recipes (no GUI needed)
# ---------------------------------------------------------------------------
if(DGVA_BUILD_CLI)
    juce_add_console_app(dgva_cli PRODUCT_NAME "dgva_cli")
    target_sources(dgva_cli PRIVATE ${DGVA_CORE_SOURCES} tests/dgva_cli.cpp)
    target_include_directories(dgva_cli PRIVATE Source)
    target_compile_definitions(dgva_cli PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
        DGVA_VERSION_STRING="${PROJECT_VERSION}")
    target_link_libraries(dgva_cli
        PRIVATE juce::juce_core juce::juce_audio_basics juce::juce_audio_formats
        PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()

# ---------------------------------------------------------------------------
# Test fixtures for Host Mode (OFF by default; never shipped). Stand-in plugins
# named like palette entries, made by "DGVA Test Fixture", copied to ~/.vst3.
# ---------------------------------------------------------------------------
option(DGVA_BUILD_TEST_FIXTURES "Build stand-in plugins to test Host Mode without Waves/Slate" OFF)
if(DGVA_BUILD_TEST_FIXTURES)
    set(_fx_names "CLA-76 Stereo" "CLA-2A Stereo" "Fresh Air")
    set(_fx_codes "Fx76" "Fx2A" "FxAi")
    foreach(_i RANGE 0 2)
        list(GET _fx_names ${_i} _name)
        list(GET _fx_codes ${_i} _code)
        math(EXPR _kind "${_i} + 1")
        set(_target "DGVAFixture${_i}")
        juce_add_plugin(${_target}
            COMPANY_NAME "DGVA Test Fixture"
            BUNDLE_ID com.deadgoldplugins.testfixture${_i}
            PRODUCT_NAME "${_name}"
            PLUGIN_MANUFACTURER_CODE DgTf
            PLUGIN_CODE ${_code}
            FORMATS VST3
            COPY_PLUGIN_AFTER_BUILD TRUE)
        target_sources(${_target} PRIVATE tests/fixture/FixturePlugin.cpp)
        target_compile_definitions(${_target} PRIVATE FIXTURE_KIND=${_kind} JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
        target_link_libraries(${_target} PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
        juce_generate_juce_header(${_target})
    endforeach()
endif()
