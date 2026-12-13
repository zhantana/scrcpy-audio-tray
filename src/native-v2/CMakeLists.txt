cmake_minimum_required(VERSION 3.28)

project(PhoneAudioTrayNative VERSION 3.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

find_package(Qt6 6.12 REQUIRED COMPONENTS Quick QuickControls2 Test)

qt_standard_project_setup(REQUIRES 6.12)

qt_add_executable(phone-audio-tray-native
    app/main.cpp
    app/AppController.cpp
    app/AppController.h
    core/device/DeviceIdentity.cpp
    core/device/DeviceIdentity.h
)

qt_add_qml_module(phone-audio-tray-native
    URI PhoneAudioTrayNative
    VERSION 1.0
    QML_FILES
        qml/Main.qml
)

target_link_libraries(phone-audio-tray-native
    PRIVATE
        Qt6::Quick
        Qt6::QuickControls2
)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
