#pragma once
#include "browser/cef/CefBrowserClient.h"

#include <QFrame>
#include <QMap>
#include <QString>

class QLabel;
class QScrollArea;
class QVBoxLayout;

class DownloadPanel : public QFrame {
    Q_OBJECT
public:
    explicit DownloadPanel(QWidget* parent = nullptr);

    void addOrUpdateDownload(const DownloadItem& item);

    // Call to toggle visibility relative to a button
    void showBelowButton(QWidget* anchorBtn);

private:
    QVBoxLayout* m_listLayout{nullptr};
    QScrollArea* m_scroll{nullptr};
    QWidget*     m_listWidget{nullptr};
    QLabel*      m_emptyLabel{nullptr};

    struct Row {
        QWidget* widget{nullptr};
        QLabel*  nameLabel{nullptr};
        QLabel*  statusLabel{nullptr};
        QFrame*  progressBar{nullptr};
    };
    QMap<QString, Row> m_rows;

    void ensureRow(const QString& id, const QString& filename);
};
