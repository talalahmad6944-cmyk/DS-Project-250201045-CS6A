#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <iostream>
#include "BallRecord.h"

using namespace std;

// Baseline Data Structure: Unsorted Dynamic Array (from scratch, no std::vector)
// - Insert: O(1) amortized (doubles capacity when full)
// - Search: O(n) linear scan by ballID
// - Update: O(n) search + in-place edit
// - Delete: O(n) search + swap-with-last (no shifting needed) + optional shrink
class DynamicArray {
private:
    BallRecord* data;
    int count;
    int capacity;
    int initialCapacity;
    int resizeCount;
    mutable long long lastComparisons;

    // Allocates a new array of size `newCapacity`, copies existing items, frees old memory.
    void resize(int newCapacity) {
        if (newCapacity < initialCapacity) {
            newCapacity = initialCapacity;
        }
        if (newCapacity == capacity) {
            return;
        }

        BallRecord* newData = new BallRecord[newCapacity];
        for (int i = 0; i < count; i++) {
            newData[i] = data[i];
        }

        delete[] data;
        data = newData;
        capacity = newCapacity;
        resizeCount++;
    }

    // Linear search returning index in [0, count - 1], or -1 if not found.
    int findIndex(int ballID) const {
        lastComparisons = 0;
        for (int i = 0; i < count; i++) {
            lastComparisons++;
            if (data[i].ballID == ballID) {
                return i;
            }
        }
        return -1;
    }

public:
    // Constructor
    explicit DynamicArray(int initCap = 16)
        : count(0),
          capacity(initCap > 0 ? initCap : 16),
          initialCapacity(initCap > 0 ? initCap : 16),
          resizeCount(0),
          lastComparisons(0) {
        data = new BallRecord[capacity];
    }

    // Destructor (prevents memory leaks)
    ~DynamicArray() {
        delete[] data;
        data = nullptr;
        count = 0;
        capacity = 0;
    }

    // Disable copy constructor & copy assignment to prevent accidental double-free
    DynamicArray(const DynamicArray&) = delete;
    DynamicArray& operator=(const DynamicArray&) = delete;

    // Resets array to empty state with initial capacity.
    void clear() {
        delete[] data;
        count = 0;
        capacity = initialCapacity;
        resizeCount = 0;
        lastComparisons = 0;
        data = new BallRecord[capacity];
    }

    // Inserts a record at the end.
    // Set checkDuplicate=true for interactive CLI inserts; keep false for verified unique bulk loads
    // so bulk insert stays O(1) amortized instead of degrading to O(n^2).
    bool insert(const BallRecord& record, bool checkDuplicate = false) {
        if (checkDuplicate && findIndex(record.ballID) != -1) {
            return false; // Duplicate ballID rejected
        }

        if (count == capacity) {
            resize(capacity * 2);
        }

        data[count] = record;
        count++;
        return true;
    }

    // Searches for a record by ballID. Returns pointer to record, or nullptr if not found.
    BallRecord* search(int ballID) {
        int idx = findIndex(ballID);
        if (idx == -1) {
            return nullptr;
        }
        return &data[idx];
    }

    const BallRecord* search(int ballID) const {
        int idx = findIndex(ballID);
        if (idx == -1) {
            return nullptr;
        }
        return &data[idx];
    }

    // Updates runs and wicket for an existing record by ballID (key remains unchanged).
    bool update(int ballID, int newRuns, bool newWicket) {
        int idx = findIndex(ballID);
        if (idx == -1) {
            return false;
        }
        data[idx].runs = newRuns;
        data[idx].wicket = newWicket;
        return true;
    }

    // Deletes a record by ballID using swap-with-last (avoids shifting).
    // Shrinks capacity by half when count <= capacity / 4 (avoids thrashing).
    bool remove(int ballID) {
        int idx = findIndex(ballID);
        if (idx == -1) {
            return false;
        }

        if (idx != count - 1) {
            data[idx] = data[count - 1];
        }
        count--;

        if (capacity > initialCapacity && count <= capacity / 4) {
            resize(capacity / 2);
        }
        return true;
    }

    // Range query: counts (and optionally prints) all records with minID <= ballID <= maxID.
    // Unsorted array must scan all elements: O(n).
    int rangeQuery(int minID, int maxID, bool printResults = false, int maxPrint = 10) const {
        int found = 0;
        int printed = 0;
        for (int i = 0; i < count; i++) {
            if (data[i].ballID >= minID && data[i].ballID <= maxID) {
                found++;
                if (printResults && printed < maxPrint) {
                    printBallRecordShort(data[i]);
                    printed++;
                }
            }
        }
        return found;
    }

    // Computes aggregate statistics for a specific season via full scan: O(n).
    void seasonStats(int season, int& balls, long long& totalRuns, int& totalWickets) const {
        balls = 0;
        totalRuns = 0;
        totalWickets = 0;
        for (int i = 0; i < count; i++) {
            if (data[i].season == season) {
                balls++;
                totalRuns += data[i].runs;
                if (data[i].wicket) {
                    totalWickets++;
                }
            }
        }
    }

    // Diagnostic & memory metrics
    int getSize() const { return count; }
    int getCapacity() const { return capacity; }
    int getResizeCount() const { return resizeCount; }
    long long getLastComparisons() const { return lastComparisons; }
    bool isEmpty() const { return count == 0; }

    size_t getMemoryBytes() const {
        return sizeof(DynamicArray) + static_cast<size_t>(capacity) * sizeof(BallRecord);
    }

    double getMemoryMB() const {
        return static_cast<double>(getMemoryBytes()) / (1024.0 * 1024.0);
    }
};

#endif // DYNAMIC_ARRAY_H
