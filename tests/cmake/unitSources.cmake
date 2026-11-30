# Library unit tests (tests/src/unit/README.md): is the library correct? One set for every platform, laid out
# like the port conformance suite. Every layer that exists has
#   <layer>/positive/, <layer>/negative/   the tests, the same on every platform
#   <layer>/fixture/common/                the fixture API the tests use
#   <layer>/fixture/specific/${PLATFORM}/  the platform half of the fixture
# Only the ${PLATFORM} half is built. New test files are picked up automatically.
set(UNIT_ROOT "${CMAKE_SOURCE_DIR}/src/unit")
set(UNIT_LAYERS drivers datalink app)

set(UNIT_DIRS "${UNIT_ROOT}")
foreach(layer IN LISTS UNIT_LAYERS)
    if(NOT EXISTS "${UNIT_ROOT}/${layer}")
        continue()
    endif()
    if(NOT EXISTS "${UNIT_ROOT}/${layer}/fixture/specific/${PLATFORM}")
        message(FATAL_ERROR "unit tests: no ${layer} fixture for PLATFORM=${PLATFORM} (${layer}/fixture/specific/${PLATFORM})")
    endif()
    list(APPEND UNIT_DIRS
        "${UNIT_ROOT}/${layer}/positive"
        "${UNIT_ROOT}/${layer}/negative"
        "${UNIT_ROOT}/${layer}/fixture/common"
        "${UNIT_ROOT}/${layer}/fixture/specific/${PLATFORM}"
    )
endforeach()

foreach(testDir IN LISTS UNIT_DIRS)
    file(GLOB testSources CONFIGURE_DEPENDS "${testDir}/*.c")
    list(APPEND TEST_PLATFORM_SOURCES ${testSources})
    list(APPEND TEST_PLATFORM_INCLUDES "${testDir}")
endforeach()
