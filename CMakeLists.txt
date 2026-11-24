cmake_minimum_required(VERSION 3.24)
project(Empileur VERSION 0.1.0 LANGUAGES C CXX)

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

juce_add_gui_app(Empileur
    PRODUCT_NAME "Empileur"
    COMPANY_NAME "ANKS Labs"
    BUNDLE_ID "com.ankslabs.empileur"
    VERSION 0.1.0)

juce_generate_juce_header(Empileur)

target_sources(Empileur PRIVATE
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

target_include_directories(Empileur PRIVATE
    Source)

target_compile_definitions(Empileur PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:Empileur,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:Empileur,JUCE_VERSION>"
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_USE_FLAC=1
    JUCE_USE_OGGVORBIS=1)

target_link_libraries(Empileur PRIVATE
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
    target_compile_options(Empileur PRIVATE /bigobj /utf-8)
endif()

# Test hors ligne du moteur (facultatif) : cmake -DEMPILEUR_TESTS=ON
option(EMPILEUR_TESTS "Construire le test du moteur" OFF)
if(EMPILEUR_TESTS)
    juce_add_console_app(EmpileurTest PRODUCT_NAME "EmpileurTest")
    juce_generate_juce_header(EmpileurTest)
    target_sources(EmpileurTest PRIVATE
        Tests/EngineTest.cpp
        Source/Model.cpp Source/Library.cpp Source/Stretch.cpp Source/Effects.cpp
        Source/Engine.cpp Source/Generator.cpp Source/Exporter.cpp)
    target_include_directories(EmpileurTest PRIVATE Source)
    target_compile_definitions(EmpileurTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(EmpileurTest PRIVATE signalsmith-stretch
        juce::juce_audio_basics juce::juce_audio_formats juce::juce_audio_devices juce::juce_events
        juce::juce_recommended_config_flags)
endif()
