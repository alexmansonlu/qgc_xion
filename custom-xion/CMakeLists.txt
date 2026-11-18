message(STATUS "QGC: Xion Control GCS custom build")

# Register XionCorePlugin as the QGC custom plugin class
set_property(DIRECTORY ${CMAKE_SOURCE_DIR}
    APPEND PROPERTY COMPILE_DEFINITIONS
    QGC_CUSTOM_BUILD
    CUSTOMHEADER="XionCorePlugin.h"
    CUSTOMCLASS=XionCorePlugin
)

set(CUSTOM_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/XionCorePlugin.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/XionCorePlugin.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/src/XionEcmController.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/XionEcmController.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/src/AvixGimbalController.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/AvixGimbalController.cc
    # Brand assets under the shared qrc:/brand/ prefix (see brand.qrc)
    ${CMAKE_CURRENT_SOURCE_DIR}/brand.qrc
    # Xion-only QML under qrc:/xion/qml/ (see xion.qrc)
    ${CMAKE_CURRENT_SOURCE_DIR}/xion.qrc
    CACHE INTERNAL "" FORCE
)

set(CUSTOM_INCLUDE_DIRECTORIES
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    CACHE INTERNAL "" FORCE
)
