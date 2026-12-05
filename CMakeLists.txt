cmake_minimum_required(VERSION 3.24)
project(Stacker VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Les dépendances sont téléchargées automatiquement au premier "cmake".
# Pour utiliser des copies locales : -DFETCHCONTENT_SOURCE_DIR_JUCE=chemin, etc.
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.6
    GIT_SHALLOW ON)
FetchContent_Declare(signalsmith_linear
    GIT_REPOSITORY https://github.com/Signalsmith-Audio/linear.git
    GIT_TAG 0.6.6
    GIT_SHALLOW ON)
FetchContent_Declare(signalsmith_stretch
    GIT_REPOSITORY https://github.com/Signalsmith-Audio/signalsmith-stretch.git
    GIT_TAG main
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE signalsmith_linear signalsmith_stretch)

juce_add_gui_app(Stacker
    PRODUCT_NAME "Stacker"
    COMPANY_NAME "ANKS Labs"
    BUNDLE_ID "com.ankslabs.stacker"
    VERSION 0.2.0)

juce_generate_juce_header(Stacker)

target_sources(Stacker PRIVATE
    Source/Main.cpp
    Source/Model.cpp
    Source/Library.cpp
    Source/Stretch.cpp
    Source/Effects.cpp
    Source/Engine.cpp
    Source/Generator.cpp
    Source/Exporter.cpp
    Source/UI/Theme.cpp
    Source/UI/TopBar.cpp
    Source/UI/LibraryPanel.cpp
    Source/UI/StackPage.cpp
    Source/UI/SequencerPage.cpp
    Source/UI/BlocksPage.cpp
    Source/UI/MainComponent.cpp)

target_include_directories(Stacker PRIVATE
    Source)

target_compile_definitions(Stacker PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:Stacker,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:Stacker,JUCE_VERSION>"
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_USE_FLAC=1
    JUCE_USE_OGGVORBIS=1)

target_link_libraries(Stacker PRIVATE
    signalsmith-stretch
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_utils
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

if(MSVC)
    target_compile_options(Stacker PRIVATE /bigobj /utf-8)
endif()

# Test hors ligne du moteur (facultatif) : cmake -DSTACKER_TESTS=ON
option(STACKER_TESTS "Construire le test du moteur" OFF)
if(STACKER_TESTS)
    juce_add_console_app(StackerTest PRODUCT_NAME "StackerTest")
    juce_generate_juce_header(StackerTest)
    target_sources(StackerTest PRIVATE
        Tests/EngineTest.cpp
        Source/Model.cpp Source/Library.cpp Source/Stretch.cpp Source/Effects.cpp
        Source/Engine.cpp Source/Generator.cpp Source/Exporter.cpp)
    target_include_directories(StackerTest PRIVATE Source)
    target_compile_definitions(StackerTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(StackerTest PRIVATE signalsmith-stretch
        juce::juce_audio_basics juce::juce_audio_formats juce::juce_audio_devices juce::juce_events
        juce::juce_recommended_config_flags)
endif()
