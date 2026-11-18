target_sources(${CMAKE_PROJECT_NAME}
    PRIVATE
        ImageProtocolManager.cc
        ImageProtocolManager.h
        MAVLinkFTP.cc
        MAVLinkFTP.h
        MAVLinkLib.h
        MAVLinkSigning.cc
        MAVLinkSigning.h
        MAVLinkStreamConfig.cc
        MAVLinkStreamConfig.h
        QGCMAVLink.cc
        QGCMAVLink.h
        StatusTextHandler.cc
        StatusTextHandler.h
        SysStatusSensorInfo.cc
        SysStatusSensorInfo.h
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

#===========================================================================#

message(STATUS "Building MAVLink")

# TODO:
# CPMAddPackage(
#     NAME mavlink
#     GITHUB_REPOSITORY ${QGC_MAVLINK_GIT_REPO}
#     GIT_TAG ${QGC_MAVLINK_GIT_TAG}
#     OPTIONS
#         "MAVLINK_DIALECT all"
#         "MAVLINK_VERSION 2.0"
# )

CPMAddPackage(
    NAME mavlink
    GIT_REPOSITORY ${QGC_MAVLINK_GIT_REPO}
    GIT_TAG ${QGC_MAVLINK_GIT_TAG}
)

# For QGC all dialects means common and development. Though use of development mavlink code should be restricted to debug builds only.
target_include_directories(${CMAKE_PROJECT_NAME}
    PRIVATE
        ${mavlink_SOURCE_DIR}
        ${mavlink_SOURCE_DIR}/all
        ${mavlink_SOURCE_DIR}/common
        ${mavlink_SOURCE_DIR}/development
)

# [Brand] A brand layer can add its own messages on top of "all" by setting, in its
# CustomOverrides.cmake:
#   QGC_MAVLINK_DIALECT_DIR  directory holding mavgen output for the extra dialects
#   QGC_MAVLINK_DIALECT      the dialect in there that <mavlink.h> should resolve to
# Only the brand's own dialect folders are committed. Their relative includes
# ("../protocol.h", "../all/all.h") are found through ${mavlink_SOURCE_DIR}/all on
# the include path above, so they share the pinned library's headers.
if(QGC_MAVLINK_DIALECT_DIR)
    if(NOT EXISTS ${QGC_MAVLINK_DIALECT_DIR}/${QGC_MAVLINK_DIALECT}/mavlink.h)
        message(FATAL_ERROR "MAVLink dialect '${QGC_MAVLINK_DIALECT}' not found in ${QGC_MAVLINK_DIALECT_DIR}")
    endif()
    message(STATUS "MAVLink dialect: ${QGC_MAVLINK_DIALECT} (${QGC_MAVLINK_DIALECT_DIR})")
    target_include_directories(${CMAKE_PROJECT_NAME}
        BEFORE PRIVATE
            ${QGC_MAVLINK_DIALECT_DIR}/${QGC_MAVLINK_DIALECT}
            ${QGC_MAVLINK_DIALECT_DIR}
    )
endif()

# if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
#   target_compile_options(comm PRIVATE -Wno-address-of-packed-member)
# endif()

add_subdirectory(LibEvents)
