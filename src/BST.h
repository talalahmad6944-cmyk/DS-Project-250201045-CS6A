#ifndef BST_H
#define BST_H

#include <iostream>
#include "BallRecord.h"

using namespace std;

// Node for the plain Binary Search Tree
struct BSTNode {
    BallRecord data;
    BSTNode* left;
    BSTNode* right;

    explicit BSTNode(const BallRecord& rec)
        : data(rec), left(nullptr), right(nullptr) {}
};

// Intermediate Data Structure: Plain Binary Search Tree (from scratch)
// - Ordered by unique random ballID (small left, large right)
// - Avg Insert / Search / Update / Delete: O(log n) on random IDs
// - Worst case: O(n) if IDs are inserted in sorted order (skewed tree)
// - Advantage over Hash Table: supports sorted traversal and efficient range queries
class BST {
private:
    BSTNode* root;
    int count;
    mutable long long lastComparisons;

    // Finds the node with the smallest ballID in a subtree (inorder successor helper).
    BSTNode* findMin(BSTNode* node) const {
        while (node != nullptr && node->left != nullptr) {
            node = node->left;
        }
        return node;
    }

    // Textbook recursive deletion handling all 3 BST cases cleanly.
    BSTNode* removeNode(BSTNode* node, int ballID, bool& removed) {
        if (node == nullptr) {
            return nullptr;
        }

        lastComparisons++;
        if (ballID < node->data.ballID) {
            node->left = removeNode(node->left, ballID, removed);
        } else if (ballID > node->data.ballID) {
            node->right = removeNode(node->right, ballID, removed);
        } else {
            // Node found
            removed = true;

            // Case 1: Leaf node (no children)
            if (node->left == nullptr && node->right == nullptr) {
                delete node;
                return nullptr;
            }

            // Case 2a: Only right child
            if (node->left == nullptr) {
                BSTNode* temp = node->right;
                delete node;
                return temp;
            }

            // Case 2b: Only left child
            if (node->right == nullptr) {
                BSTNode* temp = node->left;
                delete node;
                return temp;
            }

            // Case 3: Two children -> replace with inorder successor (smallest in right subtree)
            BSTNode* successor = findMin(node->right);
            node->data = successor->data;
            bool dummy = false;
            node->right = removeNode(node->right, successor->data.ballID, dummy);
        }
        return node;
    }

    // Helper for sorted in-order traversal
    void inOrderHelper(BSTNode* node, int& visited, bool printResults, int maxPrint, int& printed) const {
        if (node == nullptr) {
            return;
        }
        inOrderHelper(node->left, visited, printResults, maxPrint, printed);
        visited++;
        if (printResults && printed < maxPrint) {
            printBallRecordShort(node->data);
            printed++;
        }
        inOrderHelper(node->right, visited, printResults, maxPrint, printed);
    }

    // Helper for range query with branch pruning (skips subtrees outside [minID, maxID])
    void rangeHelper(BSTNode* node, int minID, int maxID,
                     int& found, bool printResults, int maxPrint, int& printed) const {
        if (node == nullptr) {
            return;
        }
        if (node->data.ballID > minID) {
            rangeHelper(node->left, minID, maxID, found, printResults, maxPrint, printed);
        }
        if (node->data.ballID >= minID && node->data.ballID <= maxID) {
            found++;
            if (printResults && printed < maxPrint) {
                printBallRecordShort(node->data);
                printed++;
            }
        }
        if (node->data.ballID < maxID) {
            rangeHelper(node->right, minID, maxID, found, printResults, maxPrint, printed);
        }
    }

    // Iterative traversal helper for season stats (safe even on skewed trees)
    void seasonStatsIterative(int season, int& balls, long long& totalRuns, int& totalWickets) const {
        balls = 0;
        totalRuns = 0;
        totalWickets = 0;
        if (root == nullptr || count <= 0) {
            return;
        }

        BSTNode** stack = new BSTNode*[count];
        int top = 0;
        stack[top++] = root;

        while (top > 0) {
            BSTNode* curr = stack[--top];
            if (curr->data.season == season) {
                balls++;
                totalRuns += curr->data.runs;
                if (curr->data.wicket) {
                    totalWickets++;
                }
            }
            if (curr->right != nullptr) stack[top++] = curr->right;
            if (curr->left != nullptr) stack[top++] = curr->left;
        }

        delete[] stack;
    }

public:
    // Constructor
    BST() : root(nullptr), count(0), lastComparisons(0) {}

    // Destructor (frees all allocated nodes safely)
    ~BST() {
        clear();
    }

    // Disable copy constructor & copy assignment to prevent accidental double-free
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    // Iteratively deletes every node (avoids stack overflow even on skewed trees).
    void clear() {
        if (root == nullptr || count <= 0) {
            root = nullptr;
            count = 0;
            lastComparisons = 0;
            return;
        }

        BSTNode** stack = new BSTNode*[count];
        int top = 0;
        stack[top++] = root;

        while (top > 0) {
            BSTNode* curr = stack[--top];
            if (curr->left != nullptr) stack[top++] = curr->left;
            if (curr->right != nullptr) stack[top++] = curr->right;
            delete curr;
        }

        delete[] stack;
        root = nullptr;
        count = 0;
        lastComparisons = 0;
    }

    // Iterative insert by ballID. Rejects duplicates (returns false, no memory leak).
    bool insert(const BallRecord& record) {
        lastComparisons = 0;

        if (root == nullptr) {
            root = new BSTNode(record);
            count++;
            return true;
        }

        BSTNode* curr = root;
        BSTNode* parent = nullptr;

        while (curr != nullptr) {
            parent = curr;
            lastComparisons++;
            if (record.ballID < curr->data.ballID) {
                curr = curr->left;
            } else if (record.ballID > curr->data.ballID) {
                curr = curr->right;
            } else {
                return false; // Duplicate ballID rejected
            }
        }

        if (record.ballID < parent->data.ballID) {
            parent->left = new BSTNode(record);
        } else {
            parent->right = new BSTNode(record);
        }

        count++;
        return true;
    }

    // Iterative search by ballID. Returns pointer to record, or nullptr if not found.
    BallRecord* search(int ballID) {
        lastComparisons = 0;
        BSTNode* curr = root;

        while (curr != nullptr) {
            lastComparisons++;
            if (ballID < curr->data.ballID) {
                curr = curr->left;
            } else if (ballID > curr->data.ballID) {
                curr = curr->right;
            } else {
                return &curr->data;
            }
        }
        return nullptr;
    }

    const BallRecord* search(int ballID) const {
        lastComparisons = 0;
        BSTNode* curr = root;

        while (curr != nullptr) {
            lastComparisons++;
            if (ballID < curr->data.ballID) {
                curr = curr->left;
            } else if (ballID > curr->data.ballID) {
                curr = curr->right;
            } else {
                return &curr->data;
            }
        }
        return nullptr;
    }

    // Updates runs and wicket for an existing record (ballID key is never modified).
    bool update(int ballID, int newRuns, bool newWicket) {
        BallRecord* rec = search(ballID);
        if (rec == nullptr) {
            return false;
        }
        rec->runs = newRuns;
        rec->wicket = newWicket;
        return true;
    }

    // Deletes a record by ballID (handles leaf, 1-child, and 2-children cases).
    bool remove(int ballID) {
        lastComparisons = 0;
        bool removed = false;
        root = removeNode(root, ballID, removed);
        if (removed) {
            count--;
        }
        return removed;
    }

    // Sorted traversal by ballID (ascending). Returns total visited nodes.
    int inOrderTraversal(bool printResults = false, int maxPrint = 10) const {
        int visited = 0;
        int printed = 0;
        inOrderHelper(root, visited, printResults, maxPrint, printed);
        return visited;
    }

    // Range query: efficiently finds all records with minID <= ballID <= maxID.
    int rangeQuery(int minID, int maxID, bool printResults = false, int maxPrint = 10) const {
        if (minID > maxID) {
            return 0;
        }
        int found = 0;
        int printed = 0;
        rangeHelper(root, minID, maxID, found, printResults, maxPrint, printed);
        return found;
    }

    // Computes aggregate statistics for a specific season (full tree scan: O(n)).
    void seasonStats(int season, int& balls, long long& totalRuns, int& totalWickets) const {
        seasonStatsIterative(season, balls, totalRuns, totalWickets);
    }

    // Computes actual tree height iteratively (empty = 0, single node = 1).
    int getHeight() const {
        if (root == nullptr || count <= 0) {
            return 0;
        }

        BSTNode** nodes = new BSTNode*[count];
        int* depths = new int[count];
        int top = 0;
        int maxHeight = 0;

        nodes[top] = root;
        depths[top] = 1;
        top++;

        while (top > 0) {
            top--;
            BSTNode* curr = nodes[top];
            int d = depths[top];
            if (d > maxHeight) {
                maxHeight = d;
            }
            if (curr->right != nullptr) {
                nodes[top] = curr->right;
                depths[top] = d + 1;
                top++;
            }
            if (curr->left != nullptr) {
                nodes[top] = curr->left;
                depths[top] = d + 1;
                top++;
            }
        }

        delete[] nodes;
        delete[] depths;
        return maxHeight;
    }

    // Diagnostic & memory metrics
    int getSize() const { return count; }
    long long getLastComparisons() const { return lastComparisons; }
    bool isEmpty() const { return count == 0; }

    size_t getMemoryBytes() const {
        return sizeof(BST) + static_cast<size_t>(count) * sizeof(BSTNode);
    }

    double getMemoryMB() const {
        return static_cast<double>(getMemoryBytes()) / (1024.0 * 1024.0);
    }
};

#endif // BST_H
