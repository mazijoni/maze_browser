#include "ui/SidebarTabBar.h"

#include "ui/BrowserTheme.h"
#include "ui/Icons.h"
#include "ui/MIcons.h"
#include "ui/TabFolder.h"
#include "ui/TabItem.h"

#include <algorithm>
#include <QCursor>
#include <QEnterEvent>
#include <QGridLayout>
#include <QResizeEvent>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>

SidebarTabBar::SidebarTabBar(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("sidebar"));
    setMinimumWidth(0);
    setMaximumWidth(BrowserTheme::kSidebarWidth);

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // ── Pinned tabs grid (no label, always-visible square icons) ─
    m_pinnedSection = new QWidget(this);
    m_pinnedSection->setObjectName(QStringLiteral("pinnedSection"));
    m_pinnedLayout = new QGridLayout(m_pinnedSection);
    m_pinnedLayout->setContentsMargins(6, 4, 6, 4);
    m_pinnedLayout->setSpacing(4);
    m_pinnedSection->hide();
    rootLayout->addWidget(m_pinnedSection);

    // ── Scrollable tab list ───────────────────────────────────────
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_scrollContent = new QWidget(m_scrollArea);
    // Explicit background so transparent TabItems blend cleanly (no dark-box artifact)
    m_scrollContent->setAutoFillBackground(true);
    {
        QPalette pal = m_scrollContent->palette();
        pal.setColor(QPalette::Window, QColor(0x14, 0x14, 0x14));
        m_scrollContent->setPalette(pal);
    }
    m_tabLayout = new QVBoxLayout(m_scrollContent);
    m_tabLayout->setContentsMargins(6, 4, 6, 4);
    m_tabLayout->setSpacing(2);
    m_tabLayout->setAlignment(Qt::AlignTop);

    // ── New tab button — lives inside the scroll area, after the last tab ──
    m_newTabWrap = new QWidget(m_scrollContent);
    m_newTabWrap->setObjectName(QStringLiteral("newTabWrap"));
    {
        auto* wrapLay = new QHBoxLayout(m_newTabWrap);
        wrapLay->setContentsMargins(0, 0, 0, 0);
        wrapLay->setSpacing(0);

        m_newTabBtn = new QPushButton(m_newTabWrap);
        m_newTabBtn->setObjectName(QStringLiteral("newTabBtn"));
        m_newTabBtn->setIcon(Icons::newTab());
        m_newTabBtn->setIconSize(QSize(16, 16));
        m_newTabBtn->setText(QStringLiteral("New Tab"));
        m_newTabBtn->setFixedHeight(BrowserTheme::kTabItemHeight);
        m_newTabBtn->setToolTip(QStringLiteral("New tab (Ctrl+T)"));
        m_newTabBtn->setCursor(Qt::PointingHandCursor);
        m_newTabBtn->setFocusPolicy(Qt::NoFocus);
        connect(m_newTabBtn, &QPushButton::clicked, this, &SidebarTabBar::newTabRequested);
        wrapLay->addWidget(m_newTabBtn);
    }
    // Add button first; tabs are always inserted BEFORE it
    m_tabLayout->addWidget(m_newTabWrap);
    m_tabLayout->addStretch();

    m_scrollArea->setWidget(m_scrollContent);
    rootLayout->addWidget(m_scrollArea, 1);

    // Drop indicator — thin line shown between items during drag
    m_dropIndicator = new QWidget(m_scrollContent);
    m_dropIndicator->setFixedHeight(2);
    m_dropIndicator->setStyleSheet(QStringLiteral("background: #4a9eff; border-radius: 1px;"));
    m_dropIndicator->hide();

    // ── Bottom bar: Downloads (left) | workspace buttons | + (right) ──
    m_workspaceBar = new QWidget(this);
    m_workspaceBar->setObjectName(QStringLiteral("workspaceBar"));
    m_workspaceBar->setFixedHeight(40);
    m_workspaceBarLayout = new QHBoxLayout(m_workspaceBar);
    m_workspaceBarLayout->setContentsMargins(6, 4, 6, 4);
    m_workspaceBarLayout->setSpacing(3);

    // Downloads button (left, disabled until implemented)
    m_downloadsBtn = new QPushButton(this);
    m_downloadsBtn->setObjectName(QStringLiteral("wsBtn"));
    m_downloadsBtn->setIcon(Icons::download());
    m_downloadsBtn->setIconSize(QSize(18, 18));
    m_downloadsBtn->setToolTip(QStringLiteral("Downloads"));
    m_downloadsBtn->setFixedSize(28, 28);
    m_downloadsBtn->setCursor(Qt::PointingHandCursor);
    m_downloadsBtn->setFocusPolicy(Qt::NoFocus);
    m_downloadsBtn->setEnabled(false);
    m_workspaceBarLayout->addWidget(m_downloadsBtn);

    // Workspace buttons are inserted here by addWorkspace()
    // Stretch pushes workspace buttons against the downloads icon; + is always at right
    m_workspaceBarLayout->addStretch(1);

    // "+" button — opens menu to create folders/workspaces/incognito
    m_addWsBtn = new QPushButton(this);
    m_addWsBtn->setObjectName(QStringLiteral("addWsBtn"));
    m_addWsBtn->setText(QStringLiteral("+"));
    m_addWsBtn->setToolTip(QStringLiteral("New…"));
    m_addWsBtn->setFixedSize(28, 28);
    m_addWsBtn->setCursor(Qt::PointingHandCursor);
    m_addWsBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_addWsBtn, &QPushButton::clicked, this, &SidebarTabBar::showAddWorkspaceDialog);
    m_workspaceBarLayout->addWidget(m_addWsBtn);

    rootLayout->addWidget(m_workspaceBar);

    // ── Slide animation ───────────────────────────────────────────
    m_anim = new QPropertyAnimation(this, "sidebarW", this);
    m_anim->setDuration(180);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_anim, &QPropertyAnimation::finished, this, &SidebarTabBar::rebuildPinnedList);

    // Start collapsed — workspaces are added by BrowserWindow from session
    m_collapsed = true;
    setFixedWidth(BrowserTheme::kSidebarCollapsedWidth);
}

// ── Tab management ────────────────────────────────────────────────────────────

void SidebarTabBar::addTab(int tabId, const QString& title, int workspaceId)
{
    if (m_items.contains(tabId)) {
        setTabTitle(tabId, title);
        return;
    }

    auto* item = new TabItem(tabId, m_scrollContent);
    item->setTitle(title);
    item->setCompact(m_collapsed);
    connect(item, &TabItem::clicked,        this, &SidebarTabBar::tabSelected);
    connect(item, &TabItem::closeRequested, this, &SidebarTabBar::tabCloseRequested);
    connect(item, &TabItem::pinRequested,   this, &SidebarTabBar::tabPinRequested);
    connect(item, &TabItem::unpinRequested, this, &SidebarTabBar::tabUnpinRequested);
    connect(item, &TabItem::folderRequested, this, [this](int tabId) {
        // Build a menu listing existing folders + "New Folder"
        QMenu menu(this);
        for (auto* f : m_folders) {
            auto* act = menu.addAction(f->name());
            const int fid = f->id();
            connect(act, &QAction::triggered, this, [this, tabId, fid]() {
                addTabToFolder(tabId, fid);
            });
        }
        menu.addSeparator();
        auto* newAct = menu.addAction(QStringLiteral("New Folder"));
        connect(newAct, &QAction::triggered, this, [this, tabId]() {
            const int fid = addFolder(QStringLiteral("New Folder"), QColor(0x4a, 0x9e, 0xff));
            addTabToFolder(tabId, fid);
        });
        menu.exec(QCursor::pos());
    });
    connect(item, &TabItem::removeFolderRequested, this, [this](int tabId) {
        removeTabFromFolder(tabId);
    });
    connect(item, &TabItem::tearOffRequested, this, [this](int tabId, QPoint globalPos) {
        emit tabTearOffRequested(tabId, globalPos);
    });
    connect(item, &TabItem::dragReorderMoved,    this, &SidebarTabBar::onTabDragMoved);
    connect(item, &TabItem::dragReorderReleased, this, &SidebarTabBar::onTabDragReleased);

    // Insert before the new-tab button (which is always last before the stretch)
    const int insertIndex = qMax(0, m_tabLayout->indexOf(m_newTabWrap));
    m_tabLayout->insertWidget(insertIndex, item);
    m_items.insert(tabId, item);
    m_tabWorkspace.insert(tabId, workspaceId);

    // Apply workspace visibility
    const bool visible = (workspaceId == m_currentWorkspaceId);
    item->setVisible(visible);
}

void SidebarTabBar::removeTab(int tabId)
{
    auto it = m_items.find(tabId);
    if (it == m_items.end()) return;

    TabItem* item = it.value();
    m_tabLayout->removeWidget(item);
    m_items.erase(it);
    m_tabWorkspace.remove(tabId);
    item->deleteLater();

    if (m_activeTabId == tabId) m_activeTabId = -1;
}

void SidebarTabBar::setActiveTab(int tabId)
{
    if (m_activeTabId == tabId) return;

    if (m_items.contains(m_activeTabId))
        m_items.value(m_activeTabId)->setActive(false);

    m_activeTabId = tabId;
    if (m_items.contains(tabId))
        m_items.value(tabId)->setActive(true);
}

void SidebarTabBar::setTabTitle(int tabId, const QString& title)
{
    if (m_items.contains(tabId))
        m_items.value(tabId)->setTitle(title);
}

void SidebarTabBar::setTabFavicon(int tabId, const QString& emoji)
{
    if (m_items.contains(tabId))
        m_items.value(tabId)->setFavicon(emoji);
}

void SidebarTabBar::setTabFaviconPixmap(int tabId, const QPixmap& px)
{
    if (m_items.contains(tabId))
        m_items.value(tabId)->setFaviconPixmap(px);
}

void SidebarTabBar::setTabPinned(int tabId, bool pinned)
{
    auto it = m_items.find(tabId);
    if (it == m_items.end()) return;

    TabItem* item = it.value();
    if (item->isPinned() == pinned) return;

    item->setPinned(pinned);

    if (pinned) {
        // Move from scroll list into pinned grid
        m_tabLayout->removeWidget(item);
        rebuildPinnedList();
    } else {
        // Move from pinned grid back into scroll list
        m_pinnedLayout->removeWidget(item);
        item->setPinnedSquare(false);
        item->setCompact(m_collapsed);
        m_tabLayout->insertWidget(0, item);  // reparents to scrollContent
        item->show();
        const bool visible = (m_tabWorkspace.value(tabId, 0) == m_currentWorkspaceId);
        item->setVisible(visible);
        rebuildPinnedList();
    }
}

void SidebarTabBar::setTabWorkspace(int tabId, int workspaceId)
{
    m_tabWorkspace.insert(tabId, workspaceId);
    if (m_items.contains(tabId)) {
        auto* item = m_items.value(tabId);
        if (!item->isPinned()) {
            item->setVisible(workspaceId == m_currentWorkspaceId);
        }
    }
}

// ── Pinned grid ───────────────────────────────────────────────────────────────

void SidebarTabBar::rebuildPinnedList()
{
    // Detach all items from the grid layout without deleting or reparenting them
    while (m_pinnedLayout->count() > 0) {
        delete m_pinnedLayout->takeAt(0);
    }

    // Calculate columns based on current sidebar width
    const int itemW   = 40;
    const int gap     = m_pinnedLayout->spacing();
    const int margins = m_pinnedLayout->contentsMargins().left()
                      + m_pinnedLayout->contentsMargins().right();
    const int availW  = width() - margins;
    const int cols    = qMax(1, (availW + gap) / (itemW + gap));

    int row = 0, col = 0;
    int count = 0;
    for (auto it = m_items.begin(); it != m_items.end(); ++it) {
        TabItem* item = it.value();
        if (!item->isPinned()) continue;
        // Only show pinned tabs belonging to the current workspace
        const int wsId = m_tabWorkspace.value(it.key(), 0);
        if (wsId != m_currentWorkspaceId) {
            item->hide();
            continue;
        }
        item->setPinnedSquare(true);
        item->show();
        m_pinnedLayout->addWidget(item, row, col);
        ++count;
        if (++col >= cols) { col = 0; ++row; }
    }

    m_pinnedSection->setVisible(count > 0);
}

// ── Sidebar expand / collapse / pin ──────────────────────────────────────────

void SidebarTabBar::expand()
{
    if (!m_collapsed) return;
    m_collapsed = false;
    applyCollapsedState();
    emit collapsedChanged(false);
}

void SidebarTabBar::collapse()
{
    if (m_collapsed) return;
    m_collapsed = true;
    applyCollapsedState();
    emit collapsedChanged(true);
}

void SidebarTabBar::toggleCollapsed()
{
    if (m_pinned) {
        // Unpin → go back to auto-hide
        m_pinned = false;
        collapse();
        emit pinnedChanged(false);
    } else {
        // Pin → expand and stay open
        m_pinned = true;
        expand();
        emit pinnedChanged(true);
    }
}

void SidebarTabBar::applyCollapsedState()
{
    const int targetW = m_collapsed ? BrowserTheme::kSidebarCollapsedWidth : BrowserTheme::kSidebarWidth;

    if (m_collapsed) {
        m_newTabBtn->setText(QString());
        m_newTabBtn->setIconSize(QSize(20, 20));
        m_newTabBtn->setFixedHeight(BrowserTheme::kSidebarCollapsedWidth - 4);
        for (auto* item : m_items) {
            if (!item->isPinned()) item->setCompact(true);
        }
        for (auto* folder : m_folders) folder->setCollapsed(true);
        for (auto it = m_wsBtnMap.begin(); it != m_wsBtnMap.end(); ++it)
            it.value()->setVisible(it.key() == m_currentWorkspaceId);
        if (m_downloadsBtn) m_downloadsBtn->setVisible(false);
        if (m_addWsBtn)     m_addWsBtn->setVisible(false);
    } else {
        m_newTabBtn->setText(QStringLiteral("New Tab"));
        m_newTabBtn->setIconSize(QSize(16, 16));
        m_newTabBtn->setFixedHeight(BrowserTheme::kTabItemHeight);
        for (auto* item : m_items) {
            if (!item->isPinned()) item->setCompact(false);
        }
        for (auto* folder : m_folders) folder->setCollapsed(false);
        for (auto it = m_wsBtnMap.begin(); it != m_wsBtnMap.end(); ++it)
            it.value()->setVisible(true);
        if (m_downloadsBtn) m_downloadsBtn->setVisible(true);
        if (m_addWsBtn)     m_addWsBtn->setVisible(true);
    }

    if (m_anim) {
        m_anim->stop();
        m_anim->setStartValue(width());
        m_anim->setEndValue(targetW);
        m_anim->start();
    } else {
        setFixedWidth(targetW);
    }
}

// ── Workspaces ────────────────────────────────────────────────────────────────

void SidebarTabBar::addWorkspace(const Workspace& ws)
{
    m_workspaces.append(ws);
    m_nextWsId = qMax(m_nextWsId, ws.id + 1);

    // Create a button in the workspace bar
    auto* btn = new QPushButton(this);
    btn->setObjectName(QStringLiteral("wsBtn"));
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFocusPolicy(Qt::NoFocus);
    btn->setFixedHeight(28);
    btn->setCheckable(true);
    btn->setContextMenuPolicy(Qt::CustomContextMenu);

    const int wsId = ws.id;
    connect(btn, &QPushButton::clicked, this, [this, wsId]() {
        switchWorkspace(wsId);
        emit workspaceSwitched(wsId);
    });
    connect(btn, &QPushButton::customContextMenuRequested, this, [this, wsId, btn](const QPoint& pos) {
        showWorkspaceContextMenu(wsId, btn->mapToGlobal(pos));
    });

    // Layout: [downloadsBtn] [wsBtns...] [stretch] [addWsBtn]
    // Insert before the stretch (second-to-last item)
    const int insertPos = m_workspaceBarLayout->count() - 2;  // before stretch
    m_workspaceBarLayout->insertWidget(insertPos, btn);
    m_wsBtnMap.insert(wsId, btn);

    // Show emoji/icon if set, otherwise bullet dot; tooltip shows name
    btn->setToolTip(ws.name);
    const QString label = ws.emoji.isEmpty() ? QStringLiteral("\u2022") : ws.emoji;
    btn->setText(label);
    btn->setFixedSize(32, 28);
    if (m_collapsed) {
        const bool isActive = (wsId == m_currentWorkspaceId);
        btn->setVisible(isActive);
    } else {
        btn->setVisible(true);
    }

    updateWorkspaceButtons();
}

void SidebarTabBar::removeWorkspace(int wsId)
{
    // Remove button
    if (auto* btn = m_wsBtnMap.value(wsId, nullptr)) {
        m_workspaceBarLayout->removeWidget(btn);
        btn->deleteLater();
        m_wsBtnMap.remove(wsId);
    }
    // Remove from list
    m_workspaces.removeIf([wsId](const Workspace& ws){ return ws.id == wsId; });
    updateWorkspaceButtons();
}

void SidebarTabBar::clearWorkspaces()
{
    for (auto* btn : m_wsBtnMap)
        btn->deleteLater();
    m_wsBtnMap.clear();
    m_workspaces.clear();
    m_nextWsId = 0;
}

void SidebarTabBar::updateWorkspaceButtons()
{
    for (auto it = m_wsBtnMap.begin(); it != m_wsBtnMap.end(); ++it) {
        const bool active = (it.key() == m_currentWorkspaceId);
        it.value()->setChecked(active);
    }
}

void SidebarTabBar::showAddWorkspaceDialog()
{
    QMenu menu(this);
    menu.setStyleSheet(QStringLiteral(
        "QMenu { background: #1e1e1e; border: 1px solid #303030; color: #c0c0c0; padding: 4px 0; }"
        "QMenu::item { padding: 8px 32px 8px 16px; font-size: 13px; }"
        "QMenu::item:selected { background: #2a2a2a; color: #e0e0e0; }"
        "QMenu::separator { height: 1px; background: #2e2e2e; margin: 4px 0; }"
        "QMenu::item:disabled { color: #484848; }"
    ));

    auto* newTabAct = menu.addAction(QStringLiteral("New Tab"));
    connect(newTabAct, &QAction::triggered, this, &SidebarTabBar::newTabRequested);

    menu.addSeparator();

    auto* newFolderAct = menu.addAction(QStringLiteral("New Folder"));
    connect(newFolderAct, &QAction::triggered, this, [this]() {
        addFolder(QStringLiteral("New Folder"), QColor(0x4a, 0x9e, 0xff));
    });

    auto* newWsAct = menu.addAction(QStringLiteral("New Workspace"));
    connect(newWsAct, &QAction::triggered, this, [this]() {
        const QString name = QStringLiteral("Workspace %1").arg(m_workspaces.size() + 1);
        const Workspace ws{m_nextWsId++, {}, name};
        addWorkspace(ws);
        emit workspaceAdded(ws);
        switchWorkspace(ws.id);
        emit workspaceSwitched(ws.id);
    });

    menu.addSeparator();

    auto* incognito = menu.addAction(QStringLiteral("Incognito Tab"));
    incognito->setEnabled(false);

    menu.exec(QCursor::pos());
}

void SidebarTabBar::showWorkspaceContextMenu(int wsId, const QPoint& globalPos)
{
    QMenu menu(this);

    QAction* renameAction = menu.addAction(QStringLiteral("Rename…"));
    QAction* iconAction   = menu.addAction(QStringLiteral("Set icon…"));
    menu.addSeparator();
    QAction* deleteAction = menu.addAction(QStringLiteral("Delete workspace"));

    // Cannot delete the last workspace
    deleteAction->setEnabled(m_workspaces.size() > 1);

    QAction* chosen = menu.exec(globalPos);
    if (!chosen) return;

    if (chosen == renameAction) {
        // Find current name
        QString currentName;
        for (const auto& ws : m_workspaces) {
            if (ws.id == wsId) { currentName = ws.name; break; }
        }
        bool ok = false;
        const QString newName = QInputDialog::getText(
            this, QStringLiteral("Rename workspace"),
            QStringLiteral("New name:"),
            QLineEdit::Normal, currentName, &ok);
        if (!ok || newName.trimmed().isEmpty()) return;

        // Update internal list
        for (auto& ws : m_workspaces) {
            if (ws.id == wsId) { ws.name = newName.trimmed(); break; }
        }
        // Update button tooltip
        if (auto* btn = m_wsBtnMap.value(wsId, nullptr))
            btn->setToolTip(newName.trimmed());

        emit workspaceRenamed(wsId, newName.trimmed());

    } else if (chosen == iconAction) {
        // Find current icon
        QString currentIcon;
        for (const auto& ws : m_workspaces) {
            if (ws.id == wsId) { currentIcon = ws.emoji; break; }
        }
        bool ok = false;
        const QString newIcon = QInputDialog::getText(
            this, QStringLiteral("Set workspace icon"),
            QStringLiteral("Enter an emoji or character (leave empty to reset):"),
            QLineEdit::Normal, currentIcon, &ok);
        if (!ok) return;

        const QString icon = newIcon.trimmed();
        // Update internal list
        for (auto& ws : m_workspaces) {
            if (ws.id == wsId) { ws.emoji = icon; break; }
        }
        // Update button label
        if (auto* btn = m_wsBtnMap.value(wsId, nullptr))
            btn->setText(icon.isEmpty() ? QStringLiteral("\u2022") : icon);

        emit workspaceIconChanged(wsId, icon);

    } else if (chosen == deleteAction) {
        if (m_workspaces.size() <= 1) return;  // safety guard
        emit workspaceDeleteRequested(wsId);
    }
}

void SidebarTabBar::switchWorkspace(int workspaceId)
{
    m_currentWorkspaceId = workspaceId;
    updateWorkspaceButtons();
    // In collapsed mode, only the active workspace button is shown
    if (m_collapsed) {
        for (auto it = m_wsBtnMap.begin(); it != m_wsBtnMap.end(); ++it)
            it.value()->setVisible(it.key() == workspaceId);
    }
    refreshTabVisibility();
    rebuildPinnedList();   // re-filter pinned grid to current workspace
}

QList<int> SidebarTabBar::workspaceIds() const
{
    QList<int> ids;
    for (const auto& ws : m_workspaces) ids.append(ws.id);
    return ids;
}

QString SidebarTabBar::workspaceName(int id) const
{
    for (const auto& ws : m_workspaces) {
        if (ws.id == id) return ws.name;
    }
    return QStringLiteral("Room %1").arg(id);
}

void SidebarTabBar::refreshTabVisibility()
{
    for (auto it = m_items.begin(); it != m_items.end(); ++it) {
        TabItem* item = it.value();
        if (item->isPinned()) {
            // Pinned tabs only appear in the workspace they belong to
            const int wsId = m_tabWorkspace.value(it.key(), 0);
            item->setVisible(wsId == m_currentWorkspaceId);
        } else if (m_tabFolder.value(it.key(), -1) >= 0) {
            // Tab is inside a folder — folder widget controls its visibility
            item->setVisible(true);
        } else {
            const int wsId = m_tabWorkspace.value(it.key(), 0);
            item->setVisible(wsId == m_currentWorkspaceId);
        }
    }
    // Folders belong to the workspace they were created in
    for (auto it = m_folders.begin(); it != m_folders.end(); ++it) {
        const int folderWsId = m_folderWorkspace.value(it.key(), 0);
        it.value()->setVisible(folderWsId == m_currentWorkspaceId);
    }
}


QList<SidebarTabBar::FolderInfo> SidebarTabBar::allFolderInfo() const
{
    QList<FolderInfo> result;
    for (auto it = m_folders.cbegin(); it != m_folders.cend(); ++it) {
        const int fid = it.key();
        result.append({
            fid,
            it.value()->name(),
            it.value()->color().name(),
            m_folderWorkspace.value(fid, 0)
        });
    }
    return result;
}

void SidebarTabBar::resizeEvent(QResizeEvent* e)
{
    QWidget::resizeEvent(e);
}

// ── Folder (group) management ─────────────────────────────────────────────────

int SidebarTabBar::addFolder(const QString& name, const QColor& color)
{
    const int id = m_nextFolderId++;
    auto* folder = new TabFolder(id, name, color, m_scrollContent);
    m_folders.insert(id, folder);
    // This folder belongs to the workspace that was active when it was created
    m_folderWorkspace.insert(id, m_currentWorkspaceId);
    const int insertAt = qMax(0, m_tabLayout->indexOf(m_newTabWrap));
    m_tabLayout->insertWidget(insertAt, folder);

    connect(folder, &TabFolder::renameRequested, this, [this](int fid) {
        Q_UNUSED(fid)
    });
    connect(folder, &TabFolder::deleteRequested, this, [this](int fid) {
        removeFolder(fid);
    });

    // Apply current sidebar state immediately so folders added while collapsed are correct
    if (m_collapsed)
        folder->setCollapsed(true);

    return id;
}

void SidebarTabBar::removeFolder(int folderId)
{
    auto* folder = m_folders.value(folderId, nullptr);
    if (!folder) return;

    // Move all child tabs back to the normal tab list
    const QList<int> tabsInFolder = m_tabFolder.keys(folderId);
    for (int tabId : tabsInFolder) {
        removeTabFromFolder(tabId);
    }

    m_tabLayout->removeWidget(folder);
    folder->deleteLater();
    m_folders.remove(folderId);
    m_folderWorkspace.remove(folderId);
}

void SidebarTabBar::addTabToFolder(int tabId, int folderId)
{
    auto* tabItem = m_items.value(tabId, nullptr);
    auto* folder  = m_folders.value(folderId, nullptr);
    if (!tabItem || !folder) return;

    // Remove from current folder if any
    removeTabFromFolder(tabId);

    // Reparent into folder's content area
    m_tabLayout->removeWidget(tabItem);
    folder->addTab(tabItem);
    m_tabFolder[tabId] = folderId;
}

void SidebarTabBar::removeTabFromFolder(int tabId)
{
    const int folderId = m_tabFolder.value(tabId, -1);
    if (folderId < 0) return;

    auto* folder  = m_folders.value(folderId, nullptr);
    auto* tabItem = m_items.value(tabId, nullptr);
    if (folder && tabItem) {
        folder->removeTab(tabItem);
        const int folderIdx = m_tabLayout->indexOf(folder);
        m_tabLayout->insertWidget(folderIdx + 1, tabItem);
    }
    m_tabFolder.remove(tabId);
}

// ── Tab drag-reorder ──────────────────────────────────────────────────────────

int SidebarTabBar::findDropIndex(int scrollY) const
{
    int idx = 0;
    const int count = m_tabLayout->count() - 1;  // skip trailing stretch
    for (int i = 0; i < count; ++i) {
        auto* li = m_tabLayout->itemAt(i);
        if (!li) { ++idx; continue; }
        auto* w = li->widget();
        if (!w || !w->isVisible()) { ++idx; continue; }
        const int mid = w->pos().y() + w->height() / 2;
        if (scrollY < mid) return idx;
        ++idx;
    }
    return idx;
}

void SidebarTabBar::showDropIndicator(int insertIdx)
{
    int y = m_tabLayout->contentsMargins().top();
    int seen = 0;
    const int count = m_tabLayout->count() - 1;
    for (int i = 0; i < count; ++i) {
        auto* li = m_tabLayout->itemAt(i);
        if (!li) continue;
        auto* w = li->widget();
        if (!w || !w->isVisible()) continue;
        if (seen == insertIdx) {
            y = w->pos().y() - 1;
            goto place;
        }
        ++seen;
        y = w->pos().y() + w->height();
    }
place:
    const int lm = m_tabLayout->contentsMargins().left();
    m_dropIndicator->setGeometry(lm, y, m_scrollContent->width() - lm * 2, 2);
    m_dropIndicator->show();
    m_dropIndicator->raise();
}

void SidebarTabBar::reorderTab(int tabId, int insertIdx)
{
    auto* item = m_items.value(tabId, nullptr);
    if (!item || item->isPinned() || m_tabFolder.contains(tabId)) return;

    const int oldIdx = m_tabLayout->indexOf(item);
    if (oldIdx < 0) return;

    // When removing the item, indices above it shift down by 1
    int target = (insertIdx > oldIdx) ? insertIdx - 1 : insertIdx;
    // Clamp: don't insert after the stretch (last item)
    target = qMax(0, qMin(target, m_tabLayout->count() - 2));
    if (target == oldIdx) return;

    m_tabLayout->removeWidget(item);
    m_tabLayout->insertWidget(target, item);
}

void SidebarTabBar::onTabDragMoved(int tabId, QPoint globalPos)
{
    m_dragTabId = tabId;
    const QPoint local = m_scrollContent->mapFromGlobal(globalPos);
    showDropIndicator(findDropIndex(local.y()));
}

void SidebarTabBar::onTabDragReleased(int tabId, QPoint globalPos)
{
    m_dropIndicator->hide();
    if (m_dragTabId != tabId) return;
    m_dragTabId = -1;
    const QPoint local = m_scrollContent->mapFromGlobal(globalPos);
    reorderTab(tabId, findDropIndex(local.y()));
}

