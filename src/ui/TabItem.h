#pragma once
#include <QPixmap>
#include <QPoint>
#include <QString>
#include <QWidget>

class QContextMenuEvent;
class QEnterEvent;
class QMouseEvent;

class TabItem : public QWidget {
    Q_OBJECT
public:
    explicit TabItem(int tabId, QWidget* parent = nullptr);

    void setTitle(const QString& title);
    void setFavicon(const QString& emoji);
    void setFaviconPixmap(const QPixmap& px);
    void setActive(bool active);
    void setPinned(bool pinned);
    void setCompact(bool compact);
    void setPinnedSquare(bool sq);   // pinned-icon mode: 44×44 fixed square

    [[nodiscard]] bool isActive()       const { return m_active; }
    [[nodiscard]] bool isPinned()       const { return m_pinned; }
    [[nodiscard]] bool isCompact()      const { return m_compact; }
    [[nodiscard]] bool isPinnedSquare() const { return m_pinnedSquare; }
    [[nodiscard]] int  tabId()          const { return m_tabId; }

signals:
    void clicked(int tabId);
    void closeRequested(int tabId);
    void pinRequested(int tabId);
    void unpinRequested(int tabId);
    void folderRequested(int tabId);     // user wants to move this tab to a folder
    void removeFolderRequested(int tabId); // user wants to remove from folder
    void tearOffRequested(int tabId, QPoint globalPos); // drag right → detach to new window
    void dragReorderMoved(int tabId, QPoint globalPos);    // vertical drag in progress
    void dragReorderReleased(int tabId, QPoint globalPos); // vertical drag ended

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void enterEvent(QEnterEvent*) override;
    void leaveEvent(QEvent*) override;
    void contextMenuEvent(QContextMenuEvent*) override;

private:
    void applySize();
    [[nodiscard]] QRect closeBtnRect() const;

    int     m_tabId;
    bool    m_active{false};
    bool    m_pinned{false};
    bool    m_compact{false};
    bool    m_pinnedSquare{false};   // fixed square for pinned grid
    bool    m_hovered{false};
    bool    m_closeHovered{false};
    bool    m_dragging{false};
    bool    m_isDragReorder{false};  // true while vertical reorder drag is active
    bool    m_isTearingOff{false};  // true while horizontal tear-off drag is active
    QPoint  m_dragStartPos;
    QString m_title;
    QPixmap m_faviconPx;
};
