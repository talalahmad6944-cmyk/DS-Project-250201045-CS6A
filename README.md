# PSL Cricket Ball-by-Ball Statistics & Record Lookup Engine

**Course:** 209111 — Data Structures (Fall 2026)  
**Institution:** Institute of Space Technology (IST), Department of Computing  
**Instructor:** Hashim Ayub  
**Student:** Talal Ahmed  
**Registration No.:** 250201045  
**Section:** CS6A  
**Repository:** [https://github.com/talalahmad6944-cmyk/DS-Project-250201045-CS6A](https://github.com/talalahmad6944-cmyk/DS-Project-250201045-CS6A)

---

## Problem Statement

Cricket leagues such as the Pakistan Super League (PSL) maintain ball-by-ball historical archives spanning tens to hundreds of thousands of deliveries across multiple seasons. Each delivery has a unique random numeric `ballID` and must support fast **insert**, **search by ID**, **update**, and **delete** operations — along with range queries and season aggregations.

This project implements **three distinct data structures completely from scratch in C++** (no `std::map`, `std::unordered_map`, or `std::vector` inside core structures) and benchmarks them under identical conditions across `N = 250, 1k, 10k, 25k, 50k, 100k` records with **10,000 mixed operations** per scale.

### Record Schema (11 Fields)
`ballID, season, matchID, battingTeam, bowlingTeam, over, ballNumber, batsman, bowler, runs, wicket`

---

## Data Structures Compared (From Scratch in C++)

| Role | Data Structure | File | Avg. Search | Insert | Delete | Key Property |
|---|---|---|---|---|---|---|
| Baseline | Unsorted Dynamic Array | `src/DynamicArray.h` | O(n) | O(1) amortized | O(n) | Contiguous memory, swap-with-last delete, 1/4 shrink |
| Intermediate | Plain Binary Search Tree | `src/BST.h` | O(log n) | O(log n) | O(log n) | Ordered by random `ballID`, 3-case delete, range pruning |
| Optimized | Hash Table (Separate Chaining) | `src/HashTable.h` | O(1) | O(1) | O(1) | Raw `Node**` buckets, prime size `100003`, simple modulo hash |

---

## Repository Structure

```text
DS-Project-250201045-CS6A/
├── src/
│   ├── BallRecord.h       # 11-field record struct & CSV helpers
│   ├── DynamicArray.h     # Baseline: unsorted dynamic array
│   ├── BST.h              # Intermediate: plain BST
│   ├── HashTable.h        # Optimized: separate chaining hash table
│   ├── Benchmark.h        # Automated 10,000+ mixed-op stress harness & CSV export
│   └── main.cpp           # Interactive CLI menu for Viva demos
├── data_scripts/
│   ├── generate_data.cpp  # Deterministic synthetic PSL CSV generator (100k shuffled IDs)
│   └── generate_charts.cpp# Generates vector SVG plots from benchmark CSVs
├── data/
│   └── psl_sample_100.csv # 100-row sample CSV (100k file generated locally)
├── benchmarks/
│   ├── benchmark_results.csv
│   ├── collision_analysis.csv
│   ├── charts_overview.svg
│   └── collision_chart.svg
├── report/
│   └── 250201045_TalalAhmed_CS6A_Report.pdf
├── .gitignore
└── README.md
```

---

## Build & Run Commands

Requires a C++17 compiler (tested with `g++ 16.1.0`, MinGW-W64 on Windows 11):

```bash
# 1. Generate the 100,000-record shuffled synthetic PSL archive
g++ -std=c++17 -O2 -Wall -Wextra data_scripts/generate_data.cpp -o generate_data.exe
./generate_data.exe 100000 data/psl_balls_100k.csv

# 2. Compile and run the interactive CLI & benchmark engine
g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp -o psl_engine.exe
./psl_engine.exe

# 3. Regenerate SVG benchmark charts from exported CSVs
g++ -std=c++17 -O2 -Wall -Wextra data_scripts/generate_charts.cpp -o generate_charts.exe
./generate_charts.exe
```

---

## Empirical Benchmark Summary (`10,000` Mixed Ops per `N`)

| N | Dynamic Array (Mixed / Load / RAM) | BST (Mixed / Load / Height / RAM) | Hash Table (Mixed / Load / Coll / RAM) |
|---:|---|---|---|
| 250 | 7.92 ms / 0.11 ms / **0.04 MB** | 23.78 ms / 0.09 ms / h=17 / 0.04 MB | **1.23 ms** / 0.08 ms / c=1 / 0.80 MB |
| 1,000 | 8.81 ms / 0.40 ms / **0.16 MB** | 23.64 ms / 0.33 ms / h=22 / 0.17 MB | **0.79 ms** / 0.26 ms / c=9 / 0.92 MB |
| 10,000 | 115.64 ms / 5.52 ms / 2.50 MB | 37.04 ms / 6.96 ms / h=30 / **1.68 MB** | **1.89 ms** / 3.93 ms / c=182 / 2.37 MB |
| 25,000 | 316.91 ms / 17.68 ms / 5.00 MB | 42.71 ms / 18.08 ms / h=35 / **4.20 MB** | **1.33 ms** / 7.99 ms / c=492 / 4.77 MB |
| 50,000 | 1,166.59 ms / 32.79 ms / 10.00 MB | 25.90 ms / 43.81 ms / h=38 / **8.39 MB** | **2.76 ms** / 18.99 ms / c=951 / 8.77 MB |
| 100,000 | 4,676.66 ms / 67.83 ms / 20.00 MB | 46.73 ms / 160.83 ms / h=40 / **16.78 MB** | **2.06 ms** / 47.76 ms / c=1975 / **16.78 MB** |

### Verdict at `N = 100,000`
- **Best (Primary ID Lookup & Mixed Ops):** **Hash Table** (`2.06 ms` — **~2,268× faster** than Dynamic Array and **~22.7× faster** than BST).
- **Worst (Primary ID Lookup & Mixed Ops):** **Unsorted Dynamic Array** (`4,676.66 ms`).
- **Best (Range Query `[100001, 100500]`):** **BST** (`0.054 ms` via branch pruning vs. `1.286 ms` Array, `3.164 ms` Hash Table).
- **Best (Full Season Scan):** **Dynamic Array** (`2.799 ms` due to contiguous memory & CPU cache locality).
- **Crossover Threshold:** Up to `N = 1,000`, Dynamic Array beats BST on mixed ops (`8.81 ms` vs. `23.64 ms`) and uses **20× less RAM** than fixed-size Hash Table at `N = 250`. Between `N = 1,000` and `N = 10,000`, BST overtakes Dynamic Array decisively.

![Benchmark Overview Charts](benchmarks/charts_overview.svg)

![Hash Table Collision Analysis](benchmarks/collision_chart.svg)

---

## License / Declaration
Developed individually for **IST 209111 Data Structures (Fall 2026)**. Synthetic dataset generated locally by `data_scripts/generate_data.cpp` (seed `42`). See [report/250201045_TalalAhmed_CS6A_Report.pdf](report/250201045_TalalAhmed_CS6A_Report.pdf) for full complexity derivations, trade-offs, and AI disclosure.
