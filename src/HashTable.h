#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <iostream>
#include "BallRecord.h"

using namespace std;

// Node for the singly linked list stored inside each hash bucket.
struct HashNode {
    BallRecord data;
    HashNode* next;

    explicit HashNode(const BallRecord& rec)
        : data(rec), next(nullptr) {}
};

// Optimized Data Structure: Hash Table with Separate Chaining (from scratch)
// - Each bucket holds a simple singly linked list of HashNodes (no std::vector).
// - Uses modulo with a prime tableSize (default 100003) to spread IDs evenly.
// - Avg Insert / Search / Update / Delete: O(1)
// - Limitation: rangeQuery and seasonStats must scan ALL buckets -> O(n + tableSize)
class HashTable {
private:
    HashNode** buckets;               // Raw array of linked-list head pointers
    int tableSize;                    // Prime number of buckets
    int count;                        // Total stored records
    long long collisions;             // Times insert landed on a non-empty bucket
    mutable long long lastComparisons;

    // Simple hash function: ballID % tableSize (safe for negative IDs too)
    int hashFunction(int ballID) const {
        int index = ballID % tableSize;
        if (index < 0) {
            index += tableSize;
        }
        return index;
    }

public:
    // Constructor: creates `tableSize` empty buckets (all nullptr)
    explicit HashTable(int size = 100003)
        : tableSize(size > 0 ? size : 100003),
          count(0),
          collisions(0),
          lastComparisons(0) {
        buckets = new HashNode*[tableSize];
        for (int i = 0; i < tableSize; i++) {
            buckets[i] = nullptr;
        }
    }

    // Destructor: deletes every node in every bucket, then frees bucket array
    ~HashTable() {
        clear();
        delete[] buckets;
        buckets = nullptr;
    }

    // Disable copy constructor & copy assignment to prevent accidental double-free
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Removes all records from the table (keeps bucket array ready for reuse)
    void clear() {
        for (int i = 0; i < tableSize; i++) {
            HashNode* curr = buckets[i];
            while (curr != nullptr) {
                HashNode* temp = curr;
                curr = curr->next;
                delete temp;
            }
            buckets[i] = nullptr;
        }
        count = 0;
        collisions = 0;
        lastComparisons = 0;
    }

    // Inserts a record at the head of its bucket's linked list.
    // Rejects duplicate ballIDs.
    bool insert(const BallRecord& record) {
        lastComparisons = 0;
        int idx = hashFunction(record.ballID);

        // Step 1: Check if this ballID already exists in bucket `idx`
        HashNode* curr = buckets[idx];
        while (curr != nullptr) {
            lastComparisons++;
            if (curr->data.ballID == record.ballID) {
                return false; // Duplicate rejected
            }
            curr = curr->next;
        }

        // Step 2: If bucket already has at least one node, count a collision
        if (buckets[idx] != nullptr) {
            collisions++;
        }

        // Step 3: Insert new node at the front (head) of the linked list -> O(1)
        HashNode* newNode = new HashNode(record);
        newNode->next = buckets[idx];
        buckets[idx] = newNode;
        count++;
        return true;
    }

    // Searches ONLY the bucket computed by hashFunction(ballID).
    BallRecord* search(int ballID) {
        lastComparisons = 0;
        int idx = hashFunction(ballID);

        HashNode* curr = buckets[idx];
        while (curr != nullptr) {
            lastComparisons++;
            if (curr->data.ballID == ballID) {
                return &curr->data;
            }
            curr = curr->next;
        }
        return nullptr;
    }

    const BallRecord* search(int ballID) const {
        lastComparisons = 0;
        int idx = hashFunction(ballID);

        HashNode* curr = buckets[idx];
        while (curr != nullptr) {
            lastComparisons++;
            if (curr->data.ballID == ballID) {
                return &curr->data;
            }
            curr = curr->next;
        }
        return nullptr;
    }

    // Updates runs and wicket for an existing record (ballID key never changes).
    bool update(int ballID, int newRuns, bool newWicket) {
        BallRecord* rec = search(ballID);
        if (rec == nullptr) {
            return false;
        }
        rec->runs = newRuns;
        rec->wicket = newWicket;
        return true;
    }

    // Deletes a record from its bucket's linked list (handles head & middle/tail).
    bool remove(int ballID) {
        lastComparisons = 0;
        int idx = hashFunction(ballID);

        HashNode* curr = buckets[idx];
        HashNode* prev = nullptr;

        while (curr != nullptr) {
            lastComparisons++;
            if (curr->data.ballID == ballID) {
                if (prev == nullptr) {
                    // Case 1: Deleting the FIRST node (head) of the bucket
                    buckets[idx] = curr->next;
                } else {
                    // Case 2: Deleting a MIDDLE or LAST node
                    prev->next = curr->next;
                }
                delete curr;
                count--;
                return true;
            }
            prev = curr;
            curr = curr->next;
        }
        return false; // Not found
    }

    // Limitation: Hash Table is unordered, so rangeQuery must scan ALL buckets.
    int rangeQuery(int minID, int maxID, bool printResults = false, int maxPrint = 10) const {
        int found = 0;
        int printed = 0;
        for (int i = 0; i < tableSize; i++) {
            HashNode* curr = buckets[i];
            while (curr != nullptr) {
                if (curr->data.ballID >= minID && curr->data.ballID <= maxID) {
                    found++;
                    if (printResults && printed < maxPrint) {
                        printBallRecordShort(curr->data);
                        printed++;
                    }
                }
                curr = curr->next;
            }
        }
        return found;
    }

    // Limitation: Hash Table is indexed by ballID, not season -> must scan ALL buckets.
    void seasonStats(int season, int& balls, long long& totalRuns, int& totalWickets) const {
        balls = 0;
        totalRuns = 0;
        totalWickets = 0;
        for (int i = 0; i < tableSize; i++) {
            HashNode* curr = buckets[i];
            while (curr != nullptr) {
                if (curr->data.season == season) {
                    balls++;
                    totalRuns += curr->data.runs;
                    if (curr->data.wicket) {
                        totalWickets++;
                    }
                }
                curr = curr->next;
            }
        }
    }

    // Diagnostic & memory metrics
    int getSize() const { return count; }
    int getTableSize() const { return tableSize; }
    long long getCollisions() const { return collisions; }
    long long getLastComparisons() const { return lastComparisons; }
    bool isEmpty() const { return count == 0; }

    // Load factor = total records / total buckets
    double getLoadFactor() const {
        return static_cast<double>(count) / static_cast<double>(tableSize);
    }

    // Length of the longest linked-list chain across all buckets
    int getMaxChainLength() const {
        int maxLen = 0;
        for (int i = 0; i < tableSize; i++) {
            int len = 0;
            HashNode* curr = buckets[i];
            while (curr != nullptr) {
                len++;
                curr = curr->next;
            }
            if (len > maxLen) {
                maxLen = len;
            }
        }
        return maxLen;
    }

    int getEmptyBuckets() const {
        int empty = 0;
        for (int i = 0; i < tableSize; i++) {
            if (buckets[i] == nullptr) {
                empty++;
            }
        }
        return empty;
    }

    size_t getMemoryBytes() const {
        return sizeof(HashTable)
             + static_cast<size_t>(tableSize) * sizeof(HashNode*)
             + static_cast<size_t>(count) * sizeof(HashNode);
    }

    double getMemoryMB() const {
        return static_cast<double>(getMemoryBytes()) / (1024.0 * 1024.0);
    }
};

#endif // HASH_TABLE_H
