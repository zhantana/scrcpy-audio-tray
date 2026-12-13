cmake_minimum_required(VERSION 3.28)

project(Qt6Ucrt64Smoke LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.11 REQUIRED COMPONENTS Quick QuickControls2)

qt_standard_project_setup(REQUIRES 6.11)

qt_add_executable(qt6-ucrt64-smoke
    main.cpp
)

qt_add_qml_module(qt6-ucrt64-smoke
    URI Qt6Ucrt64Smoke
    VERSION 1.0
    QML_FILES
        Main.qml
)

target_link_libraries(qt6-ucrt64-smoke
    PRIVATE
        Qt6::Quick
        Qt6::QuickControls2
)
