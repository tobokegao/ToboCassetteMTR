cmake_minimum_required(VERSION 3.22)
project(ToboCassetteMTR VERSION 0.1.2)

# the C runtime is linked in, so the plugin loads on a PC without the Visual C++ redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_subdirectory(JUCE)

juce_add_plugin(ToboCassetteMTR
    COMPANY_NAME "Tobokegao"
    PLUGIN_MANUFACTURER_CODE Tbkg
    PLUGIN_CODE Tcm1
    COMPANY_WEBSITE "https://github.com/tobokegao/ToboCassetteMTR"
    FORMATS VST3
    PRODUCT_NAME "Tobo Cassette MTR"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Fx EQ
    COPY_PLUGIN_AFTER_BUILD FALSE
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE)
# the panel's pictures, rendered from a 3D model made with Blender
juce_add_binary_data(MtrAssets SOURCES Assets/base.png Assets/column_on.png Assets/switches.png Assets/fader_cap.png
    Assets/cap_red.png Assets/cap_green.png Assets/cap_white.png Assets/cap_blue.png Assets/cap_orange.png)
target_sources(ToboCassetteMTR PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_features(ToboCassetteMTR PRIVATE cxx_std_17)
target_compile_definitions(ToboCassetteMTR PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(ToboCassetteMTR PRIVATE MtrAssets juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# the plugin wrapper without a host (test/proc_test.cpp)
juce_add_console_app(ProcTest PRODUCT_NAME "ProcTest")
target_sources(ProcTest PRIVATE test/proc_test.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_features(ProcTest PRIVATE cxx_std_17)
target_compile_definitions(ProcTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(ProcTest PRIVATE MtrAssets juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)

# draws the panel to PNG files without a host (test/panel_shot.cpp)
juce_add_console_app(PanelShot PRODUCT_NAME "PanelShot")
target_sources(PanelShot PRIVATE test/panel_shot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_features(PanelShot PRIVATE cxx_std_17)
target_compile_definitions(PanelShot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(PanelShot PRIVATE MtrAssets juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
