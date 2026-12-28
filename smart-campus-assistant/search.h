// =============================================================================
// search.h : Searching for a student by ID (Module 3)
//
//   linearSearchList        scan the linked list of records
//   linearSearchArray       scan an array of records
//   binarySearchIterative   halve the range in a loop        (array sorted by ID)
//   binarySearchRecursive   halve the range by recursion     (array sorted by ID)
//
// Every search returns the position of the record, or -1 if the ID is not there,
// and adds to SearchStats::comparisons.
//
// What is counted: ONE COMPARISON = one look at a record's ID. Linear search
// examines one record per step. Binary search examines one record (the middle
// one) per step and decides "found / go left / go right" from that single look.
//
// Operation                  Best  Average / typical   Worst                 Needs
// -------------------------  ----  ------------------  --------------------  ----------------
// linearSearchList / Array   1     about n/2 (found)   n (last item or       nothing
//                                                      not found)
// binarySearchIterative /    1     about log2(n)       floor(log2 n) + 1     array sorted by ID,
// binarySearchRecursive                                                      ascending, random access
//
// Binary search is only correct if the array is sorted by ID. On unsorted data
// it can miss records that are there (see the tests, which show exactly that).
// =============================================================================
#ifndef SEARCH_H
#define SEARCH_H

#include <iostream>
#include <iomanip>
#include "custom_ds.h"
#include "student.h"
#include "sorting.h"

using namespace std;

struct SearchStats {
    long long comparisons;
    SearchStats() : comparisons(0) {}
    void reset() { comparisons = 0; }
};

// floor(log2 n) for n >= 1 (0 for n <= 1)
inline int log2Floor(int n) {
    int r = 0;
    while (n > 1) {
        n /= 2;
        r++;
    }
    return r;
}

// Is the array in ascending ID order? (The precondition of binary search.)
inline bool isSortedById(const DynamicArray<Student>& a) {
    for (int i = 1; i < a.getSize(); i++) {
        if (a[i - 1].id > a[i].id) return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Linear search
// ---------------------------------------------------------------------------
inline int linearSearchList(const StudentRecords& records, int id, SearchStats& st) {
    int index = 0;
    for (SinglyNode<Student>* n = records.getList().getHead(); n != nullptr; n = n->next, index++) {
        st.comparisons++;
        if (n->data.id == id) return index;
    }
    return -1;
}

inline int linearSearchArray(const DynamicArray<Student>& a, int id, SearchStats& st) {
    for (int i = 0; i < a.getSize(); i++) {
        st.comparisons++;
        if (a[i].id == id) return i;
    }
    return -1;
}

// ---------------------------------------------------------------------------
// Binary search (array must be sorted by ID, ascending)
// ---------------------------------------------------------------------------
inline int binarySearchIterative(const DynamicArray<Student>& a, int id, SearchStats& st) {
    int lo = 0;
    int hi = a.getSize() - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        st.comparisons++;
        if (a[mid].id == id) return mid;
        if (id < a[mid].id) hi = mid - 1;
        else lo = mid + 1;
    }
    return -1;
}

inline int binarySearchRecursiveHelper(const DynamicArray<Student>& a, int id, int lo, int hi, SearchStats& st) {
    if (lo > hi) return -1;                      // empty range: not found
    int mid = lo + (hi - lo) / 2;
    st.comparisons++;
    if (a[mid].id == id) return mid;
    if (id < a[mid].id) return binarySearchRecursiveHelper(a, id, lo, mid - 1, st);
    return binarySearchRecursiveHelper(a, id, mid + 1, hi, st);
}

inline int binarySearchRecursive(const DynamicArray<Student>& a, int id, SearchStats& st) {
    return binarySearchRecursiveHelper(a, id, 0, a.getSize() - 1, st);
}

// ---------------------------------------------------------------------------
// Comparing the four methods on the same data (Section 8, "Searching")
// ---------------------------------------------------------------------------
enum SearchMethod {
    SEARCH_LINEAR_LIST = 0, SEARCH_LINEAR_ARRAY = 1,
    SEARCH_BINARY_ITERATIVE = 2, SEARCH_BINARY_RECURSIVE = 3, SEARCH_METHOD_COUNT = 4
};

inline const char* searchMethodName(int method) {
    switch (method) {
        case SEARCH_LINEAR_LIST:      return "Linear (linked list)";
        case SEARCH_LINEAR_ARRAY:     return "Linear (array)";
        case SEARCH_BINARY_ITERATIVE: return "Binary (iterative)";
        case SEARCH_BINARY_RECURSIVE: return "Binary (recursive)";
        default:                      return "Unknown";
    }
}

struct SearchSummary {
    int foundQueries;           // number of searches for IDs that exist (one per record)
    int notFoundQueries;        // number of searches for IDs that do not exist
    double avgFound;            // average comparisons over the successful searches
    long long worstFound;
    double avgNotFound;         // average comparisons over the unsuccessful searches
    long long worstNotFound;

    SearchSummary() : foundQueries(0), notFoundQueries(0), avgFound(0.0), worstFound(0), avgNotFound(0.0), worstNotFound(0) {}
};

// Searches for every ID in the store (successful searches), and for IDs just
// below and just above each stored ID that are not themselves stored (unsuccessful
// searches), with one method. Binary search methods get a copy sorted by ID.
inline SearchSummary summarizeSearch(int method, const StudentRecords& records) {
    SearchSummary sum;
    DynamicArray<Student> inOrder;
    records.toArray(inOrder);
    DynamicArray<Student> sortedById;
    sortRecords(records, SORT_BY_ID, MERGE_SORT, sortedById);

    long long foundTotal = 0, missTotal = 0;
    for (int i = 0; i < inOrder.getSize(); i++) {
        int id = inOrder[i].id;
        for (int pass = 0; pass < 3; pass++) {
            int query = (pass == 0) ? id : (pass == 1 ? id + 1 : id - 1);
            bool exists = (pass == 0);
            if (pass != 0) {
                if (query <= 0 || records.findById(query) != nullptr) continue;   // would not be a "not found" query
            }
            SearchStats st;
            int result = -1;
            switch (method) {
                case SEARCH_LINEAR_LIST:      result = linearSearchList(records, query, st); break;
                case SEARCH_LINEAR_ARRAY:     result = linearSearchArray(inOrder, query, st); break;
                case SEARCH_BINARY_ITERATIVE: result = binarySearchIterative(sortedById, query, st); break;
                case SEARCH_BINARY_RECURSIVE: result = binarySearchRecursive(sortedById, query, st); break;
                default: break;
            }
            if (exists) {
                if (result < 0) dsError("a stored ID was not found");
                sum.foundQueries++;
                foundTotal += st.comparisons;
                if (st.comparisons > sum.worstFound) sum.worstFound = st.comparisons;
            } else {
                sum.notFoundQueries++;
                missTotal += st.comparisons;
                if (st.comparisons > sum.worstNotFound) sum.worstNotFound = st.comparisons;
            }
        }
    }
    if (sum.foundQueries > 0) sum.avgFound = (double)foundTotal / sum.foundQueries;
    if (sum.notFoundQueries > 0) sum.avgNotFound = (double)missTotal / sum.notFoundQueries;
    return sum;
}

inline void runSearchComparison(const StudentRecords& records) {
    int n = records.getCount();
    ios::fmtflags oldFlags = cout.flags();
    streamsize oldPrecision = cout.precision();

    cout << "SEARCH COMPARISON on " << n << " records (comparisons = IDs looked at)\n" << endl;
    cout << left << setw(24) << "Method"
              << right << setw(12) << "Avg found" << setw(13) << "Worst found"
              << setw(15) << "Avg not found" << setw(17) << "Worst not found" << endl;
    for (int m = 0; m < SEARCH_METHOD_COUNT; m++) {
        SearchSummary s = summarizeSearch(m, records);
        cout << left << setw(24) << searchMethodName(m)
                  << right << fixed << setprecision(2)
                  << setw(12) << s.avgFound << setw(13) << s.worstFound
                  << setw(15) << s.avgNotFound << setw(17) << s.worstNotFound << endl;
    }
    cout << "\nTheory: linear worst case = n = " << n
              << ", binary worst case = floor(log2 n) + 1 = " << (n > 0 ? log2Floor(n) + 1 : 0) << endl;
    cout << "Binary search needs the array sorted by ID first." << endl;

    cout.flags(oldFlags);
    cout.precision(oldPrecision);
}

#endif // SEARCH_H
