cmake_minimum_required(VERSION 3.22)
project(SixStringTheory VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(JUCE_PATH "" CACHE PATH "Local JUCE 8 checkout")
if(JUCE_PATH)
    add_subdirectory("${JUCE_PATH}" JUCE EXCLUDE_FROM_ALL)
else()
    find_package(JUCE CONFIG REQUIRED)
endif()
find_program(NODE node REQUIRED)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/Bank.h"
    COMMAND "${NODE}" "${CMAKE_CURRENT_SOURCE_DIR}/native/bank.mjs" "${CMAKE_CURRENT_BINARY_DIR}/Bank.h"
    DEPENDS native/bank.mjs native/repertoire.js src/engine.js src/perform.js src/lessons.js VERBATIM)
juce_add_plugin(SixStringTheory
    PRODUCT_NAME "Six String Theory" COMPANY_NAME "Arne Gleason"
    BUNDLE_ID com.arnegleason.sixstringtheory
    PLUGIN_MANUFACTURER_CODE ArGl PLUGIN_CODE SsTy
    NEEDS_WEBVIEW2 TRUE
    FORMATS VST3 IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE
    VST3_CATEGORIES Instrument Synth COPY_PLUGIN_AFTER_BUILD FALSE)
add_custom_target(Bank DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/Bank.h")
add_dependencies(SixStringTheory Bank)
target_sources(SixStringTheory PRIVATE native/Plugin.cpp)
if(APPLE OR WIN32)
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/Page.h"
        COMMAND "${NODE}" "${CMAKE_CURRENT_SOURCE_DIR}/native/page.mjs" "${CMAKE_CURRENT_BINARY_DIR}/Page.h"
        DEPENDS native/page.mjs native/panel.css native/panel.js src/dial.js native/repertoire.js native/bridge.js native/player.html native/output.html SixStrings.html src/engine.js src/editor.js src/perform.js
                native/backlight.css native/performance.css
                native/fonts/chakra-petch/ChakraPetch-SemiBold.ttf native/fonts/chakra-petch/OFL.txt
                src/editor.css src/theory.css src/lessons.js src/theory.js VERBATIM)
    target_sources(SixStringTheory PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/Page.h")
    target_link_libraries(SixStringTheory PRIVATE juce::juce_gui_extra)
endif()
if(WIN32)
    target_compile_definitions(SixStringTheory PRIVATE JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1)
endif()
if(MSVC)
    add_compile_options(/utf-8)
    target_compile_options(SixStringTheory PRIVATE /utf-8)
endif()
target_include_directories(SixStringTheory PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_definitions(SixStringTheory PUBLIC JUCE_WEB_BROWSER=$<BOOL:$<OR:$<BOOL:${APPLE}>,$<BOOL:${WIN32}>>> JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(SixStringTheory PRIVATE juce::juce_audio_processors)
include(CTest)
if(BUILD_TESTING)
    juce_add_console_app(Smoke PRODUCT_NAME "Six String Theory Test")
    target_sources(Smoke PRIVATE native/Host.cpp)
    add_dependencies(Smoke Bank)
    target_include_directories(Smoke PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
    target_compile_definitions(Smoke PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_USE_CURL=0)
    target_link_libraries(Smoke PRIVATE juce::juce_audio_processors_headless)
    set(bundle "$<GENEX_EVAL:$<TARGET_PROPERTY:SixStringTheory_VST3,JUCE_PLUGIN_ARTEFACT_FILE>>")
    add_test(NAME vst3 COMMAND Smoke "${bundle}")
    add_test(NAME mpe_pitch COMMAND Smoke "${bundle}" --pitch)
    add_test(NAME parity COMMAND "${NODE}" "${CMAKE_CURRENT_SOURCE_DIR}/native/parity.mjs"
        "$<TARGET_FILE:Smoke>" "${bundle}")
    add_executable(ModelTests native/Tests.cpp)
    add_dependencies(ModelTests Bank)
    target_include_directories(ModelTests PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
    add_test(NAME model COMMAND ModelTests)
    add_executable(PerformanceTests native/Performance.cpp)
    add_dependencies(PerformanceTests Bank)
    target_include_directories(PerformanceTests PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
    add_test(NAME performance_parity COMMAND "${NODE}" "${CMAKE_CURRENT_SOURCE_DIR}/native/performance.mjs"
        "$<TARGET_FILE:PerformanceTests>")
endif()

# JUCE generates moduleinfo.json after its initial signing step.
if(APPLE)
    add_custom_command(TARGET SixStringTheory_VST3 POST_BUILD
        COMMAND /usr/bin/codesign --force --sign - "$<TARGET_BUNDLE_DIR:SixStringTheory_VST3>"
        COMMAND /usr/bin/codesign --verify --strict "$<TARGET_BUNDLE_DIR:SixStringTheory_VST3>"
        VERBATIM)
endif()

option(SST_UI_PROBE "Build platform editor test host" OFF)
if((APPLE OR WIN32) AND SST_UI_PROBE)
    juce_add_console_app(EditorProbe PRODUCT_NAME "SST editor probe")
    if(APPLE)
        target_sources(EditorProbe PRIVATE native/EditorProbe.mm)
        target_link_libraries(EditorProbe PRIVATE "-framework WebKit")
    else()
        target_sources(EditorProbe PRIVATE native/EditorProbeWin.cpp)
    endif()
    if(APPLE AND BUILD_TESTING)
        add_test(NAME background_editor COMMAND EditorProbe "${bundle}" --background)
    endif()
    target_compile_definitions(EditorProbe PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(EditorProbe PRIVATE juce::juce_audio_processors)
endif()
