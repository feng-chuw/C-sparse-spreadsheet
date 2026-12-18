#pragma once

#include <cstddef>
#include <vector>

// The grid owns cell contents. A single node per nonempty coordinate belongs
// to a sorted row chain and a sorted column chain. Rows own the nodes.
class SparseIndex {
    struct Node {
        int row, col;
        Node *right, *down;
    };
    std::vector<Node*> rows_, cols_;
    std::size_t size_ = 0;

public:
    SparseIndex(int rows, int columns);
    ~SparseIndex();
    SparseIndex(const SparseIndex&) = delete;
    SparseIndex& operator=(const SparseIndex&) = delete;

    void set(int row, int col, bool occupied);
    void clear() noexcept;
    std::size_t size() const noexcept { return size_; }

    template<class Visit>
    void row(int r, Visit visit) const {
        for (const Node* p = rows_.at(r); p; p = p->right)
            visit(p->row, p->col);
    }

    template<class Visit>
    void column(int c, Visit visit) const {
        for (const Node* p = cols_.at(c); p; p = p->down)
            visit(p->row, p->col);
    }
};
