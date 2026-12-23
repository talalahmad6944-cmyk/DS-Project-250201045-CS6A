#include <iostream>
#include <string>
#include <chrono>
#include <iomanip>
#include <limits>

#include "BallRecord.h"
#include "DynamicArray.h"
#include "BST.h"
#include "HashTable.h"
#include "Benchmark.h"

using namespace std;

// Safe integer input helper (prevents infinite loops if user types text)
int readInt(const string& prompt) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value) {
            return value;
        }
        cout << "Invalid input! Please enter a valid number.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

void printMenu() {
    cout << "\n=============================================\n"
         << "  PSL Ball-by-Ball Record Lookup Engine\n"
         << "  Dynamic Array  |  BST  |  Hash Table\n"
         << "=============================================\n"
         << "  1. Load Dataset from CSV\n"
         << "  2. Search Record by Ball ID (Compare All 3)\n"
         << "  3. Insert New Ball Record\n"
         << "  4. Update Record by Ball ID (Runs/Wicket)\n"
         << "  5. Delete Record by Ball ID\n"
         << "  6. Range Query [minID, maxID] (BST Showcase)\n"
         << "  7. Season Stats Summary (Hash Limitation)\n"
         << "  8. Show Structure Diagnostics & Memory\n"
         << "  9. Run Full Benchmark Suite & Export CSV\n"
         << " 10. Exit\n"
         << "---------------------------------------------\n";
}

int main() {
    DynamicArray arr(16);
    BST bst;
    HashTable ht(100003);

    string defaultCSV = "data/psl_balls_100k.csv";
    bool dataLoaded = false;

    while (true) {
        printMenu();
        int choice = readInt("Enter choice (1-10): ");

        if (choice == 1) {
            cout << "Choose dataset size:\n"
                 << "  1. 10,000 records\n"
                 << "  2. 25,000 records\n"
                 << "  3. 50,000 records\n"
                 << "  4. 100,000 records\n"
                 << "  5. Custom sample (data/psl_sample_100.csv)\n";
            int sizeOpt = readInt("Select (1-5): ");

            string path = defaultCSV;
            int limit = 100000;
            if (sizeOpt == 1)      limit = 10000;
            else if (sizeOpt == 2) limit = 25000;
            else if (sizeOpt == 3) limit = 50000;
            else if (sizeOpt == 4) limit = 100000;
            else if (sizeOpt == 5) { path = "data/psl_sample_100.csv"; limit = 100; }
            else { cout << "Invalid option.\n"; continue; }

            vector<BallRecord> records;
            if (!loadRecordsFromCSV(path, limit, records)) {
                cout << "Tip: Generate 100k CSV first using data_scripts/generate_data.cpp\n";
                continue;
            }

            arr.clear();
            bst.clear();
            ht.clear();

            auto t1 = chrono::steady_clock::now();
            for (size_t i = 0; i < records.size(); i++) arr.insert(records[i], false);
            auto t2 = chrono::steady_clock::now();

            auto t3 = chrono::steady_clock::now();
            for (size_t i = 0; i < records.size(); i++) bst.insert(records[i]);
            auto t4 = chrono::steady_clock::now();

            auto t5 = chrono::steady_clock::now();
            for (size_t i = 0; i < records.size(); i++) ht.insert(records[i]);
            auto t6 = chrono::steady_clock::now();

            dataLoaded = true;
            cout << fixed << setprecision(3)
                 << "\nLoaded " << records.size() << " records into all 3 structures!\n"
                 << "  Dynamic Array load time : " << elapsedMs(t1, t2) << " ms\n"
                 << "  BST load time           : " << elapsedMs(t3, t4) << " ms (height=" << bst.getHeight() << ")\n"
                 << "  Hash Table load time    : " << elapsedMs(t5, t6) << " ms (collisions=" << ht.getCollisions() << ")\n";
        }
        else if (choice == 2) {
            if (!dataLoaded) { cout << "Please load dataset first (Option 1).\n"; continue; }
            int id = readInt("Enter Ball ID to search (e.g., 100050): ");

            auto t1 = chrono::steady_clock::now();
            BallRecord* r1 = arr.search(id);
            auto t2 = chrono::steady_clock::now();
            double us1 = chrono::duration<double, micro>(t2 - t1).count();

            auto t3 = chrono::steady_clock::now();
            BallRecord* r2 = bst.search(id);
            auto t4 = chrono::steady_clock::now();
            double us2 = chrono::duration<double, micro>(t4 - t3).count();

            auto t5 = chrono::steady_clock::now();
            BallRecord* r3 = ht.search(id);
            auto t6 = chrono::steady_clock::now();
            double us3 = chrono::duration<double, micro>(t6 - t5).count();

            if (r3 != nullptr) {
                printBallRecord(*r3);
            } else {
                cout << "Record with Ball ID " << id << " NOT found.\n";
            }

            cout << fixed << setprecision(2)
                 << "Lookup Comparison (microseconds & key comparisons):\n"
                 << "  Dynamic Array : " << us1 << " us | comps = " << arr.getLastComparisons()
                 << (r1 ? " [FOUND]" : " [MISS]") << "\n"
                 << "  BST           : " << us2 << " us | comps = " << bst.getLastComparisons()
                 << (r2 ? " [FOUND]" : " [MISS]") << "\n"
                 << "  Hash Table    : " << us3 << " us | comps = " << ht.getLastComparisons()
                 << (r3 ? " [FOUND]" : " [MISS]") << "\n";
        }
        else if (choice == 3) {
            int id     = readInt("Ball ID (unique integer): ");
            int season = readInt("Season (e.g., 2025): ");
            int match  = readInt("Match ID: ");
            int over   = readInt("Over (1-20): ");
            int bNum   = readInt("Ball number (1-6): ");
            int runs   = readInt("Runs (0-6): ");
            int wktInt = readInt("Wicket? (0=No, 1=Yes): ");

            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            string batTeam, bowlTeam, batsman, bowler;
            cout << "Batting Team: ";  getline(cin, batTeam);
            cout << "Bowling Team: ";  getline(cin, bowlTeam);
            cout << "Batsman Name: ";  getline(cin, batsman);
            cout << "Bowler Name: ";   getline(cin, bowler);

            BallRecord rec(id, season, match, batTeam, bowlTeam, over, bNum, batsman, bowler, runs, wktInt != 0);

            bool ok1 = arr.insert(rec, true);
            bool ok2 = bst.insert(rec);
            bool ok3 = ht.insert(rec);

            if (ok1 && ok2 && ok3) {
                dataLoaded = true;
                cout << "Inserted Ball ID " << id << " into all 3 structures!\n";
            } else {
                cout << "Duplicate Ball ID " << id << " rejected.\n";
            }
        }
        else if (choice == 4) {
            if (!dataLoaded) { cout << "Please load dataset first (Option 1).\n"; continue; }
            int id     = readInt("Enter Ball ID to update: ");
            int runs   = readInt("New Runs (0-6): ");
            int wktInt = readInt("New Wicket? (0=No, 1=Yes): ");

            bool ok1 = arr.update(id, runs, wktInt != 0);
            bool ok2 = bst.update(id, runs, wktInt != 0);
            bool ok3 = ht.update(id, runs, wktInt != 0);

            if (ok1 && ok2 && ok3) {
                cout << "Updated Ball ID " << id << " in all 3 structures!\n";
            } else {
                cout << "Ball ID " << id << " not found.\n";
            }
        }
        else if (choice == 5) {
            if (!dataLoaded) { cout << "Please load dataset first (Option 1).\n"; continue; }
            int id = readInt("Enter Ball ID to delete: ");

            bool ok1 = arr.remove(id);
            bool ok2 = bst.remove(id);
            bool ok3 = ht.remove(id);

            if (ok1 && ok2 && ok3) {
                cout << "Deleted Ball ID " << id << " from all 3 structures!\n";
            } else {
                cout << "Ball ID " << id << " not found.\n";
            }
        }
        else if (choice == 6) {
            if (!dataLoaded) { cout << "Please load dataset first (Option 1).\n"; continue; }
            int minID = readInt("Enter min Ball ID: ");
            int maxID = readInt("Enter max Ball ID: ");

            auto t1 = chrono::steady_clock::now();
            int c1 = arr.rangeQuery(minID, maxID, false);
            auto t2 = chrono::steady_clock::now();

            auto t3 = chrono::steady_clock::now();
            int c2 = bst.rangeQuery(minID, maxID, true, 10);
            auto t4 = chrono::steady_clock::now();

            auto t5 = chrono::steady_clock::now();
            int c3 = ht.rangeQuery(minID, maxID, false);
            auto t6 = chrono::steady_clock::now();

            cout << fixed << setprecision(3)
                 << "\nRange Query [" << minID << ", " << maxID << "] Results (first 10 sorted from BST above):\n"
                 << "  Dynamic Array : " << c1 << " found | " << elapsedMs(t1, t2) << " ms (full scan)\n"
                 << "  BST           : " << c2 << " found | " << elapsedMs(t3, t4) << " ms (pruned & sorted)\n"
                 << "  Hash Table    : " << c3 << " found | " << elapsedMs(t5, t6) << " ms (full bucket scan)\n";
        }
        else if (choice == 7) {
            if (!dataLoaded) { cout << "Please load dataset first (Option 1).\n"; continue; }
            int season = readInt("Enter Season (2016-2025): ");
            int b1, w1, b2, w2, b3, w3;
            long long r1, r2, r3;

            auto t1 = chrono::steady_clock::now();
            arr.seasonStats(season, b1, r1, w1);
            auto t2 = chrono::steady_clock::now();

            auto t3 = chrono::steady_clock::now();
            bst.seasonStats(season, b2, r2, w2);
            auto t4 = chrono::steady_clock::now();

            auto t5 = chrono::steady_clock::now();
            ht.seasonStats(season, b3, r3, w3);
            auto t6 = chrono::steady_clock::now();

            cout << fixed << setprecision(3)
                 << "\nSeason " << season << " Summary:\n"
                 << "  Total Balls   : " << b1 << "\n"
                 << "  Total Runs    : " << r1 << "\n"
                 << "  Total Wickets : " << w1 << "\n"
                 << "Scan Time (all 3 must scan every record since key is ballID):\n"
                 << "  Dynamic Array : " << elapsedMs(t1, t2) << " ms\n"
                 << "  BST           : " << elapsedMs(t3, t4) << " ms\n"
                 << "  Hash Table    : " << elapsedMs(t5, t6) << " ms\n";
        }
        else if (choice == 8) {
            cout << fixed << setprecision(4)
                 << "\n--- Structure Diagnostics ---\n"
                 << "Dynamic Array : size=" << arr.getSize()
                 << " | capacity=" << arr.getCapacity()
                 << " | resizes=" << arr.getResizeCount()
                 << " | RAM=" << arr.getMemoryMB() << " MB\n"
                 << "BST           : size=" << bst.getSize()
                 << " | height=" << bst.getHeight()
                 << " | RAM=" << bst.getMemoryMB() << " MB\n"
                 << "Hash Table    : size=" << ht.getSize()
                 << " | tableSize=" << ht.getTableSize()
                 << " | collisions=" << ht.getCollisions()
                 << " | loadFactor=" << ht.getLoadFactor()
                 << " | maxChain=" << ht.getMaxChainLength()
                 << " | empty=" << ht.getEmptyBuckets()
                 << " | RAM=" << ht.getMemoryMB() << " MB\n";
        }
        else if (choice == 9) {
            int ops = readInt("Number of mixed operations per N (default 10000): ");
            if (ops < 10000) {
                cout << "Using minimum 10,000 mixed operations as required by guidelines.\n";
                ops = 10000;
            }
            runFullBenchmark(defaultCSV, "benchmarks/benchmark_results.csv", "benchmarks/collision_analysis.csv", ops);
        }
        else if (choice == 10) {
            cout << "Exiting PSL Record Lookup Engine. Goodbye!\n";
            break;
        }
        else {
            cout << "Invalid choice. Please select 1-10.\n";
        }
    }

    return 0;
}
