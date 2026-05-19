add_library(orbit_storage STATIC
    UpdateCache.cpp
    UpdateMetadata.cpp
)

target_include_directories(orbit_storage PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(orbit_storage PUBLIC
    orbit_common
    Qt6::Core
)
