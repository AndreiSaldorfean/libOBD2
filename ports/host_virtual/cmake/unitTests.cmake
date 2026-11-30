set(TEST_USE_ECU ON) # the app fixture answers with the ECU simulator (ecu/)
set(TEST_ADD_BIN_POST_BUILD OFF)

set(TEST_PLATFORM_SOURCES
    "${CMAKE_SOURCE_DIR}/Unity/src/unity.c"
    "${CMAKE_SOURCE_DIR}/src/unity_output_silent.c"
)
include("${CMAKE_SOURCE_DIR}/cmake/portConformanceSources.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/unitSources.cmake")

# Lets shared test sources (e.g. tests/src/test_vectors) pick their host variant
list(APPEND TEST_PLATFORM_DEFINES PLATFORM_HOST_VIRTUAL)

# VCDio: waveform traces of the virtual K-line (tests/src/ports/host_virtual/uart_trace.c)
add_subdirectory(${CMAKE_SOURCE_DIR}/../libs/VCDio ${CMAKE_BINARY_DIR}/VCDio)
list(APPEND TEST_PLATFORM_LINK_LIBS VCDio)
