add_library(orbit_browser_module STATIC
    UpdateChecker.cpp
    UpdateDownloader.cpp
)

target_include_directories(orbit_browser_module PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(orbit_browser_module PUBLIC
    orbit_common
    orbit_networking
    orbit_storage
    orbit_sessions
    Qt6::Core
    Qt6::Network
)
