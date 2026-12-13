add_executable(native-v2-process-helper
    ProcessTestHelper.cpp
)

target_link_libraries(native-v2-process-helper
    PRIVATE
        Qt6::Core
)

add_executable(native-v2-tests
    DeviceIdentityTest.cpp
    AdbRunnerTest.cpp
    ../core/device/DeviceIdentity.cpp
    ../core/device/DeviceIdentity.h
    ../core/process/AdbRunner.cpp
    ../core/process/AdbRunner.h
    ../core/process/AdbCommand.h
    ../core/process/AdbResult.h
    ../core/process/WindowsJob.cpp
    ../core/process/WindowsJob.h
)

target_include_directories(native-v2-tests
    PRIVATE
        ../core/device
        ../core/process
)

target_link_libraries(native-v2-tests
    PRIVATE
        Qt6::Core
        Qt6::Test
)

add_dependencies(native-v2-tests native-v2-process-helper)

add_test(NAME native-v2-tests COMMAND native-v2-tests)
