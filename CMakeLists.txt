# Build configuration for an SKSE plugin.
# The project name drives the name of the .dll, the .ini and the .log file.

cmake_minimum_required(VERSION 3.21)

project(Leetspeak VERSION 1.1.0 LANGUAGES CXX)

set(PLUGIN_AUTHOR "RoseEden" CACHE STRING "Author name baked into the plugin declaration")

# Folder created under the mods folder. Separate from the project name so it can
# carry a space without renaming the files.
set(MOD_FOLDER_NAME "${PROJECT_NAME}" CACHE STRING "Folder name under SKYRIM_MODS_FOLDER")

# Output location, picked up from the environment so this file stays portable.
# Set SKYRIM_FOLDER to a Skyrim Special Edition install, or SKYRIM_MODS_FOLDER
# to the "mods" folder of Mod Organizer 2 or Vortex.
if(DEFINED ENV{SKYRIM_FOLDER} AND IS_DIRECTORY "$ENV{SKYRIM_FOLDER}/Data")
    set(OUTPUT_FOLDER "$ENV{SKYRIM_FOLDER}/Data")
endif()

if(DEFINED ENV{SKYRIM_MODS_FOLDER} AND IS_DIRECTORY "$ENV{SKYRIM_MODS_FOLDER}")
    set(OUTPUT_FOLDER "$ENV{SKYRIM_MODS_FOLDER}/${MOD_FOLDER_NAME}")
endif()

set(BUILD_TESTS OFF CACHE BOOL "" FORCE)

# CommonLibSSE-NG is shared between projects and kept next to the plugin
# directories under the same development folder.
set(
    COMMONLIBSSE_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/../CommonLibSSE-NG"
    CACHE PATH
    "Path to CommonLibSSE-NG"
)

add_subdirectory(
    "${COMMONLIBSSE_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}/commonlibsse-ng"
)

include("${COMMONLIBSSE_DIR}/cmake/CommonLibSSE.cmake")

# Every .cpp under src is compiled. CONFIGURE_DEPENDS re-runs the glob when a
# file is added, so a new source does not need a manual edit here.
file(GLOB_RECURSE PLUGIN_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_commonlibsse_plugin(
    ${PROJECT_NAME}
    AUTHOR ${PLUGIN_AUTHOR}
    SOURCES ${PLUGIN_SOURCES}
)

target_include_directories(${PROJECT_NAME} PRIVATE src)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_precompile_headers(${PROJECT_NAME} PRIVATE src/PCH.h)

target_compile_options(${PROJECT_NAME} PRIVATE /Z7)
target_link_options(${PROJECT_NAME} PRIVATE /DEBUG /OPT:REF /OPT:NOICF)

if(DEFINED OUTPUT_FOLDER)
    set(DLL_FOLDER "${OUTPUT_FOLDER}/SKSE/Plugins")

    message(STATUS "SKSE plugin output folder: ${DLL_FOLDER}")

    add_custom_command(
        TARGET "${PROJECT_NAME}"
        POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${DLL_FOLDER}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:${PROJECT_NAME}>"
            "${DLL_FOLDER}/$<TARGET_FILE_NAME:${PROJECT_NAME}>"
        VERBATIM
    )

    add_custom_command(
        TARGET "${PROJECT_NAME}"
        POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_PDB_FILE:${PROJECT_NAME}>"
            "${DLL_FOLDER}/$<TARGET_PDB_FILE_NAME:${PROJECT_NAME}>"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/package/${PROJECT_NAME}.ini"
            "${DLL_FOLDER}/${PROJECT_NAME}.ini"
        VERBATIM
    )

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${PROJECT_NAME}.ini")
        add_custom_command(
            TARGET "${PROJECT_NAME}"
            POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/${PROJECT_NAME}.ini"
                "${DLL_FOLDER}/${PROJECT_NAME}.ini"
            VERBATIM
        )
    endif()
endif()