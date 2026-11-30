# Port conformance suite (tests/src/port_conformance/README.md): the minimal tests that prove a platform works,
# one set for every platform. Every layer has
#   <layer>/positive/, <layer>/negative/   the tests, the same on every platform
#   <layer>/fixture/common/                the fixture API the tests use
#   <layer>/fixture/specific/${PLATFORM}/  the platform half of the fixture
# Only the ${PLATFORM} half is built. New test files are picked up automatically.
set(PORT_CONFORMANCE_ROOT "${CMAKE_SOURCE_DIR}/src/port_conformance")
set(PORT_CONFORMANCE_LAYERS drivers datalink app)

set(PORT_CONFORMANCE_DIRS "${PORT_CONFORMANCE_ROOT}")
foreach(layer IN LISTS PORT_CONFORMANCE_LAYERS)
    if(NOT EXISTS "${PORT_CONFORMANCE_ROOT}/${layer}/fixture/specific/${PLATFORM}")
        message(FATAL_ERROR "port conformance: no ${layer} fixture for PLATFORM=${PLATFORM} (${layer}/fixture/specific/${PLATFORM})")
    endif()
    list(APPEND PORT_CONFORMANCE_DIRS
        "${PORT_CONFORMANCE_ROOT}/${layer}/positive"
        "${PORT_CONFORMANCE_ROOT}/${layer}/negative"
        "${PORT_CONFORMANCE_ROOT}/${layer}/fixture/common"
        "${PORT_CONFORMANCE_ROOT}/${layer}/fixture/specific/${PLATFORM}"
    )
endforeach()

foreach(testDir IN LISTS PORT_CONFORMANCE_DIRS)
    file(GLOB testSources CONFIGURE_DEPENDS "${testDir}/*.c")
    list(APPEND TEST_PLATFORM_SOURCES ${testSources})
    list(APPEND TEST_PLATFORM_INCLUDES "${testDir}")
endforeach()
