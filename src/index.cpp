#include "index.h"

#include <cassert>
#include <stdexcept>

SparseIndex::SparseIndex(int rows, int columns) {
    if (rows <= 0 || columns <= 0)
        throw std::invalid_argument("Invalid sheet dimensions");
    rows_.resize(rows);
    cols_.resize(columns);
}

SparseIndex::~SparseIndex() { clear(); }

void SparseIndex::clear() noexcept {
    for (auto& first : rows_) {
        while (first) {
            Node* old = first;
            first = old->right;
            delete old;
        }
    }
    for (auto& first : cols_) first = nullptr;
    size_ = 0;
}

void SparseIndex::set(int row, int col, bool occupied) {
    // Keep the link to the current node so head and interior edits are identical.
    Node** horizontal = &rows_.at(row);
    Node** vertical = &cols_.at(col);
    while (*horizontal && (*horizontal)->col < col)
        horizontal = &(*horizontal)->right;
    const bool found = *horizontal && (*horizontal)->col == col;
    if (found == occupied) return;

    while (*vertical && (*vertical)->row < row)
        vertical = &(*vertical)->down;
    if (occupied) {
        auto* cell = new Node{row, col, *horizontal, *vertical};
        *horizontal = cell;
        *vertical = cell;
        ++size_;
    } else {
        Node* cell = *horizontal;
        assert(cell == *vertical);
        *horizontal = cell->right;
        *vertical = cell->down;
        delete cell;
        --size_;
    }
}
