# ==============================================================================
#  Vaskikas - freeware brass, woodwinds and pipe organ, with a synth side
#  One codebase -> VST3 (Win + macOS Universal), Standalone (Windows),
#  AU (macOS, for FL Studio Mac / Logic), headless test-bench.
#
#  Configure:
#    cmake -B build -DCMAKE_BUILD_TYPE=Release            (JUCE is fetched)
#    cmake -B build -DJUCE_DIR=/path/to/JUCE              (use a local JUCE)
#  Build:
#    cmake --build build --config Release
# ==============================================================================
cmake_minimum_required (VERSION 3.22)

# macOS: Universal Binary (Apple Silicon + Intel). Must be set before project().
if (APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set (CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()
set (CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")   # the tests use std::filesystem

project (Vaskikas VERSION 0.2.0 LANGUAGES C CXX)

set (CMAKE_CXX_STANDARD 20)
set (CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: static MSVC runtime -> the .exe / .vst3 run without installing VC redistributables.
set (CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if (MSVC)
    add_compile_options (/utf-8 /bigobj)   # sources are UTF-8; JUCE's big translation units
endif()

option (VASKIKAS_BUILD_TESTS  "Build the headless DSP test-bench" ON)
option (VASKIKAS_BUILD_PLUGIN "Build the plugin / standalone targets" ON)
option (VASKIKAS_BUILD_FL     "Build the native FL Studio plugin (fetches Image-Line's SDK headers)" ON)

# ---- JUCE ----------------------------------------------------------------------
if (VASKIKAS_BUILD_PLUGIN)
    set (JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout (empty = download)")
    if (JUCE_DIR)
        add_subdirectory ("${JUCE_DIR}" JUCE EXCLUDE_FROM_ALL)
    else()
        include (FetchContent)
        FetchContent_Declare (JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG        8.0.10
            GIT_SHALLOW    TRUE)
        FetchContent_MakeAvailable (JUCE)
    endif()
endif()

# ---- Plugin --------------------------------------------------------------------
if (VASKIKAS_BUILD_PLUGIN)
    if (WIN32)
        set (VASKIKAS_FORMATS VST3 Standalone)
    elseif (APPLE)
        set (VASKIKAS_FORMATS VST3 AU Standalone)
    else()
        set (VASKIKAS_FORMATS VST3 Standalone)   # Linux: development / testing only
    endif()

    # The sign (tools/make_brand.py); macOS wants it on a tile with air around it
    set (VASKIKAS_ICONS "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Brand")
    if (APPLE)
        set (VASKIKAS_ICON "${VASKIKAS_ICONS}/icon-mac.png")
    else()
        set (VASKIKAS_ICON "${VASKIKAS_ICONS}/icon.png")
    endif()

    juce_add_plugin (Vaskikas
        PRODUCT_NAME                "Vaskikas"
        COMPANY_NAME                "Vaskikas"
        BUNDLE_ID                   "fi.vaskikas.synth"
        PLUGIN_MANUFACTURER_CODE    Vask
        PLUGIN_CODE                 Vsk1
        FORMATS                     ${VASKIKAS_FORMATS}
        IS_SYNTH                    TRUE
        NEEDS_MIDI_INPUT            TRUE
        NEEDS_MIDI_OUTPUT           FALSE
        IS_MIDI_EFFECT              FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        VST3_CATEGORIES             Instrument Synth
        AU_MAIN_TYPE                kAudioUnitType_MusicDevice
        ICON_BIG                    "${VASKIKAS_ICON}"
        ICON_SMALL                  "${VASKIKAS_ICONS}/icon-small.png"
        COPY_PLUGIN_AFTER_BUILD     FALSE
        MICROPHONE_PERMISSION_ENABLED FALSE)

    # The factory presets: one bank, written by tools/make_presets.py
    set (VASKIKAS_PRESET_FILES "${CMAKE_CURRENT_SOURCE_DIR}/Presets/Factory.jbank")
    # Fonts: Barlow Semi Condensed, Uncial Antiqua, Almendra (SIL Open Font License 1.1, Resources/Fonts/OFL-*.txt)
    set (VASKIKAS_FONT_FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Fonts/BarlowSemiCondensed-Regular.ttf"
        "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Fonts/BarlowSemiCondensed-Medium.ttf"
        "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Fonts/BarlowSemiCondensed-SemiBold.ttf"
        "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Fonts/UncialAntiqua-Regular.ttf"
        "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Fonts/Almendra-Bold.ttf")
    # The rooms of the Scene, one for each page (rendered by tools/look/hall.py)
    set (VASKIKAS_ROOM_FILES)
    foreach (room synth fx runs presets panel_bare panel_blend panel_wind)
        list (APPEND VASKIKAS_ROOM_FILES "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Look/${room}.jpg")
    endforeach()
    juce_add_binary_data (VaskikasData SOURCES ${VASKIKAS_PRESET_FILES} ${VASKIKAS_FONT_FILES} ${VASKIKAS_ROOM_FILES})

    target_sources (Vaskikas PRIVATE
        Source/Plugin/PluginProcessor.cpp
        Source/Plugin/PluginEditor.cpp
        Source/Plugin/Parameters.cpp
        Source/Plugin/PresetManager.cpp
        Source/Plugin/ControllerMap.cpp
        Source/Plugin/KeyboardView.cpp
        Source/Plugin/Widgets.cpp
        Source/Plugin/SynthPage.cpp
        Source/Plugin/InstrumentPanel.cpp
        Source/Plugin/EnvelopeEditor.cpp
        Source/Plugin/FxPage.cpp
        Source/Plugin/BowshotsPage.cpp
        Source/Plugin/PresetsPage.cpp)

    target_include_directories (Vaskikas PRIVATE Source)

    target_compile_definitions (Vaskikas PUBLIC
        JUCE_WEB_BROWSER=0                 # no embedded browser
        JUCE_USE_CURL=0                    # no networking library at all
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0            # no telemetry
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_STANDALONE_FILTER_WINDOW_USE_KIOSK_MODE=0)

    target_link_libraries (Vaskikas
        PRIVATE
            VaskikasData
            juce::juce_audio_utils
            juce::juce_audio_plugin_client
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)

    # The app of the standalone version is our own: it listens to MIDI controllers as they are plugged in.
    if (TARGET Vaskikas_Standalone)
        target_sources (Vaskikas_Standalone PRIVATE Source/Standalone/StandaloneApp.cpp)
        target_compile_definitions (Vaskikas_Standalone PRIVATE JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1)
    endif()
endif()

# ---- Native FL Studio plugin ---------------------------------------------------
# A DLL that FL Studio loads as one of its own generators: FL hands it every note as a voice,
# with slides, per-note pan, volume, release and Mod X/Y. It is built from the same shared code
# as the VST3 (the JUCE processor, its window and presets) plus Source/FL/Vaskikas_FL.cpp.
# Install: the folder build/fl/Vaskikas goes to
#   <FL Studio>/Plugins/Fruity/Generators/Vaskikas/Vaskikas_x64.dll
if (VASKIKAS_BUILD_PLUGIN AND VASKIKAS_BUILD_FL)
    include (cmake/FetchFLSDK.cmake)

    add_library (Vaskikas_FL SHARED
        Source/FL/Vaskikas_FL.cpp
        "${VASKIKAS_FLSDK_DIR}/fp_plugclass.cpp")

    # Like JUCE's own format targets: the shared code's include paths, then the shared code itself.
    target_include_directories (Vaskikas_FL PRIVATE
        "${VASKIKAS_FLSDK_DIR}"
        Source
        $<TARGET_PROPERTY:Vaskikas,INCLUDE_DIRECTORIES>)
    target_link_libraries (Vaskikas_FL PRIVATE Vaskikas)

    set_target_properties (Vaskikas_FL PROPERTIES
        PREFIX ""
        OUTPUT_NAME Vaskikas_x64                  # the name FL Studio looks for (on Apple Silicon too)
        POSITION_INDEPENDENT_CODE TRUE
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN TRUE)
    foreach (kind LIBRARY RUNTIME)
        set_target_properties (Vaskikas_FL PROPERTIES ${kind}_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fl/Vaskikas$<0:>")
    endforeach()

    if (MSVC)   # the SDK's own source expects the Windows types to be there already
        set_source_files_properties ("${VASKIKAS_FLSDK_DIR}/fp_plugclass.cpp" PROPERTIES
            COMPILE_OPTIONS "/FIwindows.h;/FImmsystem.h;/FImmreg.h")
        target_compile_definitions (Vaskikas_FL PRIVATE NOMINMAX)
    else()
        set_source_files_properties ("${VASKIKAS_FLSDK_DIR}/fp_plugclass.cpp" PROPERTIES COMPILE_OPTIONS "-w")
    endif()

    # A stand-in for FL Studio that loads the DLL the way FL does and checks it (ctest, CI).
    add_executable (VaskikasFLHostTest Tests/FLHostTest.cpp)
    target_include_directories (VaskikasFLHostTest PRIVATE "${VASKIKAS_FLSDK_DIR}")
    if (WIN32)
        target_link_libraries (VaskikasFLHostTest PRIVATE ole32 user32 gdi32)
    else()
        target_link_libraries (VaskikasFLHostTest PRIVATE ${CMAKE_DL_LIBS})
    endif()
    add_dependencies (VaskikasFLHostTest Vaskikas_FL)
endif()

# ---- MIDI into the processor, as the hosts of the VST3 and the Audio Unit send it -----
if (VASKIKAS_BUILD_PLUGIN AND VASKIKAS_BUILD_TESTS)
    add_executable (VaskikasMidiTest Tests/MidiTest.cpp)
    target_include_directories (VaskikasMidiTest PRIVATE Source $<TARGET_PROPERTY:Vaskikas,INCLUDE_DIRECTORIES>)
    target_link_libraries (VaskikasMidiTest PRIVATE Vaskikas)
endif()

# ---- Headless test-bench (DSP only, no JUCE) -----------------------------------
if (VASKIKAS_BUILD_TESTS)
    add_executable (VaskikasRenderTests Tests/RenderTests.cpp)
    target_compile_definitions (VaskikasRenderTests PRIVATE
        VASKIKAS_PRESET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/Presets"
        VASKIKAS_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}/Tests")
    find_package (Threads REQUIRED)      # the preset check runs on every core
    target_link_libraries (VaskikasRenderTests PRIVATE Threads::Threads)
    if (MSVC)
        target_compile_options (VaskikasRenderTests PRIVATE /W4)
        # main() of the tests is one long function, and its threads play whole engines: more room than
        # Windows' 1 MB default stack. (The engines themselves live on the heap: at 3 MB each, thirty
        # of them are more than any stack, and MSVC gives every local of main() a place of its own.)
        target_link_options (VaskikasRenderTests PRIVATE /STACK:33554432)
    else()
        target_compile_options (VaskikasRenderTests PRIVATE -Wall -Wextra -O2)
        if (APPLE)   # the same room for main() as on Windows
            target_link_options (VaskikasRenderTests PRIVATE "-Wl,-stack_size,0x2000000")
        endif()
    endif()
endif()
