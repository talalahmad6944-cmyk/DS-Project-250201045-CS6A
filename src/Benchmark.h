#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
#include <random>
#include <iomanip>
#include <filesystem>

#include "BallRecord.h"
#include "DynamicArray.h"
#include "BST.h"
#include "HashTable.h"

using namespace std;

// One mixed operation used in the stress benchmark (identical across all 3 structures)
struct BenchmarkOp {
    char type;         // 'S' = Search, 'I' = Insert, 'U' = Update, 'D' = Delete
    int ballID;
    BallRecord record; // Used when type == 'I'
    int newRuns;       // Used when type == 'U'
    bool newWicket;    // Used when type == 'U'
};

// Stores benchmark metrics for one data structure at one dataset size N
struct BenchResult {
    int N;
    string structure;
    double loadMs;
    double mixedOpsMs;
    double rangeQueryMs;
    double seasonScanMs;
    double memoryMB;
    long long collisions;
    int bstHeight;
    double loadFactor;
};

// Loads up to `maxRecords` valid BallRecords from a CSV file into `out`.
// Note: std::vector is used ONLY as the file I/O buffer, never inside the 3 core structures.
inline bool loadRecordsFromCSV(const string& filePath, int maxRecords, vector<BallRecord>& out) {
    out.clear();
    ifstream file(filePath);
    if (!file.is_open()) {
        cout << "Error: Could not open CSV file: " << filePath << "\n";
        return false;
    }

    string line;
    getline(file, line); // Skip CSV header row

    BallRecord rec;
    while (getline(file, line)) {
        if (maxRecords > 0 && static_cast<int>(out.size()) >= maxRecords) {
            break;
        }
        if (parseCSVLine(line, rec)) {
            out.push_back(rec);
        }
    }

    file.close();
    return !out.empty();
}

// Creates a deterministic list of `numOps` mixed operations:
// 50% Search (hit & miss), 20% Insert (new IDs), 15% Update, 15% Delete
inline vector<BenchmarkOp> generateMixedOps(const vector<BallRecord>& base, int numOps, unsigned int seed = 123) {
    vector<BenchmarkOp> ops;
    ops.reserve(numOps);

    mt19937 rng(seed);
    int baseSize = static_cast<int>(base.size());
    uniform_int_distribution<int> pctDist(1, 100);
    uniform_int_distribution<int> idxDist(0, baseSize - 1);
    uniform_int_distribution<int> runsDist(0, 6);

    int nextNewID = 500001; // Guaranteed fresh IDs (dataset IDs are 100001..200000)

    for (int i = 0; i < numOps; i++) {
        BenchmarkOp op;
        int p = pctDist(rng);

        if (p <= 50) {
            // 50% Search (40% hit, 10% miss)
            op.type = 'S';
            if (p <= 40) {
                op.ballID = base[idxDist(rng)].ballID;
            } else {
                op.ballID = 900000 + i; // Guaranteed miss
            }
            op.newRuns = 0;
            op.newWicket = false;
        } else if (p <= 70) {
            // 20% Insert new unique record
            op.type = 'I';
            op.ballID = nextNewID++;
            op.record = BallRecord(
                op.ballID, 2025, 999,
                "Lahore Qalandars", "Karachi Kings",
                10, (i % 6) + 1,
                "Babar Azam", "Shaheen Afridi",
                runsDist(rng), false
            );
            op.newRuns = 0;
            op.newWicket = false;
        } else if (p <= 85) {
            // 15% Update existing record
            op.type = 'U';
            op.ballID = base[idxDist(rng)].ballID;
            op.newRuns = runsDist(rng);
            op.newWicket = (i % 10 == 0);
        } else {
            // 15% Delete existing record
            op.type = 'D';
            op.ballID = base[idxDist(rng)].ballID;
            op.newRuns = 0;
            op.newWicket = false;
        }

        ops.push_back(op);
    }

    return ops;
}

// Helper to convert chrono duration to milliseconds
inline double elapsedMs(chrono::steady_clock::time_point start,
                        chrono::steady_clock::time_point end) {
    return chrono::duration<double, milli>(end - start).count();
}

// Runs the full benchmark suite across multiple N values and exports CSV logs.
inline bool runFullBenchmark(const string& csvPath,
                             const string& outputCSV = "benchmarks/benchmark_results.csv",
                             const string& collisionCSV = "benchmarks/collision_analysis.csv",
                             int mixedOpsCount = 10000) {
    // Load the full 100k dataset once into memory buffer
    vector<BallRecord> fullData;
    cout << "\nLoading dataset for benchmark from: " << csvPath << " ...\n";
    if (!loadRecordsFromCSV(csvPath, 100000, fullData)) {
        return false;
    }
    cout << "Loaded " << fullData.size() << " records.\n";

    // Include small N (250, 1000) to observe crossover threshold + required 10k..100k
    int sizes[] = {250, 1000, 10000, 25000, 50000, 100000};
    int numSizes = 6;

    // Range query window (same fixed width of 500 IDs for fair comparison)
    const int RANGE_MIN = 100001;
    const int RANGE_MAX = 100500;
    const int TARGET_SEASON = 2020;

    vector<BenchResult> results;

    cout << "\nRunning benchmark (" << mixedOpsCount << " mixed ops per N)...\n\n";
    cout << left
         << setw(8)  << "N"
         << setw(15) << "Structure"
         << right
         << setw(11) << "Load(ms)"
         << setw(12) << "Mixed(ms)"
         << setw(11) << "Range(ms)"
         << setw(12) << "Season(ms)"
         << setw(10) << "RAM(MB)"
         << setw(10) << "Coll/Hgt"
         << "\n";
    cout << string(89, '-') << "\n";

    for (int s = 0; s < numSizes; s++) {
        int N = sizes[s];
        if (N > static_cast<int>(fullData.size())) {
            continue;
        }

        // Exact same slice of N records & exact same mixed ops for all 3 structures
        vector<BallRecord> subset(fullData.begin(), fullData.begin() + N);
        vector<BenchmarkOp> ops = generateMixedOps(subset, mixedOpsCount, 123 + s);

        // ---------------- 1. Unsorted Dynamic Array ----------------
        {
            DynamicArray arr(16);
            auto t1 = chrono::steady_clock::now();
            for (int i = 0; i < N; i++) {
                arr.insert(subset[i], false); // verified unique CSV -> O(1) amortized
            }
            auto t2 = chrono::steady_clock::now();

            double memMB = arr.getMemoryMB();

            auto t3 = chrono::steady_clock::now();
            for (int i = 0; i < mixedOpsCount; i++) {
                const BenchmarkOp& op = ops[i];
                if (op.type == 'S')      arr.search(op.ballID);
                else if (op.type == 'I') arr.insert(op.record, false);
                else if (op.type == 'U') arr.update(op.ballID, op.newRuns, op.newWicket);
                else if (op.type == 'D') arr.remove(op.ballID);
            }
            auto t4 = chrono::steady_clock::now();

            auto t5 = chrono::steady_clock::now();
            volatile int rq = arr.rangeQuery(RANGE_MIN, RANGE_MAX);
            (void)rq;
            auto t6 = chrono::steady_clock::now();

            int b = 0, w = 0;
            long long r = 0;
            auto t7 = chrono::steady_clock::now();
            arr.seasonStats(TARGET_SEASON, b, r, w);
            auto t8 = chrono::steady_clock::now();
            volatile long long sinkArr = b + r + w;
            (void)sinkArr;

            BenchResult res = {
                N, "DynamicArray",
                elapsedMs(t1, t2), elapsedMs(t3, t4),
                elapsedMs(t5, t6), elapsedMs(t7, t8),
                memMB, 0, 0, 0.0
            };
            results.push_back(res);
        }

        // ---------------- 2. Plain Binary Search Tree ----------------
        {
            BST tree;
            auto t1 = chrono::steady_clock::now();
            for (int i = 0; i < N; i++) {
                tree.insert(subset[i]);
            }
            auto t2 = chrono::steady_clock::now();

            double memMB = tree.getMemoryMB();
            int height = tree.getHeight();

            auto t3 = chrono::steady_clock::now();
            for (int i = 0; i < mixedOpsCount; i++) {
                const BenchmarkOp& op = ops[i];
                if (op.type == 'S')      tree.search(op.ballID);
                else if (op.type == 'I') tree.insert(op.record);
                else if (op.type == 'U') tree.update(op.ballID, op.newRuns, op.newWicket);
                else if (op.type == 'D') tree.remove(op.ballID);
            }
            auto t4 = chrono::steady_clock::now();

            auto t5 = chrono::steady_clock::now();
            volatile int rq = tree.rangeQuery(RANGE_MIN, RANGE_MAX);
            (void)rq;
            auto t6 = chrono::steady_clock::now();

            int b = 0, w = 0;
            long long r = 0;
            auto t7 = chrono::steady_clock::now();
            tree.seasonStats(TARGET_SEASON, b, r, w);
            auto t8 = chrono::steady_clock::now();
            volatile long long sinkBST = b + r + w;
            (void)sinkBST;

            BenchResult res = {
                N, "BST",
                elapsedMs(t1, t2), elapsedMs(t3, t4),
                elapsedMs(t5, t6), elapsedMs(t7, t8),
                memMB, 0, height, 0.0
            };
            results.push_back(res);
        }

        // ---------------- 3. Hash Table (Separate Chaining) ----------------
        {
            HashTable ht(100003);
            auto t1 = chrono::steady_clock::now();
            for (int i = 0; i < N; i++) {
                ht.insert(subset[i]);
            }
            auto t2 = chrono::steady_clock::now();

            double memMB = ht.getMemoryMB();
            double lf = ht.getLoadFactor();

            auto t3 = chrono::steady_clock::now();
            for (int i = 0; i < mixedOpsCount; i++) {
                const BenchmarkOp& op = ops[i];
                if (op.type == 'S')      ht.search(op.ballID);
                else if (op.type == 'I') ht.insert(op.record);
                else if (op.type == 'U') ht.update(op.ballID, op.newRuns, op.newWicket);
                else if (op.type == 'D') ht.remove(op.ballID);
            }
            auto t4 = chrono::steady_clock::now();

            long long totalColl = ht.getCollisions(); // Includes collisions from new inserts 500001+

            auto t5 = chrono::steady_clock::now();
            volatile int rq = ht.rangeQuery(RANGE_MIN, RANGE_MAX);
            (void)rq;
            auto t6 = chrono::steady_clock::now();

            int b = 0, w = 0;
            long long r = 0;
            auto t7 = chrono::steady_clock::now();
            ht.seasonStats(TARGET_SEASON, b, r, w);
            auto t8 = chrono::steady_clock::now();
            volatile long long sinkHT = b + r + w;
            (void)sinkHT;

            BenchResult res = {
                N, "HashTable",
                elapsedMs(t1, t2), elapsedMs(t3, t4),
                elapsedMs(t5, t6), elapsedMs(t7, t8),
                memMB, totalColl, 0, lf
            };
            results.push_back(res);
        }

        // Print results for this N
        for (int k = 0; k < 3; k++) {
            const BenchResult& r = results[results.size() - 3 + k];
            cout << left  << setw(8)  << r.N
                 << setw(15) << r.structure
                 << right << fixed << setprecision(3)
                 << setw(11) << r.loadMs
                 << setw(12) << r.mixedOpsMs
                 << setw(11) << r.rangeQueryMs
                 << setw(12) << r.seasonScanMs
                 << setw(10) << r.memoryMB
                 << setw(10);
            if (r.structure == "BST")            cout << ("h=" + to_string(r.bstHeight));
            else if (r.structure == "HashTable") cout << ("c=" + to_string(r.collisions));
            else                                 cout << "-";
            cout << "\n";
        }
        cout << string(89, '-') << "\n";
    }

    // Export main benchmark CSV
    filesystem::path outPath(outputCSV);
    if (outPath.has_parent_path()) {
        filesystem::create_directories(outPath.parent_path());
    }
    ofstream outFile(outputCSV);
    if (!outFile.is_open()) {
        cout << "Error: Could not write benchmark CSV: " << outputCSV << "\n";
        return false;
    }

    outFile << "N,Structure,LoadMs,MixedOpsMs,RangeQueryMs,SeasonScanMs,MemoryMB,Collisions,BSTHeight,LoadFactor\n";
    outFile << fixed << setprecision(4);
    for (size_t i = 0; i < results.size(); i++) {
        const BenchResult& r = results[i];
        outFile << r.N << ","
                << r.structure << ","
                << r.loadMs << ","
                << r.mixedOpsMs << ","
                << r.rangeQueryMs << ","
                << r.seasonScanMs << ","
                << r.memoryMB << ","
                << r.collisions << ","
                << r.bstHeight << ","
                << r.loadFactor << "\n";
    }
    outFile.close();

    // Extra short experiment: Hash Table collision behavior vs prime tableSize at full N
    int tableSizes[] = {10007, 25013, 50021, 100003};
    ofstream colFile(collisionCSV);
    if (colFile.is_open()) {
        colFile << "TableSize,Records,LoadFactor,Collisions,MaxChainLength,EmptyBuckets,MemoryMB\n";
        colFile << fixed << setprecision(4);

        cout << "\nHash Table Collision Analysis (N = " << fullData.size() << "):\n";
        cout << left  << setw(11) << "TableSize"
             << right << setw(12) << "LoadFactor"
             << setw(12) << "Collisions"
             << setw(10) << "MaxChain"
             << setw(14) << "EmptyBuckets"
             << setw(10) << "RAM(MB)" << "\n";
        cout << string(69, '-') << "\n";

        for (int i = 0; i < 4; i++) {
            HashTable ht(tableSizes[i]);
            for (size_t j = 0; j < fullData.size(); j++) {
                ht.insert(fullData[j]);
            }
            colFile << ht.getTableSize() << ","
                    << ht.getSize() << ","
                    << ht.getLoadFactor() << ","
                    << ht.getCollisions() << ","
                    << ht.getMaxChainLength() << ","
                    << ht.getEmptyBuckets() << ","
                    << ht.getMemoryMB() << "\n";

            cout << left  << setw(11) << ht.getTableSize()
                 << right << fixed << setprecision(3)
                 << setw(12) << ht.getLoadFactor()
                 << setw(12) << ht.getCollisions()
                 << setw(10) << ht.getMaxChainLength()
                 << setw(14) << ht.getEmptyBuckets()
                 << setw(10) << ht.getMemoryMB() << "\n";
        }
        colFile.close();
    }

    cout << "\nExported:\n"
         << "  - " << outputCSV << "\n"
         << "  - " << collisionCSV << "\n";
    return true;
}

#endif // BENCHMARK_H
