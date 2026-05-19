#pragma once
#include <QWidget>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QListWidget;
class QStackedWidget;

class SettingsPage : public QWidget {
    Q_OBJECT
public:
    explicit SettingsPage(QWidget* parent = nullptr);

signals:
    void settingChanged(const QString& key, const QVariant& value);

private:
    void loadSettings();
    void saveSettings();
    void connectAutoSave();

    QWidget* buildAppearancePage();
    QWidget* buildNewTabPage();
    QWidget* buildSearchPage();
    QWidget* buildSidebarPage();
    QWidget* buildPrivacyPage();
    QWidget* buildShortcutsPage();

    QListWidget*    m_nav{nullptr};
    QStackedWidget* m_stack{nullptr};

    // Appearance
    QComboBox* m_themeCombo{nullptr};
    QComboBox* m_fontSizeCombo{nullptr};
    QCheckBox* m_compactUI{nullptr};

    // New Tab
    QCheckBox* m_showClock{nullptr};
    QCheckBox* m_showQuickLinks{nullptr};
    QCheckBox* m_showSearchBar{nullptr};

    // Search
    QComboBox* m_searchEngine{nullptr};
    QLineEdit* m_homepage{nullptr};
    QCheckBox* m_restoreSession{nullptr};

    // Sidebar
    QCheckBox* m_sidebarPinned{nullptr};
    QComboBox* m_hoverDelay{nullptr};

    // Privacy
    QCheckBox* m_saveHistory{nullptr};
    QCheckBox* m_clearOnExit{nullptr};
};
