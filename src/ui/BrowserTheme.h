#pragma once
#include <QColor>
#include <QString>

namespace BrowserTheme {
    // Neutral dark charcoal palette — minimal accent, no purple
    inline constexpr auto kBgBase              = "#1a1a1a";
    inline constexpr auto kBgSidebar           = "#141414";
    inline constexpr auto kBgTopBar            = "#1a1a1a";
    inline constexpr auto kBgTabHover          = "#252525";
    inline constexpr auto kBgTabActive         = "#2e2e2e";
    inline constexpr auto kTextPrimary         = "#c0c0c0";
    inline constexpr auto kTextTitle           = "#e0e0e0";
    inline constexpr auto kTextMuted           = "#606060";
    inline constexpr auto kAccent              = "#4a9eff";  // subtle blue
    inline constexpr auto kAccentBlue          = "#4a9eff";
    inline constexpr auto kBorder              = "#282828";
    inline constexpr auto kBorderActive        = "#4a9eff";
    inline constexpr auto kBgPinnedSection     = "#111111";

    // Sizes
    inline constexpr int kSidebarWidth          = 220;
    inline constexpr int kSidebarCollapsedWidth = 52;
    inline constexpr int kTopBarHeight          = 42;
    inline constexpr int kTabItemHeight         = 34;
    inline constexpr int kNavBtnSize            = 28;
    inline constexpr int kPinnedTabSize         = 36;
    inline constexpr int kWorkspaceBtnSize      = 28;

    // Full app stylesheet
    inline QString appStyleSheet() {
        return QStringLiteral(R"(
            QMainWindow, QWidget#centralWidget {
                background: #141414;
            }
            QWidget#sidebar {
                background: #141414;
                border-right: 1px solid #1f1f1f;
            }
            QWidget#topBar {
                background: #141414;
                border-bottom: 1px solid #222222;
            }
            QLineEdit#addressBar {
                background: #222222;
                color: #e0e0e0;
                border: 1px solid transparent;
                border-radius: 0;
                padding: 3px 14px;
                font-size: 13px;
                selection-background-color: #4a9eff;
                outline: none;
            }
            QLineEdit#addressBar:focus {
                border: 1px solid transparent;
                background: #262626;
            }
            QPushButton#navBtn {
                background: transparent;
                border: none;
                border-radius: 0;
                padding: 4px;
            }
            QPushButton#navBtn:hover   { background: #2e2e2e; }
            QPushButton#navBtn:pressed { background: #383838; }
            QPushButton#navBtn:disabled { opacity: 0.35; }
            QPushButton#newTabBtn {
                background: #141414;
                color: #606060;
                border: none;
                border-radius: 8px;
                font-size: 13px;
                padding: 0 6px 0 10px;
                text-align: left;
            }
            QPushButton#newTabBtn:hover { color: #b0b0b0; background: #252525; }
            QPushButton#sidebarPinBtn {
                background: transparent;
                border: none;
                border-radius: 0;
                padding: 4px;
            }
            QPushButton#sidebarPinBtn:hover { background: #2e2e2e; }
            QPushButton#sidebarPinBtn[pinned="true"] { background: #1e2f45; }
            QPushButton#menuBtn {
                background: transparent;
                border: none;
                border-radius: 0;
                padding: 4px;
            }
            QPushButton#menuBtn:hover { background: #2e2e2e; }
            QPushButton#splitBtn {
                background: transparent;
                border: none;
                border-radius: 0;
                padding: 4px;
            }
            QPushButton#splitBtn:hover { background: #2e2e2e; }
            QPushButton#splitBtn[active="true"] { background: #2e2e2e; }
            QPushButton#orientBtn {
                background: transparent;
                border: none;
                border-radius: 0;
                padding: 4px;
                opacity: 0.4;
            }
            QPushButton#orientBtn:enabled { opacity: 1; }
            QPushButton#orientBtn:hover { background: #2e2e2e; }
            QPushButton#zenBtn {
                background: transparent;
                border: none;
                border-radius: 0;
                padding: 4px;
            }
            QPushButton#zenBtn:hover { background: #2e2e2e; }
            QLabel#orbitLogo {
                color: #e0e0e0;
                font-size: 14px;
                font-weight: 600;
                padding: 0 4px;
            }
            QLabel#logoIcon { padding: 0; }
            QLabel#sectionLabel {
                color: #505050;
                font-size: 9px;
                padding: 6px 10px 2px 10px;
                letter-spacing: 1px;
            }
            QWidget#pinnedSection {
                background: #111111;
                border-bottom: 1px solid #222222;
            }
            QWidget#workspaceBar {
                background: #111111;
                border-top: 1px solid #222222;
            }
            QPushButton#wsBtn {
                background: transparent;
                color: #606060;
                border: none;
                border-radius: 0;
                font-size: 16px;
                padding: 4px 6px;
                min-height: 26px;
            }
            QPushButton#wsBtn:hover { color: #c0c0c0; background: #252525; }
            QPushButton#wsBtn:checked { color: #e0e0e0; background: #2a2a2a; }
            QPushButton#addWsBtn {
                background: transparent;
                border: none;
                border-radius: 0;
                padding: 2px 4px;
                min-height: 26px;
            }
            QPushButton#addWsBtn:hover { background: #252525; }
            QSplitter::handle { background: #282828; }
            QSplitter::handle:horizontal { width: 1px; }
            QSplitter::handle:hover { background: #4a9eff; }
            QScrollArea { background: transparent; border: none; }
            QScrollBar:vertical {
                background: transparent; width: 4px; margin: 0;
            }
            QScrollBar::handle:vertical {
                background: #333333; border-radius: 2px; min-height: 20px;
            }
            QScrollBar::handle:vertical:hover { background: #4a9eff; }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        )");
    }
}
