# FindPSDK.cmake - Locate DJI Payload SDK v3.x
#
# Sets:
#   PSDK_FOUND
#   PSDK_INCLUDE_DIRS
#   PSDK_LIBRARIES

find_path(PSDK_INCLUDE_DIR
    NAMES dji_typedef.h
    PATHS
        ${CMAKE_SOURCE_DIR}/third_party/psdk/psdk_lib/include
        /opt/dji/psdk/include
        $ENV{PSDK_ROOT}/psdk_lib/include
    PATH_SUFFIXES psdk_lib/include
)

find_library(PSDK_LIBRARY
    NAMES payloadsdk dji_sdk
    PATHS
        ${CMAKE_SOURCE_DIR}/third_party/psdk/build
        /opt/dji/psdk/lib
        $ENV{PSDK_ROOT}/build/lib
    PATH_SUFFIXES lib
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(PSDK
    REQUIRED_VARS PSDK_LIBRARY PSDK_INCLUDE_DIR
)

if(PSDK_FOUND)
    set(PSDK_LIBRARIES ${PSDK_LIBRARY})
    set(PSDK_INCLUDE_DIRS ${PSDK_INCLUDE_DIR})
    if(NOT TARGET PSDK::PSDK)
        add_library(PSDK::PSDK UNKNOWN IMPORTED)
        set_target_properties(PSDK::PSDK PROPERTIES
            IMPORTED_LOCATION "${PSDK_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${PSDK_INCLUDE_DIR}"
        )
    endif()
endif()
