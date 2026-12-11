######################### Files ##########################
file(
    GLOB_RECURSE
    HEADERS
    CONFIGURE_DEPENDS
    ${CHICANE_EDITOR_INCLUDES_DIR}/*.hpp
)

file(
    GLOB_RECURSE
    SOURCES
    CONFIGURE_DEPENDS
    ${CHICANE_EDITOR_SOURCES_DIR}/*.cpp
)

list(FILTER HEADERS EXCLUDE REGEX "Main\\.hpp$")
list(FILTER SOURCES EXCLUDE REGEX "Main\\.cpp$")

##################### Directories #######################
add_library(${CHICANE_EDITOR_TARGET_NAME} SHARED ${HEADERS} ${SOURCES})

add_library(
    "${NAME}::Editor"

    ALIAS
        ${CHICANE_EDITOR_TARGET_NAME}
)

set_target_properties(
    ${CHICANE_EDITOR_TARGET_NAME}

    PROPERTIES
        OUTPUT_NAME
            "${NAME}Editor"
        POSITION_INDEPENDENT_CODE
            TRUE
        VS_DEBUGGER_WORKING_DIRECTORY
            "${CHICANE_BUILD_DIR}"
        CH_REFLECT_HEADERS
            "${HEADERS}"
        CH_BASE_HEADER_DIR
            "${CHICANE_SOURCES_DIR}"
        CH_SOURCE_HEADER_DIR
            "${CHICANE_EDITOR_SOURCES_DIR}"
)

target_compile_definitions(
    ${CHICANE_EDITOR_TARGET_NAME}

    PRIVATE
        CHICANE_EDITOR_BUILD
)

target_include_directories(
    ${CHICANE_EDITOR_TARGET_NAME}

    PUBLIC
        $<BUILD_INTERFACE:${CHICANE_BUILD_INTERFACE_DIR}>
        $<INSTALL_INTERFACE:${CHICANE_INSTALL_INTERFACE_DIR}>
    PRIVATE
        ${CHICANE_SOURCES_DIR}
)

target_link_libraries(
    ${CHICANE_EDITOR_TARGET_NAME}

    PRIVATE
        Chicane::Runtime
)

CH_ADD_COMPILER(${CHICANE_EDITOR_TARGET_NAME})
CH_GENERATE_REFLECTION(${CHICANE_EDITOR_TARGET_NAME})

######################### Depedencies #########################
add_dependencies(${CHICANE_EDITOR_TARGET_NAME} ${CHICANE_EDITOR_ASSETS_TARGET_NAME})
