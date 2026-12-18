#include "window.h"
#include "formula.h"
#include "quicksort.h"
#include "ui_sheet.h"

#include <QApplication>
#include <QClipboard>
#include <QColorDialog>
#include <QFileDialog>
#include <QFontDialog>
#include <QHeaderView>
#include <QMessageBox>
#include <QSaveFile>
#include <QSignalBlocker>

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace {
QString number(double value) {
    return std::isfinite(value) ? QString::number(value, 'g', 15) : QString("#ERROR");
}
bool numeric(const QString& value, double& result) {
    bool ok = false;
    result = value.toDouble(&ok);
    return ok && std::isfinite(result);
}
QString address(int r, int c) {
    return QString(QChar('A' + c)) + QString::number(r + 1);
}
} // namespace

Window::Window() : ui(std::make_unique<Ui::Sheet>()) {
    ui->setupUi(this);
    auto* grid = ui->table;
    grid->setRowCount(rows);
    grid->setColumnCount(cols);
    QStringList headers;
    for (int c = 0; c < cols; ++c) headers << QString(QChar('A' + c));
    grid->setHorizontalHeaderLabels(headers);
    grid->setSelectionMode(QAbstractItemView::ContiguousSelection);
    grid->horizontalHeader()->setDefaultSectionSize(120);
    grid->verticalHeader()->setDefaultSectionSize(29);
    grid->setAlternatingRowColors(true);
    grid->setShowGrid(true);
    ui->formulaBar->setPlaceholderText("Enter a value or a formula such as =(B2+C2)/2");
    setStyleSheet(
        "QMainWindow, QMenuBar, QStatusBar { background: #f4f7fa; color: #1a344d; }"
        "QMenuBar::item { padding: 6px 10px; } QMenuBar::item:selected { background: #d6eeee; }"
        "QTableWidget { gridline-color: #dce5ec; background: white; alternate-background-color: #f6f9fb;"
        "color: #193952; selection-background-color: #c6ece4; selection-color: #103e3b; }"
        "QHeaderView::section { background: #203e56; color: white; padding: 3px; border: 0; }"
        "QLineEdit { padding: 7px; background: white; color: #0a645e; border: 1px solid #bcccd6; }");
    setupMenus();
    connect(grid, &QTableWidget::cellChanged, this, &Window::changed);
    connect(grid, &QTableWidget::currentCellChanged, this, &Window::updateBar);
    connect(grid, &QTableWidget::itemSelectionChanged, this, &Window::updateStatus);
    connect(ui->formulaBar, &QLineEdit::returnPressed, this, [this, grid] {
        write(grid->currentRow(), grid->currentColumn(), ui->formulaBar->text());
        grid->setFocus();
    });
    grid->setCurrentCell(0, 0);
}

Window::~Window() = default;

QString Window::text(int r, int c) const {
    auto* item = ui->table->item(r, c);
    return item ? item->text() : QString();
}

void Window::write(int r, int c, const QString& value) {
    if (r < 0 || c < 0 || r >= rows || c >= cols) return;
    auto* item = ui->table->item(r, c);
    if (item) item->setText(value);
    else if (!value.isEmpty()) ui->table->setItem(r, c, new QTableWidgetItem(value));
}

void Window::changed(int r, int c) {
    QSignalBlocker blocker(ui->table);
    QString value = text(r, c);
    if (value.startsWith('=')) {
        try {
            value = number(evaluate(value.toStdString(), [&](int i, int j) {
                if (i >= rows || j >= cols || (r == i && c == j))
                    throw std::invalid_argument("Invalid reference");
                const auto other = text(i, j);
                if (other.isEmpty()) return 0.0;
                double v;
                if (!numeric(other, v)) throw std::invalid_argument("Non-numeric cell");
                return v;
            }));
        } catch (const std::exception&) {
            value = "#ERROR";
        }
        write(r, c, value);
    }
    occupied.set(r, c, !value.isEmpty());
    if (auto* item = ui->table->item(r, c)) {
        double v;
        item->setTextAlignment((numeric(value, v) ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);
    }
    updateBar();
}

void Window::updateBar() {
    int r = ui->table->currentRow(), c = ui->table->currentColumn();
    if (r < 0 || c < 0) return;
    ui->formulaBar->setText(text(r, c));
    updateStatus();
}

void Window::updateStatus() {
    const auto range = selection();
    auto label = address(range.topRow(), range.leftColumn());
    if (range.rowCount() * range.columnCount() > 1) {
        label += ":" + address(range.bottomRow(), range.rightColumn());
        int count = 0;
        double sum = 0;
        for (int i = range.topRow(); i <= range.bottomRow(); ++i) {
            occupied.row(i, [&](int r, int c) {
                double value;
                if (c >= range.leftColumn() && c <= range.rightColumn() && numeric(text(r, c), value)) {
                    ++count;
                    sum += value;
                }
            });
        }
        if (count) label += QString("       Count  %1       Sum  %2       Mean  %3")
            .arg(count).arg(number(sum)).arg(number(sum / count));
    }
    statusBar()->showMessage(QString("  %1       %2 populated cells")
                            .arg(label).arg(static_cast<int>(occupied.size())));
}

QTableWidgetSelectionRange Window::selection() const {
    auto ranges = ui->table->selectedRanges();
    if (!ranges.isEmpty()) return ranges.first();
    int r = std::max(0, ui->table->currentRow()), c = std::max(0, ui->table->currentColumn());
    return {r, c, r, c};
}

void Window::setupMenus() {
    auto* file = menuBar()->addMenu("&File");
    auto* edit = menuBar()->addMenu("&Edit");
    auto* stats = menuBar()->addMenu("&Calculate");
    auto* sort = menuBar()->addMenu("&Sort");
    auto* format = menuBar()->addMenu("F&ormat");

    file->addAction("&Open…", this, [this] {
        auto path = QFileDialog::getOpenFileName(this, "Open", {}, "Sparse sheet (*.tsv *.txt)");
        if (!path.isEmpty() && !load(path))
            QMessageBox::warning(this, "Open", "Unreadable file or invalid sparse records.");
    })->setShortcut(QKeySequence::Open);
    file->addAction("Save &as…", this, [this] {
        auto path = QFileDialog::getSaveFileName(this, "Save values", {}, "Sparse sheet (*.tsv)");
        if (!path.isEmpty() && !save(path))
            QMessageBox::warning(this, "Save", "Could not write sheet. Check the path and remove tabs or line breaks in cells.");
    })->setShortcut(QKeySequence::Save);

    edit->addAction("Copy", this, &Window::copy)->setShortcut(QKeySequence::Copy);
    edit->addAction("Paste", this, [this] { paste(Paste::Replace); })->setShortcut(QKeySequence::Paste);
    edit->addAction("Paste and add", this, [this] { paste(Paste::Add); });
    edit->addAction("Paste minus existing", this, [this] { paste(Paste::Subtract); });
    edit->addAction("Clear selected cells", this, &Window::clearSelection)->setShortcut(QKeySequence::Delete);
    ui->table->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->table, &QTableWidget::customContextMenuRequested, this, [this, edit](QPoint p) {
        edit->exec(ui->table->viewport()->mapToGlobal(p));
    });

    for (auto axis : {Direction::Row, Direction::Column, Direction::Block}) {
        const QString name = axis == Direction::Row ? "Row to left" :
                             axis == Direction::Column ? "Column above" : "Selection";
        auto* group = stats->addMenu(name);
        group->addAction("Sum", this, [this, axis] { aggregate(axis, Stat::Sum); });
        group->addAction("Mean", this, [this, axis] { aggregate(axis, Stat::Mean); });
        group->addAction("Minimum", this, [this, axis] { aggregate(axis, Stat::Min); });
        group->addAction("Maximum", this, [this, axis] { aggregate(axis, Stat::Max); });
        if (axis != Direction::Block) {
            auto* order = sort->addMenu(axis == Direction::Row ? "Each row" : "Each column");
            order->addAction("Ascending", this, [this, axis] { sortSelection(axis, true); });
            order->addAction("Descending", this, [this, axis] { sortSelection(axis, false); });
        }
    }
    format->addAction("Font…", this, [this] {
        auto items = ui->table->selectedItems();
        if (items.isEmpty()) return;
        bool ok = false;
        auto font = QFontDialog::getFont(&ok, items.first()->font(), this);
        if (ok) for (auto* item : items) item->setFont(font);
    });
    format->addAction("Text color…", this, [this] {
        auto color = QColorDialog::getColor(Qt::black, this);
        if (color.isValid()) for (auto* item : ui->table->selectedItems()) item->setForeground(color);
    });
}

void Window::clearSelection() {
    const auto range = selection();
    for (int r = range.topRow(); r <= range.bottomRow(); ++r)
        for (int c = range.leftColumn(); c <= range.rightColumn(); ++c)
            write(r, c, {});
}

void Window::copy() {
    const auto range = selection();
    QStringList lines;
    for (int r = range.topRow(); r <= range.bottomRow(); ++r) {
        QStringList fields;
        for (int c = range.leftColumn(); c <= range.rightColumn(); ++c)
            fields << text(r, c);
        lines << fields.join('\t');
    }
    QApplication::clipboard()->setText(lines.join('\n'));
}

void Window::paste(Paste mode) {
    const auto range = selection();
    auto data = QApplication::clipboard()->text();
    data.replace("\r\n", "\n");
    if (data.endsWith('\n')) data.chop(1);
    int r = range.topRow();
    for (const auto& line : data.split('\n')) {
        if (r >= rows) break;
        int c = range.leftColumn();
        for (const auto& field : line.split('\t')) {
            if (c >= cols) break;
            if (mode == Paste::Replace) {
                write(r, c, field);
            } else {
                double incoming, old = 0;
                if (numeric(field, incoming) && (text(r, c).isEmpty() || numeric(text(r, c), old)))
                    write(r, c, number(mode == Paste::Add ? incoming + old : incoming - old));
            }
            ++c;
        }
        ++r;
    }
}

void Window::aggregate(Direction axis, Stat stat) {
    const auto range = selection();
    int row = ui->table->currentRow(), col = ui->table->currentColumn();
    if (row < 0 || col < 0) return;
    std::vector<double> values;
    const auto append = [&](int r, int c) {
        double n;
        if (numeric(text(r, c), n)) values.push_back(n);
    };
    if (axis == Direction::Row) {
        occupied.row(row, [&](int r, int c) { if (c < col) append(r, c); });
    } else if (axis == Direction::Column) {
        occupied.column(col, [&](int r, int c) { if (r < row) append(r, c); });
    } else {
        row = range.bottomRow();
        col = range.rightColumn() + 1;
        if (col >= cols || !text(row, col).isEmpty()) {
            statusBar()->showMessage("Leave an empty cell to the right of the selection's bottom row.");
            return;
        }
        for (int i = range.topRow(); i <= row; ++i)
            occupied.row(i, [&](int r, int c) { if (c >= range.leftColumn() && c < col) append(r, c); });
    }
    if (values.empty()) {
        statusBar()->showMessage("No numeric cells in this range.");
        return;
    }
    double result = std::accumulate(values.begin(), values.end(), 0.0);
    if (stat == Stat::Mean) result /= values.size();
    if (stat == Stat::Min) result = *std::min_element(values.begin(), values.end());
    if (stat == Stat::Max) result = *std::max_element(values.begin(), values.end());
    write(row, col, number(result));
}

void Window::sortSelection(Direction axis, bool ascending) {
    const auto range = selection();
    bool rowsFirst = axis == Direction::Row;
    int lines = rowsFirst ? range.rowCount() : range.columnCount();
    int length = rowsFirst ? range.columnCount() : range.rowCount();
    for (int i = 0; i < lines; ++i) {
        auto r = [&](int j) { return range.topRow() + (rowsFirst ? i : j); };
        auto c = [&](int j) { return range.leftColumn() + (rowsFirst ? j : i); };
        std::vector<double> values;
        QStringList strings;
        for (int j = 0; j < length; ++j) {
            const QString value = text(r(j), c(j));
            double v;
            if (numeric(value, v)) values.push_back(v);
            else if (!value.isEmpty()) strings << value;
        }
        quicksort(values);
        strings.sort();
        if (!ascending) {
            std::reverse(values.begin(), values.end());
            std::reverse(strings.begin(), strings.end());
        }
        int j = 0;
        for (double v : values) {
            write(r(j), c(j), number(v));
            ++j;
        }
        for (const auto& str : strings) {
            write(r(j), c(j), str);
            ++j;
        }
        for (; j < length; ++j) write(r(j), c(j), {});
    }
}

bool Window::load(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return false;
    // Validate the complete file before modifying the current sheet.
    QString cells[rows][cols];
    while (!file.atEnd()) {
        QString line = QString::fromUtf8(file.readLine());
        if (line.endsWith('\n')) line.chop(1);
        auto fields = line.split('\t');
        if (fields.size() != 3 || fields[0].isEmpty() || fields[0].startsWith('=')) return false;
        bool validR = false, validC = false;
        int r = fields[1].toInt(&validR), c = fields[2].toInt(&validC);
        if (!validR || !validC || r < 0 || c < 0 || r >= rows || c >= cols ||
            !cells[r][c].isEmpty()) return false;
        cells[r][c] = fields[0];
    }
    if (file.error() != QFile::NoError) return false;
    {
        QSignalBlocker block(ui->table);
        ui->table->clearContents();
        occupied.clear();
    }
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c)
            if (!cells[r][c].isEmpty()) write(r, c, cells[r][c]);
    ui->table->setCurrentCell(0, 0);
    updateBar();
    return true;
}

bool Window::save(const QString& path) const {
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    QByteArray records;
    bool valid = true;
    for (int row = 0; row < rows; ++row) {
        occupied.row(row, [&](int r, int c) {
            const auto value = text(r, c);
            if (value.contains('\n') || value.contains('\r') || value.contains('\t')) valid = false;
            records += value.toUtf8() + '\t' + QByteArray::number(r) + '\t' + QByteArray::number(c) + '\n';
        });
    }
    return valid && file.write(records) == records.size() && file.commit();
}
