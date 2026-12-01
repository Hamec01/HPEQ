cmake_minimum_required(VERSION 3.22)

project(HamloRevolution VERSION 0.6.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# --- JUCE -------------------------------------------------------------------------------------
# The same JUCE version as HPEQ (the rhythmic multi-effect came from there). A local checkout avoids a download.
set(HAMLO_REVOLUTION_JUCE_VERSION 8.0.12)
set(HAMLO_REVOLUTION_JUCE_DIR "" CACHE PATH "Local JUCE ${HAMLO_REVOLUTION_JUCE_VERSION} checkout (empty = FetchContent)")

if (HAMLO_REVOLUTION_JUCE_DIR)
    add_subdirectory("${HAMLO_REVOLUTION_JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
    set(HAMLO_REVOLUTION_JUCE_SOURCE "${HAMLO_REVOLUTION_JUCE_DIR}")
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG ${HAMLO_REVOLUTION_JUCE_VERSION}
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
    set(HAMLO_REVOLUTION_JUCE_SOURCE "${juce_SOURCE_DIR}")
endif()

# JUCE 8 creates a Direct2D / D3D11 device per Windows plug-in DLL; FL Studio may unload the plug-in while
# transport runs and some NVIDIA drivers hang tearing that device down. The patch adds compile switches
# (HPEQ_JUCE_DEFAULT_*, named after the project they came from) so this target can default to the GDI
# software renderer. A local JUCE must already carry the patch (HPEQ's fetched copy does).
if (WIN32 AND NOT HAMLO_REVOLUTION_JUCE_DIR)
    include(cmake/PatchJuceWindowsRenderer.cmake)
    hpeq_patch_juce_windows_renderer("${HAMLO_REVOLUTION_JUCE_SOURCE}")
endif()

enable_testing()

# --- Assets: HPEQ's Black Steel pictures (scratches, tubes, the hardware pack), embedded as HpeqAssets -------
file(GLOB HAMLO_REVOLUTION_SCRATCHES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Assets/scratches/*.png)
file(GLOB_RECURSE HAMLO_REVOLUTION_HARDWARE CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Assets/hardware_pack/*.png)
file(GLOB HAMLO_REVOLUTION_TUBES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Assets/tubes/*.png)
juce_add_binary_data(HamloRevolution_Assets NAMESPACE HpeqAssets SOURCES ${HAMLO_REVOLUTION_SCRATCHES} ${HAMLO_REVOLUTION_HARDWARE} ${HAMLO_REVOLUTION_TUBES})
set_target_properties(HamloRevolution_Assets PROPERTIES POSITION_INDEPENDENT_CODE ON)

# --- Shared code: HPEQ's module-plug-in stack (Source/ is HPEQ's, verbatim; docs/SYNC_WITH_HPEQ.md) -----------
add_library(HamloRevolution_Shared STATIC
    Source/Core/ModulePresets.cpp
    Source/DSP/Biquad.cpp
    Source/DSP/FxNodeProcessor.cpp
    Source/DSP/LayerEngine.cpp
    Source/DSP/PreEqProcessor.cpp
    Source/DSP/Processors.cpp
    Source/DSP/ReverbProcessor.cpp
    Source/DSP/HamloVerb.cpp
    Source/DSP/HamloEcho.cpp
    Source/DSP/HamloMag.cpp
    Source/DSP/ProcessorsM6.cpp
    Source/DSP/HamloRevolution.cpp
    Source/DSP/RevolutionShaper.cpp
    Source/Core/RevolutionShaperPresets.cpp
    Source/UI/HamloRevolutionShaperPage.cpp
    Source/DSP/HamloRedWall.cpp
    Source/DSP/HamloUdarnik.cpp
    Source/DSP/HamloZastava.cpp
    Source/DSP/HamloShirota.cpp
    Source/DSP/CrossoverTree.cpp
    Source/DSP/EqDesign.cpp
    Source/UI/BlackSteel.cpp
    Source/UI/HamloCompPanel.cpp
    Source/UI/HamloVerbPanel.cpp
    Source/UI/HamloEchoPanel.cpp
    Source/UI/HamloMagPanel.cpp
    Source/UI/HamloRedWallPanel.cpp
    Source/UI/HamloRevolutionPanel.cpp
    Source/UI/HamloRevolutionSimplePage.cpp
    Source/UI/HamloRevolutionTransitionPage.cpp
    Source/UI/RevolutionHelp.cpp
    Source/Core/Revolution.cpp
    Source/Core/RevolutionSimple.cpp
    Source/Core/RevolutionRecipes.cpp
    Source/Core/RevolutionPresets.cpp
    Source/DSP/TransitionRender.cpp
    Source/DSP/TransitionRecipes.cpp
    Source/DSP/DrumFillSlicer.cpp
    Source/DSP/DrumFillComposer.cpp
    Source/DSP/DrumPhraseFill.cpp
    Source/DSP/DrumFillR17.cpp
    Source/Link/HamloLinkProtocol.cpp
    Source/Link/HamloLinkClient.cpp
    Source/UI/HamloUdarnikPanel.cpp
    Source/UI/HamloZastavaPanel.cpp
    Source/UI/HamloShirotaPanel.cpp
    Source/Standalone/ModuleVariant.cpp
    Source/Standalone/RevolutionSample.cpp
    Source/UI/RevolutionSampleBar.cpp
    Source/Standalone/ModulePluginProcessor.cpp
    Source/Standalone/ModulePluginEditor.cpp
    Source/UI/PresetScreen.cpp)
target_include_directories(HamloRevolution_Shared
    PUBLIC Source
    PRIVATE
        "${HAMLO_REVOLUTION_JUCE_SOURCE}/modules"
        "${CMAKE_CURRENT_BINARY_DIR}/juce_binarydata_HamloRevolution_Assets/JuceLibraryCode")
target_compile_definitions(HamloRevolution_Shared
    PUBLIC
        JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)
add_dependencies(HamloRevolution_Shared HamloRevolution_Assets) # BinaryData.h first
target_link_libraries(HamloRevolution_Shared
    PRIVATE
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# --- The plug-in: identity = HPEQ's HamloRevolution module VST3 (BBLB / HmRv / com.hamloprod.hamlorevolution, kind 9)
juce_add_plugin(HamloRevolution
    COMPANY_NAME "HamloProd"
    BUNDLE_ID com.hamloprod.hamlorevolution
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE BBLB
    PLUGIN_CODE HmRv
    VST3_CATEGORIES Fx
    FORMATS VST3
    PRODUCT_NAME "HamloRevolution")
if(WIN32)
    # JUCE's generated resource must follow Info.txt on incremental version bumps.
    get_target_property(revolution_generated_dir HamloRevolution JUCE_GENERATED_SOURCES_DIRECTORY)
    get_target_property(revolution_info_file HamloRevolution JUCE_INFO_FILE)
    add_custom_command(OUTPUT "${revolution_generated_dir}/HamloRevolution_resources.rc"
        APPEND DEPENDS "${revolution_info_file}")
endif()
target_sources(HamloRevolution PRIVATE Source/Standalone/ModulePluginEntry.cpp)
target_compile_definitions(HamloRevolution PRIVATE
    HPEQ_MODULE_KIND=9
    HPEQ_JUCE_DEFAULT_IMAGE_TYPE=SoftwareImageType
    HPEQ_JUCE_DEFAULT_RENDERING_ENGINE=0
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(HamloRevolution
    PRIVATE
        HamloRevolution_Shared
        HamloRevolution_Assets
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_audio_formats
        juce::juce_cryptography
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# --- Tests and the page snapshot ----------------------------------------------------------------------
foreach(tool Tests Snapshot)
    if (tool STREQUAL "Tests")
        add_executable(HamloRevolution_Tests Tests/TestMain.cpp Tests/PluginTests.cpp Tests/RevolutionTests.cpp Tests/LinkTests.cpp Tests/GoldenTests.cpp Tests/LaneTests.cpp Tests/ShapeTests.cpp Tests/ThrowTests.cpp Tests/SpatialTests.cpp Tests/TransitionRecipeTests.cpp Tests/DrumFillSlicerTests.cpp Tests/DrumComposeTests.cpp Tests/DrumPhraseTests.cpp Tests/DrumFillR17Tests.cpp Tests/SimpleTests.cpp Tests/ListenTests.cpp Tests/PresetTests.cpp Tests/GlitchTests.cpp Tests/TransitionTests.cpp Tests/SampleWorkspaceTests.cpp Tests/ShaperTests.cpp Tests/AllocationAudit.cpp
            Source/DSP/LayerSnapshot.cpp Source/Core/FxProjectState.cpp) # HPEQ's slot mapping: the reference of V1
    else()
        add_executable(HamloRevolution_Snapshot Tests/SnapshotMain.cpp)
    endif()
    target_compile_definitions(HamloRevolution_${tool} PRIVATE HPEQ_MODULE_KIND=9 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(HamloRevolution_${tool}
        PRIVATE
            HamloRevolution_Shared
            HamloRevolution_Assets
            juce::juce_audio_utils
            juce::juce_dsp
            juce::juce_audio_formats
            juce::juce_cryptography
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endforeach()
add_test(NAME HamloRevolution_Tests COMMAND HamloRevolution_Tests)

add_executable(HamloRevolution_ImpactLab EXCLUDE_FROM_ALL Tests/ImpactLab.cpp)
target_compile_definitions(HamloRevolution_ImpactLab PRIVATE HPEQ_MODULE_KIND=9 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(HamloRevolution_ImpactLab PRIVATE HamloRevolution_Shared HamloRevolution_Assets juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats juce::juce_cryptography juce::juce_recommended_config_flags)

add_executable(HamloRevolution_SpatialLab EXCLUDE_FROM_ALL Tests/SpatialLab.cpp)
target_compile_definitions(HamloRevolution_SpatialLab PRIVATE HPEQ_MODULE_KIND=9 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(HamloRevolution_SpatialLab PRIVATE HamloRevolution_Shared HamloRevolution_Assets juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats juce::juce_cryptography juce::juce_recommended_config_flags)

add_executable(HamloRevolution_TransitionLab EXCLUDE_FROM_ALL Tests/TransitionLab.cpp)
add_executable(HamloRevolution_DrumFillLab EXCLUDE_FROM_ALL Tests/DrumFillLab.cpp)
add_executable(HamloRevolution_DrumComposeLab EXCLUDE_FROM_ALL Tests/DrumComposeLab.cpp)
add_executable(HamloRevolution_DrumPhraseLab EXCLUDE_FROM_ALL Tests/DrumPhraseLab.cpp)
add_executable(HamloRevolution_DrumFillReferenceLab EXCLUDE_FROM_ALL Tests/DrumFillReferenceLab.cpp)
target_compile_definitions(HamloRevolution_DrumFillReferenceLab PRIVATE HPEQ_MODULE_KIND=9 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(HamloRevolution_DrumFillReferenceLab PRIVATE HamloRevolution_Shared HamloRevolution_Assets juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats juce::juce_cryptography juce::juce_recommended_config_flags)
target_compile_definitions(HamloRevolution_DrumPhraseLab PRIVATE HPEQ_MODULE_KIND=9 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(HamloRevolution_DrumPhraseLab PRIVATE HamloRevolution_Shared HamloRevolution_Assets juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats juce::juce_cryptography juce::juce_recommended_config_flags)
target_compile_definitions(HamloRevolution_DrumComposeLab PRIVATE HPEQ_MODULE_KIND=9 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(HamloRevolution_DrumComposeLab PRIVATE HamloRevolution_Shared HamloRevolution_Assets juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats juce::juce_cryptography juce::juce_recommended_config_flags)
target_compile_definitions(HamloRevolution_DrumFillLab PRIVATE HPEQ_MODULE_KIND=9 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(HamloRevolution_DrumFillLab PRIVATE HamloRevolution_Shared HamloRevolution_Assets juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats juce::juce_cryptography juce::juce_recommended_config_flags)
target_compile_definitions(HamloRevolution_TransitionLab PRIVATE HPEQ_MODULE_KIND=9 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(HamloRevolution_TransitionLab PRIVATE HamloRevolution_Shared HamloRevolution_Assets juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats juce::juce_cryptography juce::juce_recommended_config_flags)

# R19: SHAPER presets rendered offline on a WAV file (docs/SHAPER_HALFTIME.md)
add_executable(HamloRevolution_ShaperRender EXCLUDE_FROM_ALL Tests/ShaperRender.cpp)
target_compile_definitions(HamloRevolution_ShaperRender PRIVATE HPEQ_MODULE_KIND=9 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(HamloRevolution_ShaperRender PRIVATE HamloRevolution_Shared HamloRevolution_Assets juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats juce::juce_cryptography juce::juce_recommended_config_flags)
