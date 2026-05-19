#pragma once

#include "browser/cef/CefBrowserClient.h"
#include "include/cef_browser.h"

#include <QWidget>

class CefBrowserWidget : public QWidget {
    Q_OBJECT
public:
    explicit CefBrowserWidget(const QString& initialUrl, QWidget* parent = nullptr);
    ~CefBrowserWidget() override;

    void navigate(const QString& url);
    void goBack();
    void goForward();
    void reload();
    void stopLoad();

    CefRefPtr<CefBrowser> browser() const;

signals:
    void titleChanged(const QString& title);
    void urlChanged(const QString& url);
    void loadStarted();
    void loadFinished(int statusCode);
    void newTabRequested(const QString& url);  // intercepted popup → open as new tab
    void downloadUpdated(const DownloadItem& item);

protected:
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    void createBrowser(const QString& url);
    void resizeBrowserWindow();

    CefBrowserClientEvents* m_events;
    CefRefPtr<CefBrowserClient> m_client;
    CefRefPtr<CefBrowser> m_browser;
    QString m_initialUrl;
    bool m_browserCreated{false};
    bool m_browserCreationStarted{false};
};
