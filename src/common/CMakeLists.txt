add_library(orbit_common STATIC
    Version.cpp
    HashVerifier.cpp
    Logger.cpp
)

target_include_directories(orbit_common PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(orbit_common PUBLIC Qt6::Core)
