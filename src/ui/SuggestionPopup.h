#pragma once
#include <QStringList>
#include <QWidget>

class QListWidget;
class QListWidgetItem;
class QNetworkAccessManager;

// Floating autocomplete popup shown below the address bar while the user types.
// It is a top-level frameless Qt::Tool window with WA_ShowWithoutActivating so
// the URL bar keeps keyboard focus while this popup is visible.
class SuggestionPopup : public QWidget {
    Q_OBJECT
public:
    explicit SuggestionPopup();

    // Show (or refresh) the popup directly below `anchor`.
    // `query`   – what the user has typed so far
    // `history` – recently visited URLs (caller manages this list)
    void showFor(const QString& query, const QStringList& history, QWidget* anchor);

    // Move the keyboard highlight up (-1) or down (+1).
    // Returns the raw text of the newly highlighted item (empty if none).
    QString moveSelection(int direction);

signals:
    // Emitted when the user clicks or keyboard-confirms a suggestion.
    // `text` is the raw suggestion string (URL or search query).
    void selected(const QString& text);

private:
    void fetchGoogleSuggestions(const QString& query);
    void rebuild(const QString& rawQuery,
                 const QStringList& history,
                 const QStringList& google);
    void onItemPressed(QListWidgetItem* item);

    QListWidget*           m_list{nullptr};
    QNetworkAccessManager* m_net{nullptr};
    QString                m_query;
    QStringList            m_filteredHistory;
    QStringList            m_googleSuggestions;
    int                    m_reqSeq{0};
};
