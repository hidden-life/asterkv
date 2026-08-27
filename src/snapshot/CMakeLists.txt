file(GLOB_RECURSE ASTERKV_SNAPSHOT_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

file(GLOB_RECURSE ASTERKV_SNAPSHOT_PUBLIC_HEADERS CONFIGURE_DEPENDS
        "${PROJECT_SOURCE_DIR}/include/asterkv/snapshot/*.h"
)

add_library(asterkv_snapshot STATIC)

add_library(AsterKV::Snapshot ALIAS asterkv_snapshot)

target_sources(asterkv_snapshot
        PRIVATE
        ${ASTERKV_SNAPSHOT_SOURCES}
        PUBLIC
        FILE_SET publicHeaders
        TYPE HEADERS
        BASE_DIRS "${PROJECT_SOURCE_DIR}/include"
        FILES ${ASTERKV_SNAPSHOT_PUBLIC_HEADERS}
)

target_include_directories(asterkv_snapshot
        PUBLIC
        "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:include>"
)

target_link_libraries(asterkv_snapshot
        PUBLIC
        AsterKV::Core
        AsterKV::Wal
)

asterkvApplyCompilerOptions(asterkv_snapshot)
