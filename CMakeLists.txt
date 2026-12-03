cmake_minimum_required(VERSION 3.21)

project(ModularSynth VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick Multimedia)

qt_standard_project_setup(REQUIRES 6.5)

# Het uitvoerbare bestand heet appModularSynth zodat het niet botst met de QML-map ModularSynth.
qt_add_executable(appModularSynth
    src/main.cpp
)

qt_add_qml_module(appModularSynth
    URI ModularSynth
    VERSION 1.0
    QML_FILES
        qml/Main.qml
)

target_link_libraries(appModularSynth PRIVATE Qt6::Quick Qt6::Multimedia)

set_target_properties(appModularSynth PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)
