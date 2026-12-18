#include "index.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
constexpr int side = 512, cells = side * side;
using Clock = std::chrono::steady_clock;
using Sum = std::int64_t;

template<class Scan>
long long timed(Scan scan, Sum expected) {
    const auto start = Clock::now();
    auto result = scan();
    const auto stop = Clock::now();
    if (result != expected) throw std::runtime_error("Scan disagrees with input checksum");
    return std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start).count();
}

long long median(std::vector<long long> samples) {
    std::sort(samples.begin(), samples.end());
    return samples[samples.size() / 2];
}

void compare(int perMille, const std::vector<int>& order) {
    std::vector<int> values(cells, 0);
    SparseIndex index(side, side);
    Sum expected = 0;
    for (int i = 0; i < cells * perMille / 1000; ++i) {
        int pos = order[i];
        values[pos] = 1 + pos % 97;
        index.set(pos / side, pos % side, true);
        expected += values[pos];
    }
    // Use the same backing array. Empty positions are represented by zeros.
    // A pass touches every row, then every column. Each value contributes twice.
    const auto dense = [&] {
        Sum sum = 0;
        for (int r = 0; r < side; ++r)
            for (int c = 0; c < side; ++c) sum += values[r * side + c];
        for (int c = 0; c < side; ++c)
            for (int r = 0; r < side; ++r) sum += values[r * side + c];
        return sum;
    };
    const auto linked = [&] {
        Sum sum = 0;
        auto add = [&](int r, int c) { sum += values[r * side + c]; };
        for (int r = 0; r < side; ++r) index.row(r, add);
        for (int c = 0; c < side; ++c) index.column(c, add);
        return sum;
    };
    std::vector<long long> contiguous, sparse;
    for (int trial = -4; trial < 31; ++trial) {
        long long d, s;
        if (trial % 2 == 0) {
            d = timed(dense, expected * 2);
            s = timed(linked, expected * 2);
        } else {
            s = timed(linked, expected * 2);
            d = timed(dense, expected * 2);
        }
        if (trial >= 0) {
            contiguous.push_back(d);
            sparse.push_back(s);
        }
    }
    std::cout << perMille / 10.0 << ',' << 2 * cells << ',' << 2 * index.size()
              << ',' << median(contiguous) << ',' << median(sparse) << '\n';
}
} // namespace

int main() {
    std::mt19937 rng(202305);
    std::vector<int> order(cells);
    std::iota(order.begin(), order.end(), 0);
    std::shuffle(order.begin(), order.end(), rng);
    std::cout << "target_density_pct,dense_visits,index_visits,dense_ns,index_ns\n";
    for (int perMille : {1, 5, 10, 20, 50, 100, 250, 500, 900}) compare(perMille, order);
}
