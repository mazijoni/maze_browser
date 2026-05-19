#pragma once

#include "include/cef_client.h"
#include "include/cef_display_handler.h"
#include "include/cef_download_handler.h"
#include "include/cef_life_span_handler.h"
#include "include/cef_load_handler.h"
#include "include/cef_request_handler.h"

#include <QObject>
#include <QPointer>
#include <QString>

struct DownloadItem {
    QString id;       // unique string id (from CefDownloadItem::GetId())
    QString filename;
    QString url;
    int percent{0};
    bool complete{false};
    bool canceled{false};
};

class CefBrowserClientEvents : public QObject {
    Q_OBJECT
public:
    explicit CefBrowserClientEvents(QObject* parent = nullptr) : QObject(parent) {}

signals:
    void titleChanged(const QString& title);
    void urlChanged(const QString& url);
    void loadStarted();
    void loadFinished(int httpStatusCode);
    void browserCreated();
    void browserClosed();
    void popupRequested(const QString& url);  // target="_blank" or window.open()
    void downloadUpdated(const DownloadItem& item);
};

class CefBrowserClient : public CefClient,
                         public CefLifeSpanHandler,
                         public CefDisplayHandler,
                         public CefLoadHandler,
                         public CefRequestHandler,
                         public CefDownloadHandler {
public:
    explicit CefBrowserClient(CefBrowserClientEvents* events = nullptr);

    CefRefPtr<CefLifeSpanHandler>  GetLifeSpanHandler()  override { return this; }
    CefRefPtr<CefDisplayHandler>   GetDisplayHandler()   override { return this; }
    CefRefPtr<CefLoadHandler>      GetLoadHandler()      override { return this; }
    CefRefPtr<CefRequestHandler>   GetRequestHandler()   override { return this; }
    CefRefPtr<CefDownloadHandler>  GetDownloadHandler()  override { return this; }

    void OnAfterCreated(CefRefPtr<CefBrowser> browser) override;
    bool DoClose(CefRefPtr<CefBrowser> browser) override;
    void OnBeforeClose(CefRefPtr<CefBrowser> browser) override;
    bool OnBeforePopup(CefRefPtr<CefBrowser> browser,
                       CefRefPtr<CefFrame> frame,
                       int popup_id,
                       const CefString& target_url,
                       const CefString& target_frame_name,
                       CefLifeSpanHandler::WindowOpenDisposition target_disposition,
                       bool user_gesture,
                       const CefPopupFeatures& popupFeatures,
                       CefWindowInfo& windowInfo,
                       CefRefPtr<CefClient>& client,
                       CefBrowserSettings& settings,
                       CefRefPtr<CefDictionaryValue>& extra_info,
                       bool* no_javascript_access) override;

    bool OnOpenURLFromTab(CefRefPtr<CefBrowser> browser,
                          CefRefPtr<CefFrame> frame,
                          const CefString& target_url,
                          CefRequestHandler::WindowOpenDisposition target_disposition,
                          bool user_gesture) override;

    // CefDownloadHandler
    bool OnBeforeDownload(CefRefPtr<CefBrowser> browser,
                          CefRefPtr<CefDownloadItem> download_item,
                          const CefString& suggested_name,
                          CefRefPtr<CefBeforeDownloadCallback> callback) override;
    void OnDownloadUpdated(CefRefPtr<CefBrowser> browser,
                           CefRefPtr<CefDownloadItem> download_item,
                           CefRefPtr<CefDownloadItemCallback> callback) override;

    void OnTitleChange(CefRefPtr<CefBrowser> browser, const CefString& title) override;
    void OnAddressChange(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString& url) override;

    void OnLoadStart(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, TransitionType transition_type) override;
    void OnLoadEnd(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, int httpStatusCode) override;
    void OnLoadError(CefRefPtr<CefBrowser> browser,
                     CefRefPtr<CefFrame> frame,
                     ErrorCode errorCode,
                     const CefString& errorText,
                     const CefString& failedUrl) override;

    CefRefPtr<CefBrowser> browser() const { return m_browser; }

private:
    QPointer<CefBrowserClientEvents> m_events;
    CefRefPtr<CefBrowser> m_browser;

    IMPLEMENT_REFCOUNTING(CefBrowserClient);
};
