#include "quicksort.h"

namespace {
// Original two-ended partition from the coursework, with shorter names.
int partition(std::vector<double>& arr, int l, int r) {
    const double val = arr[l];
    while (l < r) {
        while (l < r && arr[r] > val) --r;
        if (l < r) {
            arr[l] = arr[r];
            ++l;
        }
        while (l < r && arr[l] < val) ++l;
        if (l < r) {
            arr[r] = arr[l];
            --r;
        }
    }
    arr[l] = val;
    return l;
}

void sortRange(std::vector<double>& arr, int begin, int end) {
    if (begin >= end) return;
    int pos = partition(arr, begin, end);
    sortRange(arr, begin, pos - 1);
    sortRange(arr, pos + 1, end);
}
} // namespace

void quicksort(std::vector<double>& values) {
    sortRange(values, 0, static_cast<int>(values.size()) - 1);
}
