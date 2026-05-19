#include "browser/cef/CefBrowserWidget.h"
#include "common/Logger.h"

#include "include/cef_app.h"
#include "include/cef_browser.h"

#include <QResizeEvent>
#include <QShowEvent>
#include <QSizePolicy>
#include <QTimer>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

CefBrowserWidget::CefBrowserWidget(const QString& initialUrl, QWidget* parent)
    : QWidget(parent)
    , m_events(new CefBrowserClientEvents(this))
    , m_client(new CefBrowserClient(m_events))
    , m_initialUrl(initialUrl)
{
    setAttribute(Qt::WA_NativeWindow);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    connect(m_events, &CefBrowserClientEvents::titleChanged,   this, &CefBrowserWidget::titleChanged);
    connect(m_events, &CefBrowserClientEvents::urlChanged,     this, &CefBrowserWidget::urlChanged);
    connect(m_events, &CefBrowserClientEvents::loadStarted,    this, &CefBrowserWidget::loadStarted);
    connect(m_events, &CefBrowserClientEvents::loadFinished,   this, &CefBrowserWidget::loadFinished);
    connect(m_events, &CefBrowserClientEvents::popupRequested,    this, &CefBrowserWidget::newTabRequested);
    connect(m_events, &CefBrowserClientEvents::downloadUpdated,   this, &CefBrowserWidget::downloadUpdated);
    connect(m_events, &CefBrowserClientEvents::browserCreated, this, [this]() {
        m_browser = m_client->browser();
        m_browserCreated = m_browser != nullptr;
        m_browserCreationStarted = false;
        resizeBrowserWindow();
        LOG_INFO("CefBrowserWidget", "CEF browser embedded in Qt widget.");
    });
    connect(m_events, &CefBrowserClientEvents::browserClosed, this, [this]() {
        m_browser = nullptr;
        m_browserCreated = false;
        m_browserCreationStarted = false;
    });
}

CefBrowserWidget::~CefBrowserWidget() {
    if (m_browser) {
        m_browser->GetHost()->CloseBrowser(true);
        m_browser = nullptr;
    }
}

void CefBrowserWidget::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (!m_browserCreated && !m_browserCreationStarted) {
        createBrowser(m_initialUrl);
    }
}

void CefBrowserWidget::createBrowser(const QString& url) {
    if (m_browserCreated || m_browserCreationStarted) {
        return;
    }

    CefWindowInfo windowInfo;
#ifdef Q_OS_WIN
    ensurePolished();
    const HWND parentHwnd = reinterpret_cast<HWND>(winId());
    if (!parentHwnd) {
        // Native handle not ready yet — defer and retry
        QTimer::singleShot(50, this, [this, url]() { createBrowser(url); });
        return;
    }
    windowInfo.SetAsChild(parentHwnd, CefRect(0, 0, qMax(1, width()), qMax(1, height())));
#endif

    CefBrowserSettings browserSettings;
    browserSettings.javascript = STATE_ENABLED;

    m_browserCreationStarted = true;
    const bool created = CefBrowserHost::CreateBrowser(
        windowInfo,
        m_client,
        CefString((url.isEmpty() ? QStringLiteral("about:blank") : url).toStdString()),
        browserSettings,
        nullptr,
        nullptr);
    if (!created) {
        m_browserCreationStarted = false;
        LOG_ERROR("CefBrowserWidget", "Failed to create the embedded browser.");
    }
}

void CefBrowserWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    resizeBrowserWindow();
}

void CefBrowserWidget::resizeBrowserWindow() {
    if (!m_browser) {
        return;
    }
#ifdef Q_OS_WIN
    const HWND hwnd = m_browser->GetHost()->GetWindowHandle();
    if (hwnd) {
        SetWindowPos(hwnd, nullptr, 0, 0, width(), height(), SWP_NOZORDER | SWP_NOACTIVATE);
    }
#endif
}

void CefBrowserWidget::navigate(const QString& url) {
    m_initialUrl = url;
    if (m_browser && m_browser->GetMainFrame()) {
        m_browser->GetMainFrame()->LoadURL(url.toStdString());
    }
}

void CefBrowserWidget::goBack() {
    if (m_browser && m_browser->CanGoBack()) {
        m_browser->GoBack();
    }
}

void CefBrowserWidget::goForward() {
    if (m_browser && m_browser->CanGoForward()) {
        m_browser->GoForward();
    }
}

void CefBrowserWidget::reload() {
    if (m_browser) {
        m_browser->Reload();
    }
}

void CefBrowserWidget::stopLoad() {
    if (m_browser) {
        m_browser->StopLoad();
    }
}

CefRefPtr<CefBrowser> CefBrowserWidget::browser() const {
    return m_browser;
}
