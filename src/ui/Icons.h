#pragma once
#include <QIcon>

// SVG-based icon set — loaded from :/icons/*.svg (embedded via resources.qrc).
// Icons are already coloured #b8b8b8 in the SVG source.
namespace Icons {
    QIcon back();
    QIcon forward();
    QIcon reload();
    QIcon stop();       // alias for "clear / cancel load"
    QIcon newTab();
    QIcon splitView();
    QIcon zenMode();
    QIcon clearUrl();   // inline clear button for the address bar
    QIcon search();
    QIcon menu();
    QIcon sidebarPin();
    QIcon workspace();
    QIcon download();
    QIcon minimize();
    QIcon lock();        // HTTPS secure
    QIcon lockOpen();    // HTTP insecure
    QIcon splitOrient(); // split-view orientation toggle
    QIcon folder();      // collapsed folder
    QIcon folderOpen();  // expanded/open folder
    QIcon settings();    // settings/gear
    QIcon extensions();  // extensions/grid
}
