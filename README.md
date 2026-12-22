# PSL Cricket Ball-by-Ball Statistics & Record Lookup Engine

**Course:** 209111 — Data Structures (Fall 2026)  
**Institution:** Institute of Space Technology (IST), Department of Computing  
**Instructor:** Hashim Ayub  
**Student:** Talal Ahmed  
**Section:** CS6A  
**Registration No.:** 250201045  
**Repository:** [DS-Project-250201045-CS6A](https://github.com/talalahmad6944-cmyk/DS-Project-250201045-CS6A)

---

## Problem Statement

Cricket leagues such as the Pakistan Super League (PSL) generate hundreds of ball-by-ball records per match and tens to hundreds of thousands of records across multi-season historical archives. Each ball is uniquely identified by a random `ballID` and supports frequent **insert**, **search by ID**, **update**, and **delete** operations.

This project implements and benchmarks **three distinct data structures from scratch in C++** on the exact same dataset and workload (`N = 10k, 25k, 50k, 100k` records + `10,000+` mixed operations) to bridge theoretical Big-O complexity with real-world execution time and memory usage.

### Record Schema
`ballID, season, matchID, battingTeam, bowlingTeam, over, ballNumber, batsman, bowler, runs, wicket`

---

## Data Structures Compared (From Scratch in C++)

| Role | Data Structure | Avg. Search | Insert | Delete | Notes |
|---|---|---|---|---|---|
| Baseline | Unsorted Dynamic Array | O(n) | O(1) amortized | O(n) | Contiguous memory, swap-with-last delete |
| Intermediate | Binary Search Tree (Plain) | O(log n) | O(log n) | O(log n) | Random unique IDs; supports sorted traversal & range queries |
| Optimized | Hash Table (Separate Chaining) | O(1) | O(1) | O(1) | Prime table size, manual singly linked list buckets, collision tracking |

---

## Repository Structure

```text
DS-Project-250201045-CS6A/
├── src/            # C++ source code (Record, 3 data structures, benchmark engine, CLI)
├── data_scripts/   # Synthetic dataset generator & plot scripts
├── benchmarks/     # Exported CSV timing/memory logs & generated charts
├── report/         # Final technical report (PDF, 6 sections)
├── .gitignore
└── README.md
```

---

## Build & Run

*(Will be finalized once source files are added.)*

```bash
g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp -o psl_engine.exe
./psl_engine.exe
```

---

## Benchmark Summary

*(To be populated after running the 10k / 25k / 50k / 100k stress benchmarks.)*

| N | Dynamic Array (ms / MB) | BST (ms / MB) | Hash Table (ms / MB) |
|---|---|---|---|
| 10,000 | — | — | — |
| 25,000 | — | — | — |
| 50,000 | — | — | — |
| 100,000 | — | — | — |
