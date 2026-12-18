#include "formula.h"
#include "index.h"
#include "quicksort.h"

#include <algorithm>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

void require(bool ok) {
    if (!ok) throw std::runtime_error("Unexpected result");
}

void indexTest() {
    constexpr int rows = 30, cols = 26;
    SparseIndex grid(rows, cols);
    bool dense[rows][cols] = {};
    std::mt19937 gen(2023);
    for (int edit = 0; edit < 10000; ++edit) {
        int r = gen() % rows, c = gen() % cols;
        dense[r][c] = (gen() % 2) != 0;
        grid.set(r, c, dense[r][c]);
        // Compare both traversal orders after each edit, including repeated edits.
        std::vector<int> expected, actual;
        for (int j = 0; j < cols; ++j)
            if (dense[r][j]) expected.push_back(j);
        grid.row(r, [&](int i, int j) { require(i == r); actual.push_back(j); });
        require(expected == actual);
        expected.clear();
        actual.clear();
        for (int i = 0; i < rows; ++i)
            if (dense[i][c]) expected.push_back(i);
        grid.column(c, [&](int i, int j) { require(c == j); actual.push_back(i); });
        require(expected == actual);
    }
    std::size_t count = 0;
    for (auto& row : dense)
        for (bool present : row) count += present;
    require(grid.size() == count);
    grid.clear();
    require(grid.size() == 0);
    grid.set(0, 0, true);
    require(grid.size() == 1);
}

void formulaTest() {
    auto lookup = [](int r, int c) { return 10.0 * r + c; };
    require(evaluate("=(B3 - A2)*2 + 1", lookup) == 23.0);
    require(evaluate("=-2.5*-(2+1)", lookup) == 7.5);
    require(evaluate("=16/4/2-4", lookup) == -2.0);
    for (const char* expr : {"=1/0", "=1+(", "=2)", "=()", "=3*", "=B0", "=2 4", "=A1+B", "=1e400"}) {
        bool rejected = false;
        try { evaluate(expr, lookup); }
        catch (const std::exception&) { rejected = true; }
        require(rejected);
    }
}

int main() {
    indexTest();
    formulaTest();
    std::mt19937 gen(23);
    for (int n = 0; n <= 30; ++n) {
        std::vector<double> input;
        for (int i = 0; i < n; ++i) input.push_back(int(gen() % 7) - 3);
        auto expected = input;
        std::sort(expected.begin(), expected.end());
        quicksort(input);
        require(input == expected);
    }
    std::cout << "Passed index, formula and sorting checks\n";
}
