add_library(orbit_cef_integration STATIC
    CefBrowserApp.cpp
    CefBrowserClient.cpp
    CefBrowserWidget.cpp
)

target_include_directories(orbit_cef_integration PUBLIC
    ${CMAKE_SOURCE_DIR}/src
    ${CEF_ROOT}
)

target_compile_features(orbit_cef_integration PUBLIC cxx_std_20)

target_link_libraries(orbit_cef_integration PUBLIC
    orbit_common
    Qt6::Core
    Qt6::Widgets
    libcef_dll_wrapper
    ${CEF_LIBCEF_LIBRARY}
)
