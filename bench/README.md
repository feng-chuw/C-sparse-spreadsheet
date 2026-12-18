# When does the index pay for itself?

The cross-linked list skips empty cells at the cost of a pointer traversal and an indirect value lookup. How sparse must a grid be for that trade to help a scan?

## One measured workload

On a 512 × 512 matrix, visit all rows and then all columns. Both methods sum the same positive integers from the same row-major array, where empty cells contain zero. The dense loop visits every position. The index loop walks the two chains and reads only occupied coordinates. Each trial must match twice the checksum computed when the data were generated.

| Target occupancy | Dense visits | Indexed visits | Dense median (µs) | Indexed median (µs) |
| ---: | ---: | ---: | ---: | ---: |
| 0.1% | 524,288 | 524 | 238.7 | 1.2 |
| 0.5% | 524,288 | 2,620 | 250.6 | 4.2 |
| 1% | 524,288 | 5,242 | 247.0 | 8.0 |
| 2% | 524,288 | 10,484 | 231.8 | 21.6 |
| 5% | 524,288 | 26,214 | 227.6 | 95.2 |
| 10% | 524,288 | 52,428 | 251.0 | 353.6 |
| 25% | 524,288 | 131,072 | 227.9 | 1226.1 |
| 50% | 524,288 | 262,144 | 298.6 | 7063.5 |
| 90% | 524,288 | 471,858 | 819.8 | 72875.1 |

At 5%, the linked scan took 95.2 µs against 227.6 µs for the dense loop. At 10%, the index visited 52,428 positions against 524,288 and still took 353.6 µs against 251.0 µs. Fewer visits alone did not predict lower latency. Scattered allocation and memory locality are possible explanations. This experiment collected no hardware counters.

## Reproduce and interpret

The [benchmark](index_bench.cpp) uses one position permutation from a Mersenne Twister seeded with 202305. Denser grids take longer prefixes of that permutation. Each occupancy uses four warm-up passes and 31 timed passes per method, alternating which method runs first. The [recorded medians](results.csv) are nanoseconds per complete row-plus-column scan on Windows x64, MSVC 19.52, Release. Standard libraries can implement shuffling differently.

Run `index_bench` from the [headless build](../README.md#build) to generate CSV on standard output. Record compiler, optimization level and hardware when comparing runs.

This times traversal after construction. It excludes allocation, updates, formatting, Qt rendering and the cost of maintaining the index. The 512 × 512 workload exercises the same index class used by the 30 × 26 editor. These observations apply to one machine and one layout sequence. They give no universal density threshold or desktop speedup.
