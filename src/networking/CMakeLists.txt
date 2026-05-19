add_library(orbit_networking STATIC
    HttpClient.cpp
    VersionFetcher.cpp
)

target_include_directories(orbit_networking PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(orbit_networking PUBLIC
    orbit_common
    Qt6::Core
    Qt6::Network
)
