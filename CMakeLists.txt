cmake_minimum_required(VERSION 3.21)

project(ModularSynth VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick Multimedia)
# Optioneel: Qt Serial Port, om de PSoC 6-controller rechtstreeks via zijn COM-poort te lezen.
# Ontbreekt het (of op Android, waar het niet bestaat), dan bouwt de app gewoon zonder.
find_package(Qt6 6.5 QUIET OPTIONAL_COMPONENTS SerialPort)

qt_standard_project_setup(REQUIRES 6.5)

# MIDI-bibliotheek (meegeleverd in thirdparty/)
add_subdirectory(thirdparty/rtmidi)

# De synth-kern (modules, kabels, rack) als aparte bibliotheek, zodat de app en later de tests ze delen.
add_library(synthcore STATIC
    src/synth/Param.h src/synth/Param.cpp
    src/synth/Port.h src/synth/Port.cpp
    src/synth/Module.h src/synth/Module.cpp
    src/synth/Oscillator.h src/synth/Oscillator.cpp
    src/synth/Vco.h src/synth/Vco.cpp
    src/synth/Lfo.h src/synth/Lfo.cpp
    src/synth/Vcf.h src/synth/Vcf.cpp
    src/synth/Vca.h src/synth/Vca.cpp
    src/synth/Envelope.h src/synth/Envelope.cpp
    src/synth/Output.h src/synth/Output.cpp
    src/synth/Cable.h
    src/synth/Rack.h src/synth/Rack.cpp
    src/synth/Noise.h src/synth/Noise.cpp
    src/synth/Mixer.h src/synth/Mixer.cpp
    src/synth/SampleHold.h src/synth/SampleHold.cpp
    src/synth/Clock.h src/synth/Clock.cpp
    src/synth/Sequencer.h src/synth/Sequencer.cpp
    src/synth/RingBuffer.h
    src/synth/Delay.h src/synth/Delay.cpp
    src/synth/ModuleFactory.h src/synth/ModuleFactory.cpp
    src/synth/MidiIn.h src/synth/MidiIn.cpp
    src/synth/MidiParser.h src/synth/MidiParser.cpp
    src/synth/AudioEngine.h src/synth/AudioEngine.cpp
)
target_include_directories(synthcore PUBLIC src)
target_link_libraries(synthcore PUBLIC Qt6::Core Qt6::Multimedia)

# Het uitvoerbare bestand heet appModularSynth zodat het niet botst met de QML-map ModularSynth.
qt_add_executable(appModularSynth
    src/main.cpp
)

qt_add_qml_module(appModularSynth
    URI ModularSynth
    VERSION 1.0
    SOURCES
        src/app/SynthController.h src/app/SynthController.cpp
        src/app/RackModel.h src/app/RackModel.cpp
        src/app/MidiDevice.h src/app/MidiDevice.cpp
        src/app/PatchFile.h src/app/PatchFile.cpp
        src/app/PatchLibrary.h src/app/PatchLibrary.cpp
        src/app/Tutorial.h src/app/Tutorial.cpp
    QML_FILES
        qml/Main.qml
        qml/RackView.qml
        qml/ModulePanel.qml
        qml/Knob.qml
        qml/Jack.qml
        qml/PatchPanel.qml
        qml/TutorialPanel.qml
        qml/PianoKeys.qml
        qml/PanelLayout.js
)
target_include_directories(appModularSynth PRIVATE src src/app)

# De voorbeeldpatches zitten in de app zelf (Qt-resource :/patches/...), zodat ze er altijd zijn
file(GLOB PRESET_PATCHES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/patches/*.patch.json")
qt_add_resources(appModularSynth "presets"
    PREFIX "/patches"
    BASE patches
    FILES ${PRESET_PATCHES}
)

# De lessen van de tutorial (hoofdstukken, stappen en controles)
qt_add_resources(appModularSynth "tutorial"
    PREFIX "/tutorial"
    BASE tutorial
    FILES tutorial/lessons.json
)

target_link_libraries(appModularSynth PRIVATE synthcore rtmidi Qt6::Quick Qt6::Multimedia)

if(TARGET Qt6::SerialPort AND NOT ANDROID)
    target_sources(appModularSynth PRIVATE src/app/SerialMidiDevice.h src/app/SerialMidiDevice.cpp)
    target_link_libraries(appModularSynth PRIVATE Qt6::SerialPort)
    target_compile_definitions(appModularSynth PRIVATE SYNTH_HAS_SERIALPORT)
    message(STATUS "Qt Serial Port gevonden: PSoC 6-controller via COM-poort staat aan")
else()
    message(STATUS "Qt Serial Port niet gevonden: de app bouwt zonder PSoC 6-controller via COM-poort")
endif()

set_target_properties(appModularSynth PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)
