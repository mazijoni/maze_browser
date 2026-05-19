add_library(orbit_ui STATIC
    CommandPalette.cpp
    DownloadPanel.cpp
    Icons.cpp
    SettingsDialog.cpp
    SettingsPage.cpp
    TabItem.cpp
    TabFolder.cpp
    SidebarTabBar.cpp
    AddressBar.cpp
    SuggestionPopup.cpp
    TabManager.cpp
    BrowserWindow.cpp
    resources.qrc
)
target_include_directories(orbit_ui PUBLIC ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/third_party ${CEF_ROOT})
target_link_libraries(orbit_ui PUBLIC
    orbit_cef_integration
    orbit_common
    orbit_sessions
    Qt6::Core
    Qt6::Network
    Qt6::Widgets
)
