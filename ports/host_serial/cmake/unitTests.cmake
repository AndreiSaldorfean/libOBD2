# host_serial runs the unit tests on the x86 host against a real ECU (a car) through a USB K-line adapter
# on $LIBOBD2_SERIAL_PORT (default /dev/ttyUSB0). The run stops before the first test without an adapter.
set(TEST_USE_ECU OFF) # the car is the ECU
set(TEST_ADD_BIN_POST_BUILD OFF)

set(TEST_PLATFORM_SOURCES
    "${CMAKE_SOURCE_DIR}/Unity/src/unity.c"
    "${CMAKE_SOURCE_DIR}/src/unity_output_silent.c"
)
include("${CMAKE_SOURCE_DIR}/cmake/portConformanceSources.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/unitSources.cmake")

list(APPEND TEST_PLATFORM_DEFINES PLATFORM_HOST_SERIAL)

# libserialport, used by the UART port (ports/host_serial/libobd2_uart_port.c)
include("${CMAKE_SOURCE_DIR}/../ports/host_serial/cmake/libserialport.cmake")
list(APPEND TEST_PLATFORM_LINK_LIBS serialport)
