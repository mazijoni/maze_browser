add_library(orbit_updater_module STATIC
    UpdaterApp.cpp
    FileReplacer.cpp
    ProcessWatcher.cpp
)

target_include_directories(orbit_updater_module PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(orbit_updater_module PUBLIC
    orbit_common
    orbit_storage
    orbit_sessions
    Qt6::Core
    Qt6::Concurrent
)
