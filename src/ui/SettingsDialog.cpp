#include "ui/SettingsDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QStackedWidget>
#include <QVBoxLayout>

static QGroupBox* makeGroup(const QString& title, QWidget* parent)
{
    auto* box = new QGroupBox(title, parent);
    box->setObjectName(QStringLiteral("settingsGroup"));
    return box;
}

SettingsDialog::SettingsDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Settings — Maze"));
    setMinimumSize(700, 500);
    resize(740, 540);

    setStyleSheet(QStringLiteral(R"(
        QDialog { background: #1a1a1a; color: #c0c0c0; }
        QWidget#settingsPage { background: #1a1a1a; }

        QListWidget {
            background: #141414;
            border: none;
            color: #a0a0a0;
            font-size: 13px;
            outline: none;
        }
        QListWidget::item { padding: 11px 20px; border: none; }
        QListWidget::item:selected { background: #252525; color: #e0e0e0; }
        QListWidget::item:hover:!selected { background: #1c1c1c; }

        QLabel#settingsTitle {
            color: #e0e0e0;
            font-size: 17px;
            font-weight: 600;
            padding-bottom: 4px;
        }
        QGroupBox#settingsGroup {
            border: 1px solid #2a2a2a;
            border-radius: 6px;
            margin-top: 10px;
            padding: 14px 14px 10px 14px;
            color: #c0c0c0;
            font-size: 13px;
        }
        QGroupBox#settingsGroup::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 8px;
            color: #606060;
            font-size: 10px;
            letter-spacing: 0.8px;
        }
        QLabel { color: #c0c0c0; font-size: 13px; }
        QCheckBox { color: #c0c0c0; font-size: 13px; spacing: 8px; }
        QCheckBox::indicator {
            width: 16px; height: 16px;
            border: 1px solid #484848; border-radius: 3px;
            background: #242424;
        }
        QCheckBox::indicator:checked { background: #4a9eff; border-color: #4a9eff; }
        QCheckBox::indicator:hover { border-color: #606060; }
        QComboBox {
            background: #252525; color: #c0c0c0;
            border: 1px solid #383838; border-radius: 4px;
            padding: 5px 10px; font-size: 13px; min-width: 150px;
        }
        QComboBox:hover { border-color: #505050; }
        QComboBox::drop-down { border: none; width: 24px; }
        QComboBox QAbstractItemView {
            background: #252525; color: #c0c0c0;
            border: 1px solid #383838;
            selection-background-color: #2e2e2e;
        }
        QLineEdit {
            background: #252525; color: #c0c0c0;
            border: 1px solid #383838; border-radius: 4px;
            padding: 5px 10px; font-size: 13px;
        }
        QLineEdit:focus { border-color: #4a9eff; }
        QPushButton#settingsClose {
            background: #2a2a2a; color: #c0c0c0;
            border: 1px solid #404040; border-radius: 4px;
            padding: 7px 22px; font-size: 13px; min-width: 80px;
        }
        QPushButton#settingsClose:hover { background: #333333; color: #e0e0e0; }
        QPushButton#settingsSave {
            background: #4a9eff; color: #ffffff;
            border: none; border-radius: 4px;
            padding: 7px 22px; font-size: 13px; min-width: 80px;
        }
        QPushButton#settingsSave:hover { background: #5aaaff; }
        QFrame#settingsSep { background: #252525; }
        QLabel#shortcutKey {
            background: #252525; border: 1px solid #383838;
            border-radius: 3px; color: #b0b0b0;
            font-size: 12px; padding: 2px 8px;
        }
        QScrollBar:vertical {
            background: transparent; width: 4px; margin: 0;
        }
        QScrollBar::handle:vertical {
            background: #333333; border-radius: 2px; min-height: 20px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
    )"));

    auto* rootLay = new QVBoxLayout(this);
    rootLay->setContentsMargins(0, 0, 0, 0);
    rootLay->setSpacing(0);

    // ── Main row: nav + separator + content ──────────────────────
    auto* mainRow = new QHBoxLayout;
    mainRow->setContentsMargins(0, 0, 0, 0);
    mainRow->setSpacing(0);

    m_nav = new QListWidget(this);
    m_nav->setFixedWidth(175);
    m_nav->setFocusPolicy(Qt::NoFocus);
    for (const QString& cat : {
            QStringLiteral("  Appearance"),
            QStringLiteral("  New Tab"),
            QStringLiteral("  Search"),
            QStringLiteral("  Sidebar"),
            QStringLiteral("  Privacy"),
            QStringLiteral("  Shortcuts"),
        })
        m_nav->addItem(cat);

    mainRow->addWidget(m_nav);

    auto* sep = new QFrame(this);
    sep->setObjectName(QStringLiteral("settingsSep"));
    sep->setFrameShape(QFrame::VLine);
    sep->setFixedWidth(1);
    mainRow->addWidget(sep);

    m_stack = new QStackedWidget(this);
    m_stack->addWidget(buildAppearancePage());
    m_stack->addWidget(buildNewTabPage());
    m_stack->addWidget(buildSearchPage());
    m_stack->addWidget(buildSidebarPage());
    m_stack->addWidget(buildPrivacyPage());
    m_stack->addWidget(buildShortcutsPage());
    mainRow->addWidget(m_stack, 1);

    rootLay->addLayout(mainRow, 1);

    // ── Bottom separator + buttons ────────────────────────────────
    auto* bottomSep = new QFrame(this);
    bottomSep->setObjectName(QStringLiteral("settingsSep"));
    bottomSep->setFrameShape(QFrame::HLine);
    bottomSep->setFixedHeight(1);
    rootLay->addWidget(bottomSep);

    auto* btnRow = new QHBoxLayout;
    btnRow->setContentsMargins(20, 12, 20, 12);
    btnRow->addStretch(1);

    auto* closeBtn = new QPushButton(QStringLiteral("Close"), this);
    closeBtn->setObjectName(QStringLiteral("settingsClose"));
    closeBtn->setFocusPolicy(Qt::NoFocus);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    btnRow->addWidget(closeBtn);

    btnRow->addSpacing(8);

    auto* saveBtn = new QPushButton(QStringLiteral("Save"), this);
    saveBtn->setObjectName(QStringLiteral("settingsSave"));
    saveBtn->setFocusPolicy(Qt::NoFocus);
    connect(saveBtn, &QPushButton::clicked, this, [this]() {
        saveSettings();
        accept();
    });
    btnRow->addWidget(saveBtn);

    rootLay->addLayout(btnRow);

    connect(m_nav, &QListWidget::currentRowChanged, m_stack, &QStackedWidget::setCurrentIndex);
    m_nav->setCurrentRow(0);

    loadSettings();
}

// ── Page builders ─────────────────────────────────────────────────────────────

QWidget* SettingsDialog::buildAppearancePage()
{
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("settingsPage"));
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(28, 24, 28, 24);
    lay->setSpacing(16);

    auto* title = new QLabel(QStringLiteral("Appearance"), page);
    title->setObjectName(QStringLiteral("settingsTitle"));
    lay->addWidget(title);

    auto* group = makeGroup(QStringLiteral("THEME"), page);
    auto* gl = new QVBoxLayout(group);
    gl->setSpacing(12);

    auto* row1 = new QHBoxLayout;
    row1->addWidget(new QLabel(QStringLiteral("Color theme:"), group));
    row1->addStretch(1);
    m_themeCombo = new QComboBox(group);
    m_themeCombo->addItem(QStringLiteral("Dark"),  QStringLiteral("dark"));
    m_themeCombo->addItem(QStringLiteral("Light"), QStringLiteral("light"));
    row1->addWidget(m_themeCombo);
    gl->addLayout(row1);

    auto* row2 = new QHBoxLayout;
    row2->addWidget(new QLabel(QStringLiteral("Font size:"), group));
    row2->addStretch(1);
    m_fontSizeCombo = new QComboBox(group);
    m_fontSizeCombo->addItem(QStringLiteral("Small"),  QStringLiteral("small"));
    m_fontSizeCombo->addItem(QStringLiteral("Medium"), QStringLiteral("medium"));
    m_fontSizeCombo->addItem(QStringLiteral("Large"),  QStringLiteral("large"));
    row2->addWidget(m_fontSizeCombo);
    gl->addLayout(row2);

    m_compactUI = new QCheckBox(QStringLiteral("Use compact layout (smaller UI elements)"), group);
    gl->addWidget(m_compactUI);

    lay->addWidget(group);
    lay->addStretch(1);
    return page;
}

QWidget* SettingsDialog::buildNewTabPage()
{
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("settingsPage"));
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(28, 24, 28, 24);
    lay->setSpacing(16);

    auto* title = new QLabel(QStringLiteral("New Tab"), page);
    title->setObjectName(QStringLiteral("settingsTitle"));
    lay->addWidget(title);

    auto* group = makeGroup(QStringLiteral("NEW TAB PAGE"), page);
    auto* gl = new QVBoxLayout(group);
    gl->setSpacing(10);

    m_showClock      = new QCheckBox(QStringLiteral("Show clock"),                 group);
    m_showQuickLinks = new QCheckBox(QStringLiteral("Show quick access links"),    group);
    m_showSearchBar  = new QCheckBox(QStringLiteral("Show search bar"),            group);
    gl->addWidget(m_showClock);
    gl->addWidget(m_showQuickLinks);
    gl->addWidget(m_showSearchBar);

    lay->addWidget(group);
    lay->addStretch(1);
    return page;
}

QWidget* SettingsDialog::buildSearchPage()
{
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("settingsPage"));
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(28, 24, 28, 24);
    lay->setSpacing(16);

    auto* title = new QLabel(QStringLiteral("Search & Navigation"), page);
    title->setObjectName(QStringLiteral("settingsTitle"));
    lay->addWidget(title);

    // Search engine
    auto* searchGroup = makeGroup(QStringLiteral("SEARCH"), page);
    auto* sgl = new QVBoxLayout(searchGroup);

    auto* engineRow = new QHBoxLayout;
    engineRow->addWidget(new QLabel(QStringLiteral("Default search engine:"), searchGroup));
    engineRow->addStretch(1);
    m_searchEngine = new QComboBox(searchGroup);
    m_searchEngine->addItem(QStringLiteral("Google"),     QStringLiteral("google"));
    m_searchEngine->addItem(QStringLiteral("Bing"),       QStringLiteral("bing"));
    m_searchEngine->addItem(QStringLiteral("DuckDuckGo"), QStringLiteral("duckduckgo"));
    m_searchEngine->addItem(QStringLiteral("Brave"),      QStringLiteral("brave"));
    m_searchEngine->addItem(QStringLiteral("Yahoo"),      QStringLiteral("yahoo"));
    engineRow->addWidget(m_searchEngine);
    sgl->addLayout(engineRow);
    lay->addWidget(searchGroup);

    // Navigation
    auto* navGroup = makeGroup(QStringLiteral("NAVIGATION"), page);
    auto* ngl = new QVBoxLayout(navGroup);
    ngl->setSpacing(12);

    auto* hpRow = new QHBoxLayout;
    hpRow->addWidget(new QLabel(QStringLiteral("Homepage URL:"), navGroup));
    hpRow->addSpacing(12);
    m_homepage = new QLineEdit(navGroup);
    m_homepage->setPlaceholderText(QStringLiteral("https://www.google.com"));
    hpRow->addWidget(m_homepage, 1);
    ngl->addLayout(hpRow);

    m_restoreSession = new QCheckBox(QStringLiteral("Restore previous session on startup"), navGroup);
    ngl->addWidget(m_restoreSession);
    lay->addWidget(navGroup);

    lay->addStretch(1);
    return page;
}

QWidget* SettingsDialog::buildSidebarPage()
{
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("settingsPage"));
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(28, 24, 28, 24);
    lay->setSpacing(16);

    auto* title = new QLabel(QStringLiteral("Sidebar"), page);
    title->setObjectName(QStringLiteral("settingsTitle"));
    lay->addWidget(title);

    auto* group = makeGroup(QStringLiteral("BEHAVIOR"), page);
    auto* gl = new QVBoxLayout(group);
    gl->setSpacing(12);

    m_sidebarPinned = new QCheckBox(QStringLiteral("Pin sidebar open on startup"), group);
    gl->addWidget(m_sidebarPinned);

    auto* delayRow = new QHBoxLayout;
    delayRow->addWidget(new QLabel(QStringLiteral("Hover expand speed:"), group));
    delayRow->addStretch(1);
    m_hoverDelay = new QComboBox(group);
    m_hoverDelay->addItem(QStringLiteral("Fast"),   QStringLiteral("fast"));
    m_hoverDelay->addItem(QStringLiteral("Normal"), QStringLiteral("normal"));
    m_hoverDelay->addItem(QStringLiteral("Slow"),   QStringLiteral("slow"));
    delayRow->addWidget(m_hoverDelay);
    gl->addLayout(delayRow);

    lay->addWidget(group);
    lay->addStretch(1);
    return page;
}

QWidget* SettingsDialog::buildPrivacyPage()
{
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("settingsPage"));
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(28, 24, 28, 24);
    lay->setSpacing(16);

    auto* title = new QLabel(QStringLiteral("Privacy"), page);
    title->setObjectName(QStringLiteral("settingsTitle"));
    lay->addWidget(title);

    auto* group = makeGroup(QStringLiteral("HISTORY"), page);
    auto* gl = new QVBoxLayout(group);
    gl->setSpacing(10);

    m_saveHistory = new QCheckBox(QStringLiteral("Save browsing history"), group);
    m_clearOnExit = new QCheckBox(QStringLiteral("Clear history when browser closes"), group);
    gl->addWidget(m_saveHistory);
    gl->addWidget(m_clearOnExit);

    lay->addWidget(group);
    lay->addStretch(1);
    return page;
}

QWidget* SettingsDialog::buildShortcutsPage()
{
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("settingsPage"));
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(28, 24, 28, 24);
    lay->setSpacing(16);

    auto* title = new QLabel(QStringLiteral("Keyboard Shortcuts"), page);
    title->setObjectName(QStringLiteral("settingsTitle"));
    lay->addWidget(title);

    auto* group = makeGroup(QStringLiteral("SHORTCUTS"), page);
    auto* gl = new QGridLayout(group);
    gl->setSpacing(10);
    gl->setColumnStretch(0, 1);

    auto addRow = [&](int row, const QString& action, const QString& key) {
        auto* a = new QLabel(action, group);
        a->setStyleSheet(QStringLiteral("color:#c0c0c0; font-size:13px;"));
        auto* k = new QLabel(key, group);
        k->setObjectName(QStringLiteral("shortcutKey"));
        gl->addWidget(a, row, 0);
        gl->addWidget(k, row, 1, Qt::AlignRight);
    };

    addRow(0,  QStringLiteral("New Tab"),             QStringLiteral("Ctrl+T"));
    addRow(1,  QStringLiteral("Close Tab"),            QStringLiteral("Ctrl+W"));
    addRow(2,  QStringLiteral("New Window"),           QStringLiteral("Ctrl+N"));
    addRow(3,  QStringLiteral("Focus Address Bar"),    QStringLiteral("Ctrl+L"));
    addRow(4,  QStringLiteral("Command Palette"),      QStringLiteral("Ctrl+K"));
    addRow(5,  QStringLiteral("Toggle Split View"),    QStringLiteral("Ctrl+\\"));
    addRow(6,  QStringLiteral("Toggle Sidebar Pin"),   QStringLiteral("Ctrl+B"));
    addRow(7,  QStringLiteral("Reload Page"),          QStringLiteral("Ctrl+R / F5"));
    addRow(8,  QStringLiteral("Zen Mode"),             QStringLiteral("F11"));
    addRow(9,  QStringLiteral("Next Tab"),             QStringLiteral("Ctrl+Tab"));
    addRow(10, QStringLiteral("Previous Tab"),         QStringLiteral("Ctrl+Shift+Tab"));
    addRow(11, QStringLiteral("Switch to Tab 1–9"),    QStringLiteral("Ctrl+1 … Ctrl+9"));

    lay->addWidget(group);
    lay->addStretch(1);
    return page;
}

// ── Settings persistence ──────────────────────────────────────────────────────

void SettingsDialog::loadSettings()
{
    QSettings s(QStringLiteral("MazeBrowser"), QStringLiteral("Maze"));

    m_themeCombo->setCurrentIndex(
        qMax(0, m_themeCombo->findData(s.value(QStringLiteral("appearance/theme"), QStringLiteral("dark")))));
    m_fontSizeCombo->setCurrentIndex(
        qMax(0, m_fontSizeCombo->findData(s.value(QStringLiteral("appearance/fontSize"), QStringLiteral("medium")))));
    m_compactUI->setChecked(s.value(QStringLiteral("appearance/compact"), false).toBool());

    m_showClock->setChecked(s.value(QStringLiteral("newtab/showClock"),      true).toBool());
    m_showQuickLinks->setChecked(s.value(QStringLiteral("newtab/showQuickLinks"), true).toBool());
    m_showSearchBar->setChecked(s.value(QStringLiteral("newtab/showSearchBar"),  true).toBool());

    m_searchEngine->setCurrentIndex(
        qMax(0, m_searchEngine->findData(s.value(QStringLiteral("search/engine"), QStringLiteral("google")))));
    m_homepage->setText(s.value(QStringLiteral("navigation/homepage"), QString()).toString());
    m_restoreSession->setChecked(s.value(QStringLiteral("navigation/restoreSession"), true).toBool());

    m_sidebarPinned->setChecked(s.value(QStringLiteral("sidebar/alwaysPinned"), false).toBool());
    m_hoverDelay->setCurrentIndex(
        qMax(0, m_hoverDelay->findData(s.value(QStringLiteral("sidebar/hoverDelay"), QStringLiteral("normal")))));

    m_saveHistory->setChecked(s.value(QStringLiteral("privacy/saveHistory"),  true).toBool());
    m_clearOnExit->setChecked(s.value(QStringLiteral("privacy/clearOnExit"),  false).toBool());
}

void SettingsDialog::saveSettings()
{
    QSettings s(QStringLiteral("MazeBrowser"), QStringLiteral("Maze"));

    s.setValue(QStringLiteral("appearance/theme"),    m_themeCombo->currentData());
    s.setValue(QStringLiteral("appearance/fontSize"), m_fontSizeCombo->currentData());
    s.setValue(QStringLiteral("appearance/compact"),  m_compactUI->isChecked());

    s.setValue(QStringLiteral("newtab/showClock"),      m_showClock->isChecked());
    s.setValue(QStringLiteral("newtab/showQuickLinks"), m_showQuickLinks->isChecked());
    s.setValue(QStringLiteral("newtab/showSearchBar"),  m_showSearchBar->isChecked());

    s.setValue(QStringLiteral("search/engine"),             m_searchEngine->currentData());
    s.setValue(QStringLiteral("navigation/homepage"),       m_homepage->text().trimmed());
    s.setValue(QStringLiteral("navigation/restoreSession"), m_restoreSession->isChecked());

    s.setValue(QStringLiteral("sidebar/alwaysPinned"), m_sidebarPinned->isChecked());
    s.setValue(QStringLiteral("sidebar/hoverDelay"),   m_hoverDelay->currentData());

    s.setValue(QStringLiteral("privacy/saveHistory"), m_saveHistory->isChecked());
    s.setValue(QStringLiteral("privacy/clearOnExit"), m_clearOnExit->isChecked());
}
