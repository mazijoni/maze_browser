#pragma once
#include <QDialog>

class QListWidget;
class QStackedWidget;
class QComboBox;
class QCheckBox;
class QLineEdit;

class SettingsDialog : public QDialog {
public:
    explicit SettingsDialog(QWidget* parent = nullptr);

private:
    QWidget* buildAppearancePage();
    QWidget* buildNewTabPage();
    QWidget* buildSearchPage();
    QWidget* buildSidebarPage();
    QWidget* buildPrivacyPage();
    QWidget* buildShortcutsPage();

    void loadSettings();
    void saveSettings();

    QListWidget*    m_nav{nullptr};
    QStackedWidget* m_stack{nullptr};

    // Appearance
    QComboBox*  m_themeCombo{nullptr};
    QComboBox*  m_fontSizeCombo{nullptr};
    QCheckBox*  m_compactUI{nullptr};

    // New Tab
    QCheckBox*  m_showClock{nullptr};
    QCheckBox*  m_showQuickLinks{nullptr};
    QCheckBox*  m_showSearchBar{nullptr};

    // Search & Navigation
    QComboBox*  m_searchEngine{nullptr};
    QLineEdit*  m_homepage{nullptr};
    QCheckBox*  m_restoreSession{nullptr};

    // Sidebar
    QCheckBox*  m_sidebarPinned{nullptr};
    QComboBox*  m_hoverDelay{nullptr};

    // Privacy
    QCheckBox*  m_saveHistory{nullptr};
    QCheckBox*  m_clearOnExit{nullptr};
};
