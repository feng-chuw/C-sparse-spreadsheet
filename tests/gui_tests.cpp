#include "window.h"

#include <QApplication>
#include <QFile>
#include <QLineEdit>
#include <QMenu>
#include <QStatusBar>
#include <QTableWidget>
#include <QTemporaryDir>

#include <stdexcept>

void require(bool ok) {
    if (!ok) throw std::runtime_error("Sheet operation failed");
}

QAction* action(QMenu* menu, const QString& name) {
    for (auto* entry : menu->actions()) {
        if (entry->text() == name) return entry;
    }
    throw std::runtime_error("Action not found");
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    const auto args = app.arguments();
    Window win;
    require(win.load(args.at(1)));
    auto* grid = win.findChild<QTableWidget*>("table");
    auto* bar = win.findChild<QLineEdit*>("formulaBar");
    require(grid && bar);
    auto menus = win.findChildren<QMenu*>();
    QMenu* stats = nullptr;
    QMenu* sort = nullptr;
    for (auto* menu : menus) {
        if (menu->title() == "Selection") stats = menu;
        if (menu->title() == "Each column") sort = menu;
    }
    require(stats && sort);
    grid->setCurrentCell(1, 5);
    bar->setText("=(D2-B2)/D2*100");
    bar->returnPressed();
    require(grid->item(1, 5) && grid->item(1, 5)->text().startsWith("15.15"));
    grid->item(1, 5)->setText("");
    grid->setCurrentCell(1, 1);
    grid->setRangeSelected({1, 1, 10, 1}, true);
    require(win.statusBar()->currentMessage().contains("28.4"));
    if (args.size() == 3) {
        win.show();
        app.processEvents();
        require(win.grab().save(args.at(2)));
    }
    // Clear the result cell before the block operation.
    grid->item(10, 2)->setText("");
    action(stats, "Mean")->trigger();
    require(grid->item(10, 2)->text() == "28.4");
    action(sort, "Ascending")->trigger();
    require(grid->item(1, 1)->text() == "27" && grid->item(10, 1)->text() == "30");
    grid->item(1, 1)->setText("=1/0");
    require(grid->item(1, 1)->text() == "#ERROR");
    QTemporaryDir folder;
    require(folder.isValid());
    const auto path = folder.filePath("test.tsv");
    require(win.save(path));
    Window other;
    require(other.load(path));
    auto* second = other.findChild<QTableWidget*>("table");
    require(second->item(10, 2)->text() == "28.4" && !second->item(1, 5));
    QFile bad(path);
    require(bad.open(QIODevice::WriteOnly));
    bad.write("out of range\t99\t2\n");
    bad.close();
    require(!other.load(path) && second->item(10, 2)->text() == "28.4");
}
