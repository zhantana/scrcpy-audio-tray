cmake_minimum_required(VERSION 3.28)

project(PhoneAudioTrayNative VERSION 3.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

if(WIN32)
    add_compile_definitions(_WIN32_WINNT=0x0A00 WINVER=0x0A00)
endif()

find_package(Qt6 6.12 REQUIRED COMPONENTS Network Quick QuickControls2 Test)

qt_standard_project_setup(REQUIRES 6.12)

qt_add_executable(phone-audio-tray-native
    app/main.cpp
    app/AppController.cpp
    app/AppController.h
    core/device/DeviceIdentity.cpp
    core/device/DeviceIdentity.h
    core/device/AdbDeviceRecord.h
    core/device/AdbDeviceParser.cpp
    core/device/AdbDeviceParser.h
    core/device/AdbBinaryInfo.h
    core/device/AdbBinaryResolver.cpp
    core/device/AdbBinaryResolver.h
    core/device/AdbDiscoverySnapshot.h
    core/device/AdbDiscoveryCoordinator.cpp
    core/device/AdbDiscoveryCoordinator.h
    core/device/AdbWirelessOperationCoordinator.cpp
    core/device/AdbWirelessOperationCoordinator.h
    core/device/AdbWirelessOperationResult.h
    core/device/AdbClient.cpp
    core/device/AdbClient.h
    core/process/AdbRunner.cpp
    core/process/AdbRunner.h
    core/process/AdbCommand.h
    core/process/AdbResult.h
    core/process/WindowsProcessRunner.cpp
    core/process/WindowsProcessRunner.h
)

target_include_directories(phone-audio-tray-native
    PRIVATE
        core/device
        core/process
)

qt_add_qml_module(phone-audio-tray-native
    URI PhoneAudioTrayNative
    VERSION 1.0
    QML_FILES
        qml/Main.qml
)

target_link_libraries(phone-audio-tray-native
    PRIVATE
        Qt6::Network
        Qt6::Quick
        Qt6::QuickControls2
)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
