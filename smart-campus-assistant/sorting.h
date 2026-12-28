// =============================================================================
// sorting.h : The 7 sorting algorithms and the sorting benchmark (Module 1)
//
// All sorts are templates that work on a DynamicArray<T> and take a comparator
// function (returns <0, 0 or >0), so the same code sorts students (by ID, name
// or CGPA) and, later, graph edges for Kruskal. No library sort is used.
//
// What is counted (see SortStats)
//   comparisons  every call of the comparator
//   swaps        every exchange of two array elements
//   moves        every element written while merging (merge sort only; it copies
//                elements instead of swapping them)
//
// Summary (n = number of elements)
//   Algorithm   Best        Average      Worst       Extra memory   Stable
//   Bubble      O(n)        O(n^2)       O(n^2)      O(1)           yes
//   Insertion   O(n)        O(n^2)       O(n^2)      O(1)           yes
//   Selection   O(n^2)      O(n^2)       O(n^2)      O(1)           no
//   Shell       O(n log n)  depends      O(n^2)      O(1)           no     (gaps n/2, n/4, ..., 1)
//   Merge       O(n log n)  O(n log n)   O(n log n)  O(n)           yes
//   Quick       O(n log n)  O(n log n)   O(n^2)      O(log n)       no     (last element as pivot)
//   Heap        O(n log n)  O(n log n)   O(n log n)  O(1)           no
// =============================================================================
#ifndef SORTING_H
#define SORTING_H

#include <iostream>
#include <iomanip>
#include "custom_ds.h"
#include "student.h"
#include "utils.h"

using namespace std;

struct SortStats {
    long long comparisons;
    long long swaps;
    long long moves;

    SortStats() : comparisons(0), swaps(0), moves(0) {}
    void reset() { comparisons = 0; swaps = 0; moves = 0; }
};

template <typename T>
void countedSwap(DynamicArray<T>& a, int i, int j, SortStats& st) {
    T tmp = a[i];
    a[i] = a[j];
    a[j] = tmp;
    st.swaps++;
}

// True if the array is in non-decreasing order under cmp. Not counted in any stats.
template <typename T>
bool isSorted(const DynamicArray<T>& a, int (*cmp)(const T&, const T&)) {
    for (int i = 1; i < a.getSize(); i++) {
        if (cmp(a[i - 1], a[i]) > 0) return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// 1. Bubble sort: repeatedly swap adjacent items that are out of order.
//    Stops early when a whole pass makes no swap (so sorted input costs n-1 comparisons).
// ---------------------------------------------------------------------------
template <typename T>
void bubbleSort(DynamicArray<T>& a, int (*cmp)(const T&, const T&), SortStats& st) {
    int n = a.getSize();
    for (int pass = 0; pass < n - 1; pass++) {
        bool swapped = false;
        for (int j = 0; j < n - 1 - pass; j++) {
            st.comparisons++;
            if (cmp(a[j], a[j + 1]) > 0) {
                countedSwap(a, j, j + 1, st);
                swapped = true;
            }
        }
        if (!swapped) break;
    }
}

// ---------------------------------------------------------------------------
// 2. Insertion sort: take the next item and swap it back until it sits in place.
// ---------------------------------------------------------------------------
template <typename T>
void insertionSort(DynamicArray<T>& a, int (*cmp)(const T&, const T&), SortStats& st) {
    int n = a.getSize();
    for (int i = 1; i < n; i++) {
        int j = i;
        while (j > 0) {
            st.comparisons++;
            if (cmp(a[j - 1], a[j]) > 0) {
                countedSwap(a, j - 1, j, st);
                j--;
            } else {
                break;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// 3. Selection sort: find the smallest remaining item and swap it to the front.
//    Always n(n-1)/2 comparisons, but at most n-1 swaps.
// ---------------------------------------------------------------------------
template <typename T>
void selectionSort(DynamicArray<T>& a, int (*cmp)(const T&, const T&), SortStats& st) {
    int n = a.getSize();
    for (int i = 0; i < n - 1; i++) {
        int minIdx = i;
        for (int j = i + 1; j < n; j++) {
            st.comparisons++;
            if (cmp(a[j], a[minIdx]) < 0) minIdx = j;
        }
        if (minIdx != i) countedSwap(a, i, minIdx, st);
    }
}

// ---------------------------------------------------------------------------
// 4. Shell sort: insertion sort on items that are `gap` apart, with the gap
//    shrinking n/2, n/4, ..., 1. Far-apart items get fixed early.
// ---------------------------------------------------------------------------
template <typename T>
void shellSort(DynamicArray<T>& a, int (*cmp)(const T&, const T&), SortStats& st) {
    int n = a.getSize();
    for (int gap = n / 2; gap > 0; gap /= 2) {
        for (int i = gap; i < n; i++) {
            int j = i;
            while (j >= gap) {
                st.comparisons++;
                if (cmp(a[j - gap], a[j]) > 0) {
                    countedSwap(a, j - gap, j, st);
                    j -= gap;
                } else {
                    break;
                }
            }
        }
    }
}

// ---------------------------------------------------------------------------
// 5. Merge sort: split in half, sort each half, merge. Needs O(n) extra memory
//    (the temp array). Taking the left item on ties keeps it stable.
// ---------------------------------------------------------------------------
template <typename T>
void mergeHalves(DynamicArray<T>& a, T* tmp, int lo, int mid, int hi,
                 int (*cmp)(const T&, const T&), SortStats& st) {
    // merges the sorted ranges [lo, mid) and [mid, hi)
    int i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        st.comparisons++;
        if (cmp(a[i], a[j]) <= 0) tmp[k++] = a[i++];
        else tmp[k++] = a[j++];
        st.moves++;
    }
    while (i < mid) { tmp[k++] = a[i++]; st.moves++; }
    while (j < hi) { tmp[k++] = a[j++]; st.moves++; }
    for (k = lo; k < hi; k++) a[k] = tmp[k];
}

template <typename T>
void mergeSortRange(DynamicArray<T>& a, T* tmp, int lo, int hi,
                    int (*cmp)(const T&, const T&), SortStats& st) {
    if (hi - lo < 2) return;
    int mid = lo + (hi - lo) / 2;
    mergeSortRange(a, tmp, lo, mid, cmp, st);
    mergeSortRange(a, tmp, mid, hi, cmp, st);
    mergeHalves(a, tmp, lo, mid, hi, cmp, st);
}

template <typename T>
void mergeSort(DynamicArray<T>& a, int (*cmp)(const T&, const T&), SortStats& st) {
    int n = a.getSize();
    if (n < 2) return;
    T* tmp = new T[n];
    mergeSortRange(a, tmp, 0, n, cmp, st);
    delete[] tmp;
}

// ---------------------------------------------------------------------------
// 6. Quick sort: partition around a pivot (the last element), then sort both sides.
//    Sorted and reverse-sorted input are the classic worst case (O(n^2)) for this
//    pivot choice. The loop always recurses into the smaller side, so the call
//    stack stays O(log n) even then.
// ---------------------------------------------------------------------------
template <typename T>
void quickSortRange(DynamicArray<T>& a, int lo, int hi, int (*cmp)(const T&, const T&), SortStats& st) {
    while (lo < hi) {
        T pivot = a[hi];
        int i = lo - 1;
        for (int j = lo; j < hi; j++) {
            st.comparisons++;
            if (cmp(a[j], pivot) <= 0) {
                i++;
                if (i != j) countedSwap(a, i, j, st);
            }
        }
        int p = i + 1;
        if (p != hi) countedSwap(a, p, hi, st);

        if (p - lo < hi - p) {
            quickSortRange(a, lo, p - 1, cmp, st);
            lo = p + 1;
        } else {
            quickSortRange(a, p + 1, hi, cmp, st);
            hi = p - 1;
        }
    }
}

template <typename T>
void quickSort(DynamicArray<T>& a, int (*cmp)(const T&, const T&), SortStats& st) {
    quickSortRange(a, 0, a.getSize() - 1, cmp, st);
}

// ---------------------------------------------------------------------------
// 7. Heap sort: build a max-heap inside the array, then repeatedly swap the
//    largest item to the end and repair the heap.
// ---------------------------------------------------------------------------
template <typename T>
void siftDown(DynamicArray<T>& a, int root, int heapSize, int (*cmp)(const T&, const T&), SortStats& st) {
    while (true) {
        int left = 2 * root + 1;
        if (left >= heapSize) break;
        int largest = left;
        int right = left + 1;
        if (right < heapSize) {
            st.comparisons++;
            if (cmp(a[right], a[left]) > 0) largest = right;
        }
        st.comparisons++;
        if (cmp(a[largest], a[root]) > 0) {
            countedSwap(a, root, largest, st);
            root = largest;
        } else {
            break;
        }
    }
}

template <typename T>
void heapSort(DynamicArray<T>& a, int (*cmp)(const T&, const T&), SortStats& st) {
    int n = a.getSize();
    for (int i = n / 2 - 1; i >= 0; i--) siftDown(a, i, n, cmp, st);
    for (int end = n - 1; end > 0; end--) {
        countedSwap(a, 0, end, st);
        siftDown(a, 0, end, cmp, st);
    }
}

// ---------------------------------------------------------------------------
// Choosing an algorithm by number (used by the menu and the benchmark)
// ---------------------------------------------------------------------------
enum SortAlgo {
    BUBBLE_SORT = 0, INSERTION_SORT = 1, SELECTION_SORT = 2, SHELL_SORT = 3,
    MERGE_SORT = 4, QUICK_SORT = 5, HEAP_SORT = 6, SORT_ALGO_COUNT = 7
};

inline const char* sortAlgoName(int algo) {
    switch (algo) {
        case BUBBLE_SORT:    return "Bubble";
        case INSERTION_SORT: return "Insertion";
        case SELECTION_SORT: return "Selection";
        case SHELL_SORT:     return "Shell";
        case MERGE_SORT:     return "Merge";
        case QUICK_SORT:     return "Quick";
        case HEAP_SORT:      return "Heap";
        default:             return "Unknown";
    }
}

template <typename T>
void runSort(int algo, DynamicArray<T>& a, int (*cmp)(const T&, const T&), SortStats& st) {
    switch (algo) {
        case BUBBLE_SORT:    bubbleSort(a, cmp, st); break;
        case INSERTION_SORT: insertionSort(a, cmp, st); break;
        case SELECTION_SORT: selectionSort(a, cmp, st); break;
        case SHELL_SORT:     shellSort(a, cmp, st); break;
        case MERGE_SORT:     mergeSort(a, cmp, st); break;
        case QUICK_SORT:     quickSort(a, cmp, st); break;
        case HEAP_SORT:      heapSort(a, cmp, st); break;
        default: dsError("unknown sorting algorithm"); break;
    }
}

// Copies the records into an array, sorts the copy, and leaves the list untouched.
// Returns the counters so the menu can show them.
inline SortStats sortRecords(const StudentRecords& records, SortKey key, int algo,
                             DynamicArray<Student>& sortedOut) {
    SortStats st;
    records.toArray(sortedOut);
    runSort(algo, sortedOut, comparatorFor(key), st);
    return st;
}

// ---------------------------------------------------------------------------
// Benchmark: 7 algorithms x 4 input cases x 3 sizes
// ---------------------------------------------------------------------------
struct BenchResult {
    SortStats stats;
    bool correct;      // true if the output really is sorted
    BenchResult() : correct(false) {}
};

// IDs are unique, so "many duplicates" must be sorted by CGPA; the other cases use ID.
inline StudentCompare benchmarkComparator(int dataCase) {
    return (dataCase == CASE_DUPLICATES) ? compareByCgpa : compareById;
}

inline const char* benchmarkKeyName(int dataCase) {
    return (dataCase == CASE_DUPLICATES) ? "CGPA" : "ID";
}

// Sorts a copy of data with one algorithm. The same data is given to every
// algorithm, so the results are directly comparable.
inline BenchResult benchmarkOne(int algo, const DynamicArray<Student>& data, StudentCompare cmp) {
    BenchResult r;
    DynamicArray<Student> work(data);
    runSort(algo, work, cmp, r.stats);
    r.correct = isSorted(work, cmp) && work.getSize() == data.getSize();
    return r;
}

inline void runSortBenchmark(const int* sizes, int sizeCount) {
    Random rng(20260101u);   // fixed seed: the same numbers every run
    cout << "SORTING BENCHMARK (comparisons / swaps / moves)\n" << endl;

    for (int c = 0; c < DATA_CASE_COUNT; c++) {
        for (int s = 0; s < sizeCount; s++) {
            DynamicArray<Student> data;
            generateStudentData(data, c, sizes[s], rng);
            StudentCompare cmp = benchmarkComparator(c);

            cout << dataCaseName(c) << ", n = " << sizes[s]
                      << " (sorted by " << benchmarkKeyName(c) << ")" << endl;
            cout << left << setw(12) << "Algorithm"
                      << right << setw(14) << "Comparisons"
                      << setw(14) << "Swaps"
                      << setw(14) << "Moves"
                      << setw(10) << "Sorted?" << endl;
            for (int algo = 0; algo < SORT_ALGO_COUNT; algo++) {
                BenchResult r = benchmarkOne(algo, data, cmp);
                cout << left << setw(12) << sortAlgoName(algo)
                          << right << setw(14) << r.stats.comparisons
                          << setw(14) << r.stats.swaps
                          << setw(14) << r.stats.moves
                          << setw(10) << (r.correct ? "yes" : "NO") << endl;
            }
            cout << endl;
        }
    }
    cout << "Swaps = exchanges of two elements. Moves = elements written while merging (merge sort only)."
              << endl;
}

inline void runSortBenchmark() {
    const int sizes[3] = {50, 500, 5000};
    runSortBenchmark(sizes, 3);
}

#endif // SORTING_H
