#pragma once
#include <QAction>
#include <QFrame>
#include <QKeyEvent>
#include <QLineEdit>
#include <QPushButton>
#include <QStringList>
#include <QWidget>

class SuggestionPopup;

class AddressBar : public QWidget {
    Q_OBJECT
public:
    explicit AddressBar(QWidget* parent = nullptr);

    // Primary pane (always shown)
    void setUrl(const QString& url);
    void setLoading(bool loading);
    void setCanGoBack(bool can);
    void setCanGoForward(bool can);
    void focusUrlBar();
    void addToHistory(const QString& url);
    void dismissFocus();  // clear URL bar focus when CEF window steals native focus

    // Secondary pane (split view)
    void setUrl2(const QString& url);
    void setLoading2(bool loading);
    void setCanGoBack2(bool can);
    void setCanGoForward2(bool can);

    // Split-view state — shows/hides the second URL bar
    void setSplitActive(bool active);
    // Update orientation icon (true = horizontal split)
    void setSplitHorizontal(bool horiz);

    void setSidebarPinned(bool pinned);

signals:
    // Primary pane navigation
    void navigate(const QString& url);
    void backRequested();
    void forwardRequested();
    void reloadRequested();
    void stopRequested();
    void homeRequested();
    // Secondary pane navigation
    void navigate2(const QString& url);
    void back2Requested();
    void forward2Requested();
    void reload2Requested();
    void stop2Requested();
    // Controls
    void splitViewToggled();
    void orientToggled();     // toggles split orientation (replaces zen button)
    void newTabRequested();
    void sidebarPinToggled(); // pin/unpin sidebar
    void menuRequested();     // open main menu / settings

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;

private:
    void updateUrlDisplay(bool focused);
    void updateUrlDisplay2(bool focused);
    void updateSecurityIcon();
    void updateSecurityIcon2();

    // Primary pane
    QPushButton* m_back{nullptr};
    QPushButton* m_forward{nullptr};
    QPushButton* m_reload{nullptr};
    QLineEdit*   m_urlBar{nullptr};
    QAction*     m_securityAction{nullptr};
    QAction*     m_clearAction{nullptr};
    SuggestionPopup* m_popup{nullptr};

    // Secondary pane (split view)
    QLineEdit*   m_urlBar2{nullptr};
    QAction*     m_securityAction2{nullptr};
    QAction*     m_clearAction2{nullptr};
    SuggestionPopup* m_popup2{nullptr};
    QFrame*      m_splitSep{nullptr};

    // Controls
    QPushButton* m_sidebarPin{nullptr}; // far-left pin toggle
    QPushButton* m_split{nullptr};
    QPushButton* m_orient{nullptr};    // orientation toggle (was: zen)
    QPushButton* m_extBtn{nullptr};    // extensions
    QFrame*      m_extPanel{nullptr};  // extensions popup panel
    QPushButton* m_menuBtn{nullptr};   // far-right menu

    QStringList  m_history;
    QString      m_fullUrl;
    QString      m_fullUrl2;
    bool         m_loading{false};
    bool         m_loading2{false};
    bool         m_splitActive{false};
    bool         m_splitHoriz{false};
};


