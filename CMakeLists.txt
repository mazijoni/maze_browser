cmake_minimum_required(VERSION 3.21)
project(OrbitAutoUpdate LANGUAGES CXX)

# ── Version & update URL (read from repo-root files) ─────────────────────────
file(READ "${CMAKE_SOURCE_DIR}/VERSION" ORBIT_VERSION)
string(STRIP "${ORBIT_VERSION}" ORBIT_VERSION)

# Parse release.cfg for UPDATE_URL
set(ORBIT_UPDATE_URL "")
if(EXISTS "${CMAKE_SOURCE_DIR}/release.cfg")
    file(READ "${CMAKE_SOURCE_DIR}/release.cfg" _release_cfg)
    string(REGEX MATCH "UPDATE_URL=([^\n\r]+)" _m "${_release_cfg}")
    if(CMAKE_MATCH_1)
        string(STRIP "${CMAKE_MATCH_1}" ORBIT_UPDATE_URL)
    endif()
endif()
message(STATUS "Orbit version : ${ORBIT_VERSION}")
message(STATUS "Update URL    : ${ORBIT_UPDATE_URL}")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_SUPPRESS_REGENERATION ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Network Concurrent Widgets)

# CEF setup
set(CEF_ROOT "${CMAKE_SOURCE_DIR}/third_party/cef" CACHE PATH "Path to CEF binary distribution")
if(MINGW)
    find_program(GENDEF_EXECUTABLE gendef REQUIRED)
    find_program(DLLTOOL_EXECUTABLE dlltool REQUIRED)
    if(EXISTS "${CEF_ROOT}/Release/libcef.dll" AND NOT EXISTS "${CEF_ROOT}/Release/libcef.dll.a")
        execute_process(
            COMMAND "${GENDEF_EXECUTABLE}" libcef.dll
            WORKING_DIRECTORY "${CEF_ROOT}/Release"
            RESULT_VARIABLE GENDEF_RESULT
        )
        if(NOT GENDEF_RESULT EQUAL 0)
            message(FATAL_ERROR "Failed to generate libcef.def for MinGW linkage.")
        endif()
        execute_process(
            COMMAND "${DLLTOOL_EXECUTABLE}" -d libcef.def -D libcef.dll -l libcef.dll.a
            WORKING_DIRECTORY "${CEF_ROOT}/Release"
            RESULT_VARIABLE DLLTOOL_RESULT
        )
        if(NOT DLLTOOL_RESULT EQUAL 0)
            message(FATAL_ERROR "Failed to generate libcef.dll.a for MinGW linkage.")
        endif()
    endif()
    set(CEF_LIBCEF_LIBRARY "${CEF_ROOT}/Release/libcef.dll.a")
else()
    set(CEF_LIBCEF_LIBRARY "${CEF_ROOT}/Release/libcef.lib")
endif()
list(APPEND CMAKE_MODULE_PATH "${CEF_ROOT}/cmake")
find_package(CEF REQUIRED)
if(MINGW)
    set(CEF_COMPILER_FLAGS)
    set(CEF_COMPILER_FLAGS_DEBUG)
    set(CEF_COMPILER_FLAGS_RELEASE)
    set(CEF_C_COMPILER_FLAGS)
    set(CEF_C_COMPILER_FLAGS_DEBUG)
    set(CEF_C_COMPILER_FLAGS_RELEASE)
    set(CEF_CXX_COMPILER_FLAGS -fno-rtti -Wno-unused-parameter -Wno-switch -Wno-sign-compare -Wno-invalid-offsetof)
    set(CEF_CXX_COMPILER_FLAGS_DEBUG)
    set(CEF_CXX_COMPILER_FLAGS_RELEASE)
    set(CEF_LINKER_FLAGS)
    set(CEF_LINKER_FLAGS_DEBUG)
    set(CEF_LINKER_FLAGS_RELEASE)
endif()
add_subdirectory(${CEF_LIBCEF_DLL_WRAPPER_PATH} libcef_dll_wrapper)

add_subdirectory(src/common)
add_subdirectory(src/networking)
add_subdirectory(src/storage)
add_subdirectory(src/sessions)
add_subdirectory(src/browser)
add_subdirectory(src/browser/cef)
add_subdirectory(src/ui)
add_subdirectory(src/updater)

add_executable(orbit_browser WIN32
    src/browser/UpdateManager.cpp
    src/app.rc
)

target_include_directories(orbit_browser PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_compile_definitions(orbit_browser PRIVATE
    ORBIT_VERSION="${ORBIT_VERSION}"
    ORBIT_UPDATE_URL="${ORBIT_UPDATE_URL}"
)
target_link_libraries(orbit_browser PRIVATE
    orbit_browser_module
    orbit_cef_integration
    orbit_ui
    orbit_common
    orbit_networking
    orbit_storage
    orbit_sessions
    Qt6::Core
    Qt6::Network
    Qt6::Widgets
    libcef_dll_wrapper
)

add_executable(orbit_updater
    src/updater/main.cpp
)

target_include_directories(orbit_updater PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(orbit_updater PRIVATE
    orbit_updater_module
    orbit_common
    orbit_storage
    orbit_sessions
    Qt6::Core
    Qt6::Concurrent
)
