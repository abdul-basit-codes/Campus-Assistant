// =============================================================================
// hash_table.h : Hash table of student records, 3 collision techniques (Module 3)
//
// The table maps a student ID (the key) to the Student record. The technique is
// chosen when the table is created:
//
//   HASH_CHAINING         separate chaining: every slot holds a linked list
//   HASH_LINEAR_PROBING   open addressing, next slot tried is home + i
//   HASH_DOUBLE_HASHING   open addressing, next slot tried is home + i * step(key)
//
// Hash functions
//   home(key) = key mod m                            (m = table size)
//   step(key) = P - (key mod P)                      (P = largest prime below m, so step is 1..P)
//   Double hashing needs m to be PRIME, otherwise some steps cannot reach every
//   slot. The constructor therefore rounds m up to the next prime for double
//   hashing (getCapacity() tells you the size actually used).
//
// Deletion in open addressing leaves a "deleted" marker (tombstone) so that
// searches keep going past it; insertion may reuse a tombstone.
//
// What is counted (HashStats, getLastProbes)
//   probe      one slot looked at (open addressing) or one chain node looked at
//              (chaining). Reaching an empty slot/bucket counts as 1 probe, so
//              every operation costs at least 1.
//   collision  an insertion whose home slot is already occupied (open addressing)
//              or whose home bucket already holds a node (chaining)
//
// Operation              Result                                                   Average   Worst
// ---------------------  -------------------------------------------------------  --------  -----
// insert(student)        HASH_INSERTED, HASH_DUPLICATE (ID already stored),       O(1)      O(n)
//                        HASH_TABLE_FULL (open addressing, no free slot) or
//                        HASH_INVALID (ID <= 0)
// search(id, &out)       true and the record if present                           O(1)      O(n)
// remove(id, &out)       true and the removed record if present                   O(1)      O(n)
// getSize / getCapacity / loadFactor / longestChain / display / resetStats          O(1) except display and longestChain O(m)
//
// Average cost depends on the load factor a = items / m. Chaining stays fast
// even when a > 1; open addressing slows down sharply as a approaches 1 and can
// run out of slots completely.
// =============================================================================
#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <iostream>
#include <iomanip>
#include "custom_ds.h"
#include "student.h"
#include "utils.h"

using namespace std;

enum HashMethod { HASH_CHAINING = 0, HASH_LINEAR_PROBING = 1, HASH_DOUBLE_HASHING = 2, HASH_METHOD_COUNT = 3 };

inline const char* hashMethodName(int method) {
    switch (method) {
        case HASH_CHAINING:       return "Chaining";
        case HASH_LINEAR_PROBING: return "Linear probing";
        case HASH_DOUBLE_HASHING: return "Double hashing";
        default:                  return "Unknown";
    }
}

enum HashInsertResult { HASH_INSERTED = 0, HASH_DUPLICATE = 1, HASH_TABLE_FULL = 2, HASH_INVALID = 3 };

// ---------------------------------------------------------------------------
// Prime helpers
// ---------------------------------------------------------------------------
inline bool isPrime(int n) {
    if (n < 2) return false;
    for (int i = 2; i * i <= n; i++) {
        if (n % i == 0) return false;
    }
    return true;
}

// Smallest prime >= n (2 for n <= 2).
inline int nextPrime(int n) {
    if (n < 2) n = 2;
    while (!isPrime(n)) n++;
    return n;
}

// Largest prime < n, or 0 if there is none (n <= 2).
inline int largestPrimeBelow(int n) {
    for (int k = n - 1; k >= 2; k--) {
        if (isPrime(k)) return k;
    }
    return 0;
}

struct HashStats {
    long long collisions;       // insertions that hit an occupied home slot / non-empty bucket
    long long insertions;       // successful insertions
    long long insertProbes;     // probes used by successful insertions
    long long failedInserts;    // insertions refused because the table was full
    long long searches;         // search() calls with a valid key
    long long searchProbes;     // probes used by those searches

    HashStats() : collisions(0), insertions(0), insertProbes(0), failedInserts(0), searches(0), searchProbes(0) {}
};

class HashTable {
private:
    enum SlotState { SLOT_EMPTY = 0, SLOT_OCCUPIED = 1, SLOT_DELETED = 2 };

    struct Slot {
        Student data;
        int state;
        Slot() : state(SLOT_EMPTY) {}
    };

    int method;
    int capacity;
    int count;
    int stepPrime;                      // P used by the second hash function
    Slot* slots;                        // used by the two open-addressing methods
    LinkedList<Student>* buckets;       // used by chaining
    HashStats stats;
    int lastProbes;

    // Not copyable: it owns raw arrays.
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // The slot tried on attempt i (i = 0 is the home slot).
    int probeSlot(int key, int i) const {
        if (method == HASH_DOUBLE_HASHING) {
            return (int)(((long long)homeSlot(key) + (long long)i * stepSize(key)) % capacity);
        }
        return (homeSlot(key) + i) % capacity;   // linear probing
    }

public:
    // requestedCapacity < 2 is raised to 2. For double hashing the size is raised to the next prime.
    HashTable(int hashMethod, int requestedCapacity)
        : method(hashMethod), capacity(requestedCapacity < 2 ? 2 : requestedCapacity), count(0),
          stepPrime(1), slots(nullptr), buckets(nullptr), lastProbes(0) {
        if (method == HASH_DOUBLE_HASHING) capacity = nextPrime(capacity);
        int p = largestPrimeBelow(capacity);
        stepPrime = (p >= 2) ? p : 1;
        if (method == HASH_CHAINING) buckets = new LinkedList<Student>[capacity];
        else slots = new Slot[capacity];
    }

    ~HashTable() {
        delete[] slots;
        delete[] buckets;
    }

    // ----- hash functions -----------------------------------------------------
    int homeSlot(int key) const {
        int r = key % capacity;
        return (r < 0) ? r + capacity : r;
    }

    int stepSize(int key) const {
        int r = key % stepPrime;
        if (r < 0) r += stepPrime;
        return stepPrime - r;           // 1 .. stepPrime
    }

    // ----- operations ---------------------------------------------------------
    int insert(const Student& s) {
        lastProbes = 0;
        if (s.id <= 0) return HASH_INVALID;
        int home = homeSlot(s.id);

        if (method == HASH_CHAINING) {
            LinkedList<Student>& chain = buckets[home];
            int probes = 0;
            for (SinglyNode<Student>* n = chain.getHead(); n != nullptr; n = n->next) {
                probes++;
                if (n->data.id == s.id) {
                    lastProbes = probes;
                    return HASH_DUPLICATE;
                }
            }
            lastProbes = (probes > 0) ? probes : 1;
            if (!chain.isEmpty()) stats.collisions++;
            chain.insertEnd(s);
            count++;
            stats.insertions++;
            stats.insertProbes += lastProbes;
            return HASH_INSERTED;
        }

        // Open addressing. Walk the whole probe sequence up to the first empty slot, so a
        // duplicate further along is still noticed; remember the first reusable slot.
        bool homeOccupied = (slots[home].state == SLOT_OCCUPIED);
        int firstFree = -1;
        int probes = 0;
        for (int i = 0; i < capacity; i++) {
            int idx = probeSlot(s.id, i);
            probes++;
            if (slots[idx].state == SLOT_EMPTY) {
                if (firstFree < 0) firstFree = idx;
                break;
            }
            if (slots[idx].state == SLOT_DELETED) {
                if (firstFree < 0) firstFree = idx;
                continue;
            }
            if (slots[idx].data.id == s.id) {
                lastProbes = probes;
                return HASH_DUPLICATE;
            }
        }
        lastProbes = probes;
        if (firstFree < 0) {
            stats.failedInserts++;
            return HASH_TABLE_FULL;
        }
        slots[firstFree].data = s;
        slots[firstFree].state = SLOT_OCCUPIED;
        count++;
        stats.insertions++;
        stats.insertProbes += probes;
        if (homeOccupied) stats.collisions++;
        return HASH_INSERTED;
    }

    bool search(int key, Student* out = nullptr) {
        lastProbes = 0;
        if (key <= 0) return false;
        int home = homeSlot(key);
        bool found = false;
        int probes = 0;

        if (method == HASH_CHAINING) {
            for (SinglyNode<Student>* n = buckets[home].getHead(); n != nullptr; n = n->next) {
                probes++;
                if (n->data.id == key) {
                    found = true;
                    if (out != nullptr) *out = n->data;
                    break;
                }
            }
            if (probes == 0) probes = 1;
        } else {
            for (int i = 0; i < capacity; i++) {
                int idx = probeSlot(key, i);
                probes++;
                if (slots[idx].state == SLOT_EMPTY) break;            // end of the probe sequence
                if (slots[idx].state == SLOT_OCCUPIED && slots[idx].data.id == key) {
                    found = true;
                    if (out != nullptr) *out = slots[idx].data;
                    break;
                }
            }
        }
        lastProbes = probes;
        stats.searches++;
        stats.searchProbes += probes;
        return found;
    }

    bool remove(int key, Student* removed = nullptr) {
        lastProbes = 0;
        if (key <= 0) return false;
        int home = homeSlot(key);
        int probes = 0;

        if (method == HASH_CHAINING) {
            int position = 0;
            for (SinglyNode<Student>* n = buckets[home].getHead(); n != nullptr; n = n->next, position++) {
                probes++;
                if (n->data.id == key) {
                    Student s = buckets[home].deleteAt(position);
                    if (removed != nullptr) *removed = s;
                    count--;
                    lastProbes = probes;
                    return true;
                }
            }
            lastProbes = (probes > 0) ? probes : 1;
            return false;
        }

        for (int i = 0; i < capacity; i++) {
            int idx = probeSlot(key, i);
            probes++;
            if (slots[idx].state == SLOT_EMPTY) break;
            if (slots[idx].state == SLOT_OCCUPIED && slots[idx].data.id == key) {
                if (removed != nullptr) *removed = slots[idx].data;
                slots[idx].state = SLOT_DELETED;
                count--;
                lastProbes = probes;
                return true;
            }
        }
        lastProbes = probes;
        return false;
    }

    // Empties the table (same capacity) and resets its statistics.
    void clear() {
        if (method == HASH_CHAINING) {
            for (int i = 0; i < capacity; i++) buckets[i].clear();
        } else {
            for (int i = 0; i < capacity; i++) slots[i].state = SLOT_EMPTY;
        }
        count = 0;
        resetStats();
    }

    // ----- information --------------------------------------------------------
    int getMethod() const { return method; }
    int getSize() const { return count; }
    int getCapacity() const { return capacity; }
    bool isEmpty() const { return count == 0; }
    double loadFactor() const { return (double)count / (double)capacity; }
    int getLastProbes() const { return lastProbes; }
    const HashStats& getStats() const { return stats; }
    void resetStats() { stats = HashStats(); lastProbes = 0; }

    // Longest chain (chaining only; 0 for the open-addressing methods).
    int longestChain() const {
        if (method != HASH_CHAINING) return 0;
        int longest = 0;
        for (int i = 0; i < capacity; i++) {
            if (buckets[i].getSize() > longest) longest = buckets[i].getSize();
        }
        return longest;
    }

    // Number of records stored in slot/bucket index (chaining: the chain length; open addressing: 0 or 1).
    int entriesAt(int index) const {
        if (index < 0 || index >= capacity) return 0;
        if (method == HASH_CHAINING) return buckets[index].getSize();
        return (slots[index].state == SLOT_OCCUPIED) ? 1 : 0;
    }

    // ID stored at a slot (open addressing) or at the front of a bucket (chaining); -1 if none.
    int keyAtSlot(int index) const {
        if (index < 0 || index >= capacity) return -1;
        if (method == HASH_CHAINING) {
            SinglyNode<Student>* head = buckets[index].getHead();
            return (head != nullptr) ? head->data.id : -1;
        }
        return (slots[index].state == SLOT_OCCUPIED) ? slots[index].data.id : -1;
    }

    // True if an open-addressing slot holds a deletion marker.
    bool slotIsDeleted(int index) const {
        if (method == HASH_CHAINING || index < 0 || index >= capacity) return false;
        return slots[index].state == SLOT_DELETED;
    }

    void display() const {
        ios::fmtflags oldFlags = cout.flags();
        streamsize oldPrecision = cout.precision();
        cout << hashMethodName(method) << " | table size " << capacity << " | items " << count
                  << " | load factor " << fixed << setprecision(2) << loadFactor() << endl;
        cout.flags(oldFlags);
        cout.precision(oldPrecision);

        if (count == 0) {
            cout << "(table is empty)" << endl;
        }
        for (int i = 0; i < capacity; i++) {
            if (method == HASH_CHAINING) {
                if (buckets[i].isEmpty()) continue;
                cout << "[" << i << "] ";
                for (SinglyNode<Student>* n = buckets[i].getHead(); n != nullptr; n = n->next) {
                    cout << n->data.id;
                    if (n->next != nullptr) cout << " -> ";
                }
                cout << endl;
            } else if (slots[i].state == SLOT_OCCUPIED) {
                cout << "[" << i << "] " << slots[i].data.id << " | " << slots[i].data.name;
                if (homeSlot(slots[i].data.id) != i) cout << "  (home slot " << homeSlot(slots[i].data.id) << ")";
                cout << endl;
            } else if (slots[i].state == SLOT_DELETED) {
                cout << "[" << i << "] <deleted>" << endl;
            }
        }
    }
};

// Inserts every record of the store; returns how many were inserted.
inline int buildHashTable(HashTable& table, const StudentRecords& records) {
    int inserted = 0;
    for (SinglyNode<Student>* n = records.getList().getHead(); n != nullptr; n = n->next) {
        if (table.insert(n->data) == HASH_INSERTED) inserted++;
    }
    return inserted;
}

// ---------------------------------------------------------------------------
// Experiment: the same keys inserted with each technique (Section 8, "Hashing")
// ---------------------------------------------------------------------------
struct HashExperiment {
    int method;
    int capacity;
    int keys;                   // insertions attempted
    int inserted;
    int failed;                 // refused: table full
    long long collisions;
    double avgInsertProbes;     // per successful insertion
    double avgFoundProbes;      // per successful search (every stored key searched once)
    double avgMissProbes;       // per unsuccessful search (keys that were never inserted)
    int longestChain;           // chaining only
    double loadFactor;

    HashExperiment() : method(0), capacity(0), keys(0), inserted(0), failed(0), collisions(0),
                       avgInsertProbes(0.0), avgFoundProbes(0.0), avgMissProbes(0.0), longestChain(0), loadFactor(0.0) {}
};

inline HashExperiment runHashExperiment(int method, int capacity, const DynamicArray<int>& keys,
                                        const DynamicArray<int>& missKeys) {
    HashExperiment e;
    HashTable table(method, capacity);
    e.method = method;
    e.capacity = table.getCapacity();
    e.keys = keys.getSize();

    for (int i = 0; i < keys.getSize(); i++) {
        int result = table.insert(makeStudent(keys[i], "S", 3.0f));
        if (result == HASH_INSERTED) e.inserted++;
        else if (result == HASH_TABLE_FULL) e.failed++;
    }
    e.collisions = table.getStats().collisions;
    if (e.inserted > 0) e.avgInsertProbes = (double)table.getStats().insertProbes / e.inserted;
    e.loadFactor = table.loadFactor();
    e.longestChain = table.longestChain();

    long long foundProbes = 0;
    int foundCount = 0;
    for (int i = 0; i < keys.getSize(); i++) {
        if (table.search(keys[i])) {
            foundProbes += table.getLastProbes();
            foundCount++;
        }
    }
    if (foundCount > 0) e.avgFoundProbes = (double)foundProbes / foundCount;

    long long missProbes = 0;
    for (int i = 0; i < missKeys.getSize(); i++) {
        table.search(missKeys[i]);
        missProbes += table.getLastProbes();
    }
    if (missKeys.getSize() > 0) e.avgMissProbes = (double)missProbes / missKeys.getSize();
    return e;
}

// Prints the comparison for two table sizes (101 and 211) at two loads (about 50% and 90%),
// plus an overflow case (110 keys into 101 slots). The same keys go to every technique.
inline void runHashComparison() {
    struct Scenario { int capacity; int keys; const char* label; };
    const Scenario scenarios[] = {
        {101, 50, "table size 101, about 50% full"},
        {101, 91, "table size 101, about 90% full"},
        {211, 105, "table size 211, about 50% full"},
        {211, 190, "table size 211, about 90% full"},
        {101, 110, "table size 101, OVERFLOW (more keys than slots)"}
    };
    const int scenarioCount = 5;

    Random rng(424242u);
    ios::fmtflags oldFlags = cout.flags();
    streamsize oldPrecision = cout.precision();

    cout << "HASHING COMPARISON (keys are random 5-digit IDs; the same keys go to every technique)\n" << endl;
    for (int s = 0; s < scenarioCount; s++) {
        DynamicArray<int> all;
        generateUniqueIds(all, scenarios[s].keys + 200, 10000, 99999, rng);
        DynamicArray<int> keys, missKeys;
        for (int i = 0; i < all.getSize(); i++) {
            if (i < scenarios[s].keys) keys.push(all[i]);
            else missKeys.push(all[i]);
        }

        cout << scenarios[s].label << ": " << scenarios[s].keys << " keys" << endl;
        cout << left << setw(16) << "Technique"
                  << right << setw(8) << "Load" << setw(12) << "Collisions"
                  << setw(12) << "Insert avg" << setw(11) << "Found avg"
                  << setw(15) << "Not-found avg" << setw(9) << "Failed"
                  << setw(14) << "Longest chain" << endl;
        for (int m = 0; m < HASH_METHOD_COUNT; m++) {
            HashExperiment e = runHashExperiment(m, scenarios[s].capacity, keys, missKeys);
            cout << left << setw(16) << hashMethodName(m)
                      << right << fixed << setprecision(2) << setw(8) << e.loadFactor
                      << setw(12) << e.collisions << setw(12) << e.avgInsertProbes
                      << setw(11) << e.avgFoundProbes << setw(15) << e.avgMissProbes
                      << setw(9) << e.failed;
            if (m == HASH_CHAINING) cout << setw(14) << e.longestChain;
            else cout << setw(14) << "-";
            cout << endl;
        }
        cout << endl;
    }
    cout << "Probes = slots (or chain nodes) looked at; an empty slot/bucket counts as 1. Insert/Found/Not-found\n"
                 "are averages per operation. Failed = insertions refused because no free slot was left." << endl;

    cout.flags(oldFlags);
    cout.precision(oldPrecision);
}

#endif // HASH_TABLE_H
