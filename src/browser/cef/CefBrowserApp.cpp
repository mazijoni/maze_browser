#include "browser/cef/CefBrowserApp.h"
#include "common/Logger.h"

void CefBrowserApp::OnContextInitialized() {
    LOG_INFO("CefBrowserApp", "CEF browser context initialized.");
}

void CefBrowserApp::OnBeforeCommandLineProcessing(
    const CefString& process_type,
    CefRefPtr<CefCommandLine> command_line)
{
    Q_UNUSED(process_type)
    // Force light color scheme so websites don't render in OS-inherited dark mode.
    // CEF inherits the Windows system color scheme; without this flag, sites that use
    // prefers-color-scheme:dark will render with dark backgrounds.
    command_line->AppendSwitch("force-light-mode");
    // Disable Chromium's automatic forced-dark-mode feature for web content.
    command_line->AppendSwitchWithValue("disable-features", "WebContentsForceDark");
}
