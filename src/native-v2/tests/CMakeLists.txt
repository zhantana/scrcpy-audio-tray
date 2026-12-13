add_executable(native-v2-tests
    DeviceIdentityTest.cpp
    ../core/device/DeviceIdentity.cpp
    ../core/device/DeviceIdentity.h
)

target_include_directories(native-v2-tests
    PRIVATE
        ../core/device
)

target_link_libraries(native-v2-tests
    PRIVATE
        Qt6::Core
        Qt6::Test
)

add_test(NAME native-v2-tests COMMAND native-v2-tests)
