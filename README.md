# Park Equipment Maintenance — CC105 Terminal Assessment 3 (Group 07)

Smart City Infrastructure and Resource Management System, scenario **Group 07: Park Equipment Maintenance**
(playground equipment, benches, irrigation valves). A console app that lets a parks maintenance coordinator
find assets, prioritize service requests and plan crew routes. Supports **SDG 9** (resilient infrastructure).

## 1. Compiler
C++17. Tested with **g++ 13.3** (GCC 9+ or clang 10+ also works).

## 2. Exact build command
Run from the project root (the folder containing `src/`, `include/`, `data/`):

```
g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 -Iinclude src/*.cpp -o parkmaint
```
(`make` runs the same command.) It builds with no warnings.

## 3. Run instructions
```
./parkmaint                 # uses the dataset in ./data
./parkmaint data            # same, dataset path given explicitly
./parkmaint data --echo     # also echoes typed input (useful when piping a script)
./parkmaint data --requests tests/data_t6/requests.csv   # T6 run: request at G has highest priority
```
Menu: 1 Asset entry · 2 Lookup (BST and hash) · 3 Ordered listing · 4 Request entry · 5 Queue preview ·
6 Route preview · 7 Dispatch · 8 Sorted report · 9 Exit · 10 Index diagnostics (hash buckets, BST height).

## 4. Dataset path
`data/` — `locations.csv` (7 locations, first = depot A), `links.csv` (6 two-way links),
`assets.csv` (12 assets), `requests.csv` (6 requests). Separate T6 dataset: `tests/data_t6/requests.csv`.

## Modules
| File | Purpose |
|---|---|
| `include/bst.hpp`, `src/bst.cpp` | Binary search tree index by asset ID (insert, find, in-order) |
| `include/hash_table.hpp`, `src/hash_table.cpp` | Separate-chaining hash table, 11 buckets, `id % 11` |
| `include/heap.hpp`, `src/heap.cpp` | Binary max-heap: urgency first, then earlier arrival |
| `include/graph.hpp`, `src/graph.cpp` | Adjacency list + BFS with FIFO queue and predecessor path rebuild |
| `include/sorting.hpp`, `src/sorting.cpp` | Merge sort: name, then ID tie-breaker |
| `include/system.hpp`, `src/system.cpp` | Ties it together; owns all assets; dispatch logic |
| `include/dataset.hpp`, `src/dataset.cpp` | CSV loader with line-numbered error reports |
| `include/menu.hpp`, `src/menu.cpp`, `src/main.cpp` | Console menu / entry point |

## Tests and memory check
```
make asan && bash tests/run_tests.sh      # T1-T9 under AddressSanitizer + LeakSanitizer + UBSan
valgrind --leak-check=full ./parkmaint data < tests/inputs/t9.txt   # after building with -g
```
Saved results: `docs/memcheck_asan.txt`, `docs/memcheck_valgrind.txt`.

## Live demonstration (Group 07)
Lookup asset 1002 (Slide Tower, damaged) in both indexes, then open the name-sorted inspection report (menu 8).
