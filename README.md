# Sparse Sheet

**Chuwei Feng (冯楚惟)** · C++17 and Qt Widgets · Independent data structures project

A small desktop spreadsheet with a cross-linked index for nonempty cells. A follow-up experiment asks when visiting only occupied coordinates is faster than scanning a contiguous array. On a 512 × 512 synthetic grid, the index was faster at 5% occupancy and slower at 10%, even though it still visited roughly one tenth of the positions.

![Sparse Sheet showing the mean of the ten selected sensor counts in B2 through B11](examples/sheet.png)

## Try the sample

Open [coverage.tsv](examples/coverage.tsv) from **File → Open**. It contains ten paired sensor counts from my wireless sensor network course project. Columns B, C and D show a genetic algorithm with random repair, one with greedy repair and standalone greedy selection. Column E gives the difference between D and B.

1. Select **B2 through B11**. The status bar reports 10 numeric values, a sum of 284 and a mean of 28.4.
2. Enter `=(D2-B2)/D2*100` in F2. The result is about 15.15, the percentage reduction on the first layout.
3. Click F12 and use **Calculate → Column above → Mean** after adding more values to column F. Text and empty cells are excluded.

## Build

Use a C++17 compiler with floating-point `std::from_chars`, CMake 3.20 or newer for the commands below, and a Qt Widgets development kit. CMake looks for Qt 6 or Qt 5. If Qt is outside the default search path, pass the kit root as `-DCMAKE_PREFIX_PATH=/path/to/qt`. Use a shell where the Qt runtime libraries and platform plugins are available.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_TRY_COMPILE_CONFIGURATION=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Run `./build/sparse_sheet examples/coverage.tsv` with a single-configuration generator. With a multi-configuration Visual Studio build, use `build/Release/sparse_sheet.exe examples/coverage.tsv`. The local GUI check used Qt 5.9.7, MSVC 19.52 and Ninja on Windows x64. The Qt 6 configuration has not been tested locally.

The index, formula engine, numeric sort and benchmark run without Qt.

```bash
cmake -S . -B build-core -DBUILD_GUI=OFF -DCMAKE_BUILD_TYPE=Release -DCMAKE_TRY_COMPILE_CONFIGURATION=Release
cmake --build build-core --config Release
ctest --test-dir build-core -C Release --output-on-failure
./build-core/index_bench
```

For Visual Studio's multi-configuration generator the benchmark is `build-core/Release/index_bench.exe`.

## Design decisions

| Component | Behavior and trade-off |
| --- | --- |
| [Sparse index](src/index.cpp) | One node per occupied coordinate. Rows own their nodes and columns link the same nodes in row order. Inserting or deleting can scan both chains. The Qt widget still holds the values. |
| [Formula evaluation](src/formula.cpp) | An operator stack converts infix input to postfix. A second stack evaluates arithmetic, parentheses, unary signs and A1-style references. Empty references read as zero. Invalid input returns `#ERROR` in the UI. |
| [Sorting](src/quicksort.cpp) | A first-element pivot partitions numeric values. Each selected row or column is sorted independently, then text and blanks follow. Worst-case work is quadratic, acceptable here for lines of at most 30 cells. |
| [Qt window](src/window.cpp) | Editing maintains the index. Selected ranges support sum, mean, minimum, maximum and clipboard operations. Block calculations use the empty cell just right of the selection's bottom row. |

The 30 × 26 sheet evaluates a formula once and stores its result. Changing an input later does not update prior results. Saving writes populated values only, in UTF-8 records of `value<TAB>zero-based row<TAB>zero-based column`. The sparse file format omits styling and cannot store embedded tabs or line breaks. Clipboard transfers use ordinary rectangular TSV.

## Evidence

The [benchmark note](bench/README.md) gives the workload, raw timings and limitations. The [core test](tests/core_tests.cpp) compares both index directions with a dense reference after 10,000 seeded edits. The [GUI test](tests/gui_tests.cpp) exercises formula input, selection statistics, sorting, file round trips and malformed records using the example above.

I built the original Qt spreadsheet independently in 2023. This edition extracts the algorithms from the window class, revises input handling and memory ownership, adds English menus and live selection statistics, and includes the experiments and tests. [Coursework excerpts](docs/coursework.md) trace the main algorithms back to the original source.
