add_executable(native-v2-process-helper
    ProcessTestHelper.cpp
)

target_link_libraries(native-v2-process-helper
    PRIVATE
        Qt6::Core
)

if(WIN32)
    set(ADB_FIXTURE_NAME adb.exe)
else()
    set(ADB_FIXTURE_NAME adb)
endif()

add_custom_command(TARGET native-v2-process-helper POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:native-v2-process-helper>
        $<TARGET_FILE_DIR:native-v2-process-helper>/${ADB_FIXTURE_NAME}
    VERBATIM
)

add_executable(native-v2-tests
    AdbRunnerTest.cpp
    ../app/AppController.cpp
    ../app/AppController.h
    ../core/device/DeviceIdentity.cpp
    ../core/device/DeviceIdentity.h
    ../core/device/AdbDeviceRecord.h
    ../core/device/AdbDeviceParser.cpp
    ../core/device/AdbDeviceParser.h
    ../core/device/AdbBinaryInfo.h
    ../core/device/AdbBinaryResolver.cpp
    ../core/device/AdbBinaryResolver.h
    ../core/device/AdbDiscoverySnapshot.h
    ../core/device/AdbDiscoveryCoordinator.cpp
    ../core/device/AdbDiscoveryCoordinator.h
    ../core/device/AdbWirelessOperationCoordinator.cpp
    ../core/device/AdbWirelessOperationCoordinator.h
    ../core/device/AdbWirelessOperationResult.h
    ../core/device/AdbClient.cpp
    ../core/device/AdbClient.h
    ../core/process/AdbRunner.cpp
    ../core/process/AdbRunner.h
    ../core/process/AdbCommand.h
    ../core/process/AdbResult.h
    ../core/process/WindowsProcessRunner.cpp
    ../core/process/WindowsProcessRunner.h
)

target_include_directories(native-v2-tests
    PRIVATE
        ../app
        ../core/device
        ../core/process
)

target_link_libraries(native-v2-tests
    PRIVATE
        Qt6::Core
        Qt6::Network
        Qt6::Test
)

add_dependencies(native-v2-tests native-v2-process-helper)

add_test(NAME native-v2-tests COMMAND native-v2-tests -v1)
set_tests_properties(native-v2-tests PROPERTIES TIMEOUT 20)
