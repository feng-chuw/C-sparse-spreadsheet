#pragma once

#include "index.h"

#include <QtCore/qglobal.h>
// Qt 5.9 calls stdext helpers removed from recent MSVC. Use Qt's portable
// pointer fallback for that combination before including the widget headers.
#if defined(_MSC_VER) && _MSC_VER >= 1950 && QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
#undef QT_MAKE_CHECKED_ARRAY_ITERATOR
#undef QT_MAKE_UNCHECKED_ARRAY_ITERATOR
#define QT_MAKE_CHECKED_ARRAY_ITERATOR(x, n) (x)
#define QT_MAKE_UNCHECKED_ARRAY_ITERATOR(x) (x)
#endif
#include <QMainWindow>
#include <memory>

namespace Ui { class Sheet; }
class QTableWidgetSelectionRange;

class Window : public QMainWindow {
public:
    Window();
    ~Window() override;
    bool load(const QString& path);
    bool save(const QString& path) const;

private:
    static constexpr int rows = 30, cols = 26;
    std::unique_ptr<Ui::Sheet> ui;
    SparseIndex occupied{rows, cols};

    enum class Paste { Replace, Add, Subtract };
    enum class Direction { Row, Column, Block };
    enum class Stat { Sum, Mean, Min, Max };

    QString text(int r, int c) const;
    void write(int r, int c, const QString& value);
    void changed(int r, int c);
    void updateBar();
    void updateStatus();
    QTableWidgetSelectionRange selection() const;

    void setupMenus();
    void aggregate(Direction axis, Stat stat);
    void sortSelection(Direction axis, bool ascending);
    void copy();
    void paste(Paste mode);
    void clearSelection();
};
