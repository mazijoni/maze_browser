add_library(orbit_sessions STATIC
    SessionManager.cpp
)

target_include_directories(orbit_sessions PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(orbit_sessions PUBLIC Qt6::Core)
