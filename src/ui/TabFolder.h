#pragma once
#include <QColor>
#include <QString>
#include <QWidget>

class QLabel;
class QVBoxLayout;

// A collapsible group header displayed in the sidebar tab list.
// The header shows:   ● [Name]  ▸/▾
// Children (normal TabItem rows) go in m_content.
class TabFolder : public QWidget {
    Q_OBJECT
public:
    explicit TabFolder(int id, const QString& name, const QColor& color,
                       QWidget* parent = nullptr);

    int           id()       const { return m_id; }
    QString       name()     const { return m_name; }
    QColor        color()    const { return m_color; }
    bool          expanded() const { return m_expanded; }
    QWidget*      content()  const { return m_content; }

    void setName(const QString& name);
    void setColor(const QColor& color);
    void setExpanded(bool expanded);
    void setCollapsed(bool collapsed);   // sidebar compact mode: hide header, remove indent
    void addTab(QWidget* tabItem);
    void removeTab(QWidget* tabItem);
    bool isEmpty() const;

signals:
    void expandToggled(bool expanded);
    void renameRequested(int id);
    void colorChangeRequested(int id);
    void deleteRequested(int id);

protected:
    void paintEvent(QPaintEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    bool eventFilter(QObject* obj, QEvent* event) override;

private:
    void updateArrow();

    int          m_id;
    QString      m_name;
    QColor       m_color;
    bool         m_expanded{true};
    bool         m_headerHovered{false};

    QWidget*     m_header{nullptr};
    QLabel*      m_folderIcon{nullptr};
    QLabel*      m_dot{nullptr};
    QLabel*      m_nameLabel{nullptr};
    QWidget*     m_content{nullptr};
    QVBoxLayout* m_contentLayout{nullptr};
};
