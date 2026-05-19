#include "browser/cef/CefBrowserClient.h"
#include "common/Logger.h"

#include "include/cef_download_item.h"

#include <QStandardPaths>

CefBrowserClient::CefBrowserClient(CefBrowserClientEvents* events)
    : m_events(events) {}

void CefBrowserClient::OnAfterCreated(CefRefPtr<CefBrowser> browser) {
    m_browser = browser;
    LOG_INFO("CefBrowserClient", "Browser instance created.");
    if (m_events) {
        emit m_events->browserCreated();
    }
}

bool CefBrowserClient::DoClose(CefRefPtr<CefBrowser> browser) {
    Q_UNUSED(browser)
    return false;
}

void CefBrowserClient::OnBeforeClose(CefRefPtr<CefBrowser> browser) {
    Q_UNUSED(browser)
    m_browser = nullptr;
    LOG_INFO("CefBrowserClient", "Browser instance closed.");
    if (m_events) {
        emit m_events->browserClosed();
    }
}

void CefBrowserClient::OnTitleChange(CefRefPtr<CefBrowser> browser, const CefString& title) {
    Q_UNUSED(browser)
    if (m_events) {
        emit m_events->titleChanged(QString::fromStdString(title.ToString()));
    }
}

void CefBrowserClient::OnAddressChange(CefRefPtr<CefBrowser> browser,
                                       CefRefPtr<CefFrame> frame,
                                       const CefString& url) {
    Q_UNUSED(browser)
    if (m_events && frame && frame->IsMain()) {
        emit m_events->urlChanged(QString::fromStdString(url.ToString()));
    }
}

void CefBrowserClient::OnLoadStart(CefRefPtr<CefBrowser>, CefRefPtr<CefFrame> frame, TransitionType) {
    if (m_events && frame && frame->IsMain()) {
        emit m_events->loadStarted();
    }
}

void CefBrowserClient::OnLoadEnd(CefRefPtr<CefBrowser>, CefRefPtr<CefFrame> frame, int httpStatusCode) {
    if (m_events && frame && frame->IsMain()) {
        emit m_events->loadFinished(httpStatusCode);
    }
}

bool CefBrowserClient::OnBeforePopup(
    CefRefPtr<CefBrowser> /*browser*/,
    CefRefPtr<CefFrame>   /*frame*/,
    int /*popup_id*/,
    const CefString& target_url,
    const CefString& /*target_frame_name*/,
    CefLifeSpanHandler::WindowOpenDisposition /*target_disposition*/,
    bool /*user_gesture*/,
    const CefPopupFeatures& /*popupFeatures*/,
    CefWindowInfo& /*windowInfo*/,
    CefRefPtr<CefClient>& /*client*/,
    CefBrowserSettings& /*settings*/,
    CefRefPtr<CefDictionaryValue>& /*extra_info*/,
    bool* /*no_javascript_access*/)
{
    // Intercept all popup/new-tab requests: route them to our tab system
    if (m_events) {
        const QString url = QString::fromStdString(target_url.ToString());
        emit m_events->popupRequested(url.isEmpty() ? QStringLiteral("about:blank") : url);
    }
    return true;  // true = cancel the native CEF popup window
}

bool CefBrowserClient::OnOpenURLFromTab(
    CefRefPtr<CefBrowser> /*browser*/,
    CefRefPtr<CefFrame>   /*frame*/,
    const CefString& target_url,
    CefRequestHandler::WindowOpenDisposition target_disposition,
    bool /*user_gesture*/)
{
    if (target_disposition == CEF_WOD_NEW_FOREGROUND_TAB ||
        target_disposition == CEF_WOD_NEW_BACKGROUND_TAB ||
        target_disposition == CEF_WOD_NEW_POPUP ||
        target_disposition == CEF_WOD_NEW_WINDOW)
    {
        if (m_events) {
            const QString url = QString::fromStdString(target_url.ToString());
            emit m_events->popupRequested(url.isEmpty() ? QStringLiteral("about:blank") : url);
        }
        return true;  // true = handled; CEF won't open a new native window
    }
    return false;
}

bool CefBrowserClient::OnBeforeDownload(
    CefRefPtr<CefBrowser> /*browser*/,
    CefRefPtr<CefDownloadItem> download_item,
    const CefString& suggested_name,
    CefRefPtr<CefBeforeDownloadCallback> callback)
{
    const QString downloadsDir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    const QString savePath = downloadsDir + QStringLiteral("/") +
                             QString::fromStdString(suggested_name.ToString());
    callback->Continue(savePath.toStdString(), false);  // false = don't show native save dialog

    if (m_events) {
        DownloadItem di;
        di.id       = QString::number(download_item->GetId());
        di.filename = QString::fromStdString(suggested_name.ToString());
        di.url      = QString::fromStdString(download_item->GetURL().ToString());
        di.percent  = 0;
        emit m_events->downloadUpdated(di);
    }
    return true;
}

void CefBrowserClient::OnDownloadUpdated(
    CefRefPtr<CefBrowser> /*browser*/,
    CefRefPtr<CefDownloadItem> download_item,
    CefRefPtr<CefDownloadItemCallback> /*callback*/)
{
    if (!m_events) return;
    DownloadItem di;
    di.id       = QString::number(download_item->GetId());
    di.filename = QString::fromStdString(download_item->GetSuggestedFileName().ToString());
    di.url      = QString::fromStdString(download_item->GetURL().ToString());
    di.percent  = download_item->GetPercentComplete();
    di.complete = download_item->IsComplete();
    di.canceled = download_item->IsCanceled();
    emit m_events->downloadUpdated(di);
}

void CefBrowserClient::OnLoadError(CefRefPtr<CefBrowser>,
                                   CefRefPtr<CefFrame> frame,
                                   ErrorCode errorCode,
                                   const CefString& errorText,
                                   const CefString& failedUrl) {
    if (frame && frame->IsMain()) {
        LOG_WARNING("CefBrowserClient",
                    QString("Load error %1 on %2: %3")
                        .arg(static_cast<int>(errorCode))
                        .arg(QString::fromStdString(failedUrl.ToString()))
                        .arg(QString::fromStdString(errorText.ToString())));
    }
}
