// =============================================================================
// test_student_sorting.cpp : Test table for student.h, utils.h and sorting.h
//
// Build and run:
//   g++ -std=c++17 -Wall -Wextra -o test_ss test_student_sorting.cpp && ./test_ss
//
// Each line prints PASS or FAIL; the exit code is 0 only if everything passed.
// (This file may use <sstream> and <string> because it is test code, not one of
// the project modules.)
// =============================================================================
#include "sorting.h"
#include "test_data.h"
#include <sstream>
#include <string>

using namespace std;

static int passed = 0;
static int failed = 0;

static void check(const string& name, bool condition) {
    if (condition) passed++;
    else failed++;
    cout << (condition ? "  PASS  " : "  FAIL  ") << name << endl;
}

static void section(const char* title) {
    cout << "\n=== " << title << " ===" << endl;
}

template <typename F>
static string capture(F fn) {
    ostringstream buffer;
    streambuf* old = cout.rdbuf(buffer.rdbuf());
    fn();
    cout.rdbuf(old);
    return buffer.str();
}

static bool contains(const string& text, const char* part) {
    return text.find(part) != string::npos;
}

// ---------------------------------------------------------------------------
// Helpers for the integer tests
// ---------------------------------------------------------------------------
static int cmpInt(const int& a, const int& b) { return (a < b) ? -1 : (a > b ? 1 : 0); }

static DynamicArray<int> makeInts(const int* values, int n) {
    DynamicArray<int> a;
    for (int i = 0; i < n; i++) a.push(values[i]);
    return a;
}

static bool equalsInts(const DynamicArray<int>& a, const int* expected, int n) {
    if (a.getSize() != n) return false;
    for (int i = 0; i < n; i++) if (a[i] != expected[i]) return false;
    return true;
}

// Same count, same sum and same sum of squares: a cheap "is it a permutation?" check.
static void checksum(const DynamicArray<int>& a, long long& sum, long long& squares) {
    sum = 0;
    squares = 0;
    for (int i = 0; i < a.getSize(); i++) {
        sum += a[i];
        squares += (long long)a[i] * a[i];
    }
}

// An item with a key and its original position, to test stability.
struct Item {
    int key;
    int order;
    Item() : key(0), order(0) {}
};
static int cmpItemKey(const Item& a, const Item& b) { return (a.key < b.key) ? -1 : (a.key > b.key ? 1 : 0); }

// ---------------------------------------------------------------------------
// Student records
// ---------------------------------------------------------------------------
static void testStudentBasics() {
    section("Student helpers and comparators");

    Student s = makeStudent(4821, "Ahmed Raza", 3.45f);
    check("ST1  makeStudent stores id, name, cgpa", s.id == 4821 && s.cgpa == 3.45f && compareNames(s.name, "Ahmed Raza") == 0);
    check("ST2  a valid record passes isValidStudent", isValidStudent(s));
    check("ST3  id 0 is invalid", !isValidStudent(makeStudent(0, "A", 3.0f)));
    check("ST4  negative id is invalid", !isValidStudent(makeStudent(-5, "A", 3.0f)));
    check("ST5  empty name is invalid", !isValidStudent(makeStudent(1, "", 3.0f)));
    check("ST6  CGPA above 4.0 is invalid", !isValidStudent(makeStudent(1, "A", 4.01f)));
    check("ST7  negative CGPA is invalid", !isValidStudent(makeStudent(1, "A", -0.1f)));
    check("ST8  CGPA 0.0 and 4.0 are both valid", isValidStudent(makeStudent(1, "A", 0.0f)) && isValidStudent(makeStudent(1, "A", 4.0f)));

    string longName(150, 'x');
    Student t = makeStudent(1, longName.c_str(), 3.0f);
    int len = 0;
    while (t.name[len] != '\0') len++;
    check("ST9  a 150-character name is cut to 99 characters and stays terminated", len == 99);

    check("ST10 operator<< prints 'id | name | cgpa'", capture([&]() { cout << s; }) == "4821 | Ahmed Raza | 3.45");
    check("ST11 operator== compares IDs only", s == makeStudent(4821, "Someone Else", 1.0f) && !(s == makeStudent(1, "Ahmed Raza", 3.45f)));

    check("ST12 compareById orders by id", compareById(makeStudent(1, "Z", 4.0f), makeStudent(2, "A", 1.0f)) < 0 &&
                                           compareById(makeStudent(2, "A", 1.0f), makeStudent(1, "Z", 4.0f)) > 0 &&
                                           compareById(makeStudent(2, "A", 1.0f), makeStudent(2, "B", 2.0f)) == 0);
    check("ST13 compareByCgpa orders by cgpa", compareByCgpa(makeStudent(1, "A", 2.5f), makeStudent(2, "B", 3.5f)) < 0 &&
                                               compareByCgpa(makeStudent(1, "A", 3.5f), makeStudent(2, "B", 2.5f)) > 0 &&
                                               compareByCgpa(makeStudent(1, "A", 3.5f), makeStudent(2, "B", 3.5f)) == 0);
    check("ST14 compareNames ignores case", compareNames("alice", "Bob") < 0 && compareNames("Bob", "alice") > 0);
    check("ST15 compareNames: a prefix comes first", compareNames("Ali", "Alice") < 0 && compareNames("Alice", "Ali") > 0);
    check("ST16 compareNames: equal names give 0", compareNames("Sana Iqbal", "Sana Iqbal") == 0);
    check("ST17 compareNames: names differing only in case are consistent (antisymmetric)",
          compareNames("Ali", "ali") == -compareNames("ali", "Ali") && compareNames("Ali", "ali") != 0);
    check("ST18 compareNames: empty name comes first", compareNames("", "A") < 0 && compareNames("A", "") > 0 && compareNames("", "") == 0);
    check("ST19 comparatorFor returns the right function", comparatorFor(SORT_BY_ID) == compareById &&
                                                           comparatorFor(SORT_BY_NAME) == compareByName &&
                                                           comparatorFor(SORT_BY_CGPA) == compareByCgpa);
}

static void testStudentRecords() {
    section("StudentRecords (linked-list record store)");
    StudentRecords r;

    check("SR1  a new store is empty", r.isEmpty() && r.getCount() == 0);
    check("SR2  addStudent(valid) returns true", r.addStudent(makeStudent(1001, "Ali", 3.0f)) && r.getCount() == 1);
    check("SR3  addStudent(duplicate id) returns false and changes nothing",
          !r.addStudent(makeStudent(1001, "Other", 2.0f)) && r.getCount() == 1 && compareNames(r.findById(1001)->name, "Ali") == 0);
    check("SR4  addStudent(invalid) returns false",
          !r.addStudent(makeStudent(0, "X", 3.0f)) && !r.addStudent(makeStudent(5, "", 3.0f)) &&
          !r.addStudent(makeStudent(5, "X", 4.5f)) && r.getCount() == 1);
    r.addStudent(makeStudent(1002, "Sara", 3.5f));
    r.addStudent(makeStudent(1003, "Zaid", 2.5f));
    check("SR5  records keep insertion order", r.indexOf(1001) == 0 && r.indexOf(1002) == 1 && r.indexOf(1003) == 2);
    check("SR6  findById finds an existing record", r.findById(1002) != nullptr && r.findById(1002)->cgpa == 3.5f);
    check("SR7  findById returns nullptr for a missing id", r.findById(9999) == nullptr);
    check("SR8  indexOf returns -1 for a missing id", r.indexOf(9999) == -1);

    Student removed;
    check("SR9  deleteStudent(middle) returns true and copies the record out",
          r.deleteStudent(1002, &removed) && removed.id == 1002 && compareNames(removed.name, "Sara") == 0 && r.getCount() == 2);
    check("SR10 after deleting the middle record, the others keep their order", r.indexOf(1001) == 0 && r.indexOf(1003) == 1);
    check("SR11 deleteStudent(missing id) returns false", !r.deleteStudent(7777) && r.getCount() == 2);
    check("SR12 deleteStudent(first) works", r.deleteStudent(1001) && r.getCount() == 1 && r.indexOf(1003) == 0);
    check("SR13 deleteStudent(last, only item) empties the store", r.deleteStudent(1003) && r.isEmpty());
    check("SR14 deleteStudent on an empty store returns false", !r.deleteStudent(1001));
    check("SR15 findById on an empty store returns nullptr", r.findById(1001) == nullptr);

    r.addStudent(makeStudent(2001, "Hina", 3.1f));
    r.addStudent(makeStudent(2002, "Imran", 2.9f));
    Student before;
    check("SR16 modifyStudent changes name and cgpa and returns the old record",
          r.modifyStudent(2001, "Hina Khan", 3.9f, &before) && compareNames(before.name, "Hina") == 0 && before.cgpa == 3.1f &&
          compareNames(r.findById(2001)->name, "Hina Khan") == 0 && r.findById(2001)->cgpa == 3.9f && r.findById(2001)->id == 2001);
    check("SR17 modifyStudent(missing id) returns false", !r.modifyStudent(9999, "X", 3.0f));
    check("SR18 modifyStudent with an invalid cgpa is rejected and the record is unchanged",
          !r.modifyStudent(2002, "Imran Ali", 5.0f) && compareNames(r.findById(2002)->name, "Imran") == 0 && r.findById(2002)->cgpa == 2.9f);
    check("SR19 modifyStudent with an empty name is rejected", !r.modifyStudent(2002, "", 3.0f) && compareNames(r.findById(2002)->name, "Imran") == 0);

    check("SR20 addStudentAt(0) puts the record first",
          r.addStudentAt(0, makeStudent(2003, "Jawad", 3.3f)) && r.indexOf(2003) == 0 && r.indexOf(2001) == 1);
    check("SR21 addStudentAt(count) puts the record last",
          r.addStudentAt(r.getCount(), makeStudent(2004, "Kiran", 3.4f)) && r.indexOf(2004) == r.getCount() - 1);
    check("SR22 addStudentAt(1) puts the record in the middle", r.addStudentAt(1, makeStudent(2005, "Laila", 3.6f)) && r.indexOf(2005) == 1);
    check("SR23 addStudentAt rejects a bad index and a duplicate id",
          !r.addStudentAt(-1, makeStudent(2006, "M", 3.0f)) && !r.addStudentAt(r.getCount() + 1, makeStudent(2006, "M", 3.0f)) &&
          !r.addStudentAt(0, makeStudent(2001, "Dup", 3.0f)));

    DynamicArray<Student> arr;
    arr.push(makeStudent(1, "junk", 1.0f));
    r.toArray(arr);
    check("SR24 toArray clears the output first and copies every record in list order",
          arr.getSize() == r.getCount() && arr[0].id == 2003 && arr[1].id == 2005);

    string table = capture([&]() { r.displayAll(); });
    check("SR25 displayAll prints a header, every name and a total line",
          contains(table, "ID") && contains(table, "Name") && contains(table, "CGPA") && contains(table, "Jawad") &&
          contains(table, "Total: 5 record(s)"));

    r.clear();
    check("SR26 clear empties the store", r.isEmpty());
    string emptyTable = capture([&]() { r.displayAll(); });
    check("SR27 displayAll on an empty store prints 'Total: 0'", contains(emptyTable, "Total: 0 record(s)"));
}

static void testSampleData() {
    section("Sample data (40 hand-made records)");
    StudentRecords r;
    check("SD1  loadSampleData adds exactly 40 records", loadLegacyTestRecords(r) == 40 && r.getCount() == 40);
    check("SD2  loading the sample data a second time adds nothing (IDs already used)", loadLegacyTestRecords(r) == 0 && r.getCount() == 40);

    DynamicArray<Student> arr;
    r.toArray(arr);
    bool unique = true, valid = true;
    for (int i = 0; i < arr.getSize(); i++) {
        if (!isValidStudent(arr[i])) valid = false;
        for (int j = i + 1; j < arr.getSize(); j++) if (arr[i].id == arr[j].id) unique = false;
    }
    check("SD3  every sample ID is unique", unique);
    check("SD4  every sample record is valid", valid);

    int sameCgpa350 = 0;
    for (int i = 0; i < arr.getSize(); i++) if (arr[i].cgpa == 3.50f) sameCgpa350++;
    check("SD5  four students share CGPA 3.50 (needed for the 'same CGPA' requirement)", sameCgpa350 == 4);
    check("SD6  the sample data is NOT in ID order (sorting has real work to do)", !isSorted(arr, compareById));
}

// ---------------------------------------------------------------------------
// The 7 sorting algorithms
// ---------------------------------------------------------------------------
static void testAlgorithmCorrectness(int algo) {
    string who = string(sortAlgoName(algo)) + ": ";
    SortStats st;

    { DynamicArray<int> a; runSort(algo, a, cmpInt, st);
      check(who + "empty array stays empty", a.getSize() == 0); }

    { int v[] = {7}; DynamicArray<int> a = makeInts(v, 1); runSort(algo, a, cmpInt, st);
      check(who + "single item unchanged", equalsInts(a, v, 1)); }

    { int v[] = {9, 3}; int e[] = {3, 9}; DynamicArray<int> a = makeInts(v, 2); runSort(algo, a, cmpInt, st);
      check(who + "two items out of order get swapped", equalsInts(a, e, 2)); }

    { int v[] = {3, 9}; DynamicArray<int> a = makeInts(v, 2); runSort(algo, a, cmpInt, st);
      check(who + "two items already in order stay", equalsInts(a, v, 2)); }

    { int v[] = {1, 2, 3, 4, 5, 6, 7, 8}; DynamicArray<int> a = makeInts(v, 8); runSort(algo, a, cmpInt, st);
      check(who + "already sorted input stays sorted", equalsInts(a, v, 8)); }

    { int v[] = {8, 7, 6, 5, 4, 3, 2, 1}; int e[] = {1, 2, 3, 4, 5, 6, 7, 8};
      DynamicArray<int> a = makeInts(v, 8); runSort(algo, a, cmpInt, st);
      check(who + "reverse sorted input is fixed", equalsInts(a, e, 8)); }

    { int v[] = {5, 5, 5, 5, 5}; DynamicArray<int> a = makeInts(v, 5); runSort(algo, a, cmpInt, st);
      check(who + "all-equal input unchanged", equalsInts(a, v, 5)); }

    { int v[] = {4, 2, 4, 1, 2, 4, 1, 3}; int e[] = {1, 1, 2, 2, 3, 4, 4, 4};
      DynamicArray<int> a = makeInts(v, 8); runSort(algo, a, cmpInt, st);
      check(who + "input with duplicates", equalsInts(a, e, 8)); }

    { int v[] = {3, -1, 0, -7, 12, -7, 5}; int e[] = {-7, -7, -1, 0, 3, 5, 12};
      DynamicArray<int> a = makeInts(v, 7); runSort(algo, a, cmpInt, st);
      check(who + "negative numbers", equalsInts(a, e, 7)); }

    { int v[] = {2, 1, 3}; int e[] = {1, 2, 3}; DynamicArray<int> a = makeInts(v, 3); runSort(algo, a, cmpInt, st);
      check(who + "odd length (3)", equalsInts(a, e, 3)); }

    // Random arrays of several sizes: sorted AND a permutation of the input.
    Random rng(777u);
    int sizes[] = {10, 50, 500};
    for (int s = 0; s < 3; s++) {
        DynamicArray<int> a;
        for (int i = 0; i < sizes[s]; i++) a.push(rng.nextInt(-1000, 1000));
        long long sum0, sq0, sum1, sq1;
        checksum(a, sum0, sq0);
        runSort(algo, a, cmpInt, st);
        checksum(a, sum1, sq1);
        check(who + "random array of " + to_string(sizes[s]) + " is sorted and keeps the same items",
              isSorted(a, cmpInt) && a.getSize() == sizes[s] && sum0 == sum1 && sq0 == sq1);
    }
}

static void testSortingRecords() {
    section("Sorting the sample student records (all algorithms, all keys)");
    StudentRecords r;
    loadLegacyTestRecords(r);

    long long idSum = 0;
    DynamicArray<Student> original;
    r.toArray(original);
    for (int i = 0; i < original.getSize(); i++) idSum += original[i].id;

    for (int algo = 0; algo < SORT_ALGO_COUNT; algo++) {
        for (int k = 0; k < 3; k++) {
            SortKey key = (SortKey)k;
            DynamicArray<Student> out;
            SortStats st = sortRecords(r, key, algo, out);
            long long sum = 0;
            for (int i = 0; i < out.getSize(); i++) sum += out[i].id;
            check(string(sortAlgoName(algo)) + " by " + sortKeyName(key) + ": 40 records, sorted, same IDs, counters used",
                  out.getSize() == 40 && isSorted(out, comparatorFor(key)) && sum == idSum && st.comparisons > 0);
        }
    }

    DynamicArray<Student> byId, byName, byCgpa;
    sortRecords(r, SORT_BY_ID, MERGE_SORT, byId);
    sortRecords(r, SORT_BY_NAME, MERGE_SORT, byName);
    sortRecords(r, SORT_BY_CGPA, MERGE_SORT, byCgpa);
    check("SRT1 by ID: first is 1198 (Waqas Ahmad), last is 9785 (Anum Yousaf)", byId[0].id == 1198 && byId[39].id == 9785);
    check("SRT2 by name: first is Adeel Abbasi, last is Zainab Malik",
          compareNames(byName[0].name, "Adeel Abbasi") == 0 && compareNames(byName[39].name, "Zainab Malik") == 0);
    check("SRT3 by CGPA: lowest is 2.45 (Faisal Rehman), highest is 3.95 (Rabia Anwar)",
          byCgpa[0].cgpa == 2.45f && byCgpa[0].id == 2683 && byCgpa[39].cgpa == 3.95f && byCgpa[39].id == 3845);
    check("SRT4 sorting a copy leaves the linked list untouched (still insertion order)", r.getList().get(0).id == 4821 && r.getList().get(1).id == 1307);

    StudentRecords empty;
    DynamicArray<Student> out;
    SortStats st = sortRecords(empty, SORT_BY_ID, QUICK_SORT, out);
    check("SRT5 sorting an empty store gives an empty array and zero comparisons", out.getSize() == 0 && st.comparisons == 0);

    StudentRecords one;
    one.addStudent(makeStudent(5, "Only", 3.0f));
    st = sortRecords(one, SORT_BY_NAME, HEAP_SORT, out);
    check("SRT6 sorting one record gives that record", out.getSize() == 1 && out[0].id == 5);

    string shown = capture([&]() { displayStudentArray(byName); });
    check("SRT7 displayStudentArray prints the table and total", contains(shown, "Adeel Abbasi") && contains(shown, "Total: 40 record(s)"));
}

static void testStability() {
    section("Stability (equal keys must keep their original order)");
    int algos[] = {BUBBLE_SORT, INSERTION_SORT, MERGE_SORT};
    for (int k = 0; k < 3; k++) {
        int algo = algos[k];
        DynamicArray<Item> items;
        Random rng(99u);
        for (int i = 0; i < 300; i++) {
            Item it;
            it.key = rng.nextInt(0, 6);   // only 7 distinct keys, so there are lots of ties
            it.order = i;
            items.push(it);
        }
        SortStats st;
        runSort(algo, items, cmpItemKey, st);
        bool sorted = isSorted(items, cmpItemKey);
        bool stable = true;
        for (int i = 1; i < items.getSize(); i++) {
            if (items[i - 1].key == items[i].key && items[i - 1].order > items[i].order) stable = false;
        }
        check(string(sortAlgoName(algo)) + " is stable (300 items, 7 distinct keys)", sorted && stable);
    }
}

static void testCounters() {
    section("Counters: known results that match the theory");

    // Sorted input of 5 elements, reverse input of 5 elements
    int sortedV[] = {1, 2, 3, 4, 5};
    int reverseV[] = {5, 4, 3, 2, 1};
    SortStats st;

    st.reset(); { DynamicArray<int> a = makeInts(sortedV, 5); bubbleSort(a, cmpInt, st); }
    check("C1  bubble, sorted n=5: 4 comparisons, 0 swaps (early exit)", st.comparisons == 4 && st.swaps == 0);
    st.reset(); { DynamicArray<int> a = makeInts(reverseV, 5); bubbleSort(a, cmpInt, st); }
    check("C2  bubble, reverse n=5: 10 comparisons, 10 swaps (n(n-1)/2)", st.comparisons == 10 && st.swaps == 10);

    st.reset(); { DynamicArray<int> a = makeInts(sortedV, 5); insertionSort(a, cmpInt, st); }
    check("C3  insertion, sorted n=5: 4 comparisons, 0 swaps", st.comparisons == 4 && st.swaps == 0);
    st.reset(); { DynamicArray<int> a = makeInts(reverseV, 5); insertionSort(a, cmpInt, st); }
    check("C4  insertion, reverse n=5: 10 comparisons, 10 swaps", st.comparisons == 10 && st.swaps == 10);

    st.reset(); { DynamicArray<int> a = makeInts(sortedV, 5); selectionSort(a, cmpInt, st); }
    check("C5  selection, sorted n=5: 10 comparisons, 0 swaps", st.comparisons == 10 && st.swaps == 0);
    st.reset(); { DynamicArray<int> a = makeInts(reverseV, 5); selectionSort(a, cmpInt, st); }
    check("C6  selection, reverse n=5: 10 comparisons, 2 swaps (at most n-1)", st.comparisons == 10 && st.swaps == 2);

    int sorted8[] = {1, 2, 3, 4, 5, 6, 7, 8};
    int reverse8[] = {8, 7, 6, 5, 4, 3, 2, 1};
    st.reset(); { DynamicArray<int> a = makeInts(sorted8, 8); shellSort(a, cmpInt, st); }
    check("C7  shell, sorted n=8: 17 comparisons (gaps 4, 2, 1 give 4+6+7), 0 swaps", st.comparisons == 17 && st.swaps == 0);

    st.reset(); { DynamicArray<int> a = makeInts(sorted8, 8); mergeSort(a, cmpInt, st); }
    check("C8  merge, sorted n=8: 12 comparisons, 0 swaps, 24 moves", st.comparisons == 12 && st.swaps == 0 && st.moves == 24);
    st.reset(); { DynamicArray<int> a = makeInts(reverse8, 8); mergeSort(a, cmpInt, st); }
    check("C9  merge, reverse n=8: 12 comparisons, 0 swaps, 24 moves", st.comparisons == 12 && st.swaps == 0 && st.moves == 24);

    st.reset(); { DynamicArray<int> a = makeInts(sortedV, 5); quickSort(a, cmpInt, st); }
    check("C10 quick, sorted n=5: 10 comparisons (4+3+2+1 = the O(n^2) worst case), 0 swaps", st.comparisons == 10 && st.swaps == 0);

    // The O(n^2) algorithms must beat each other in the expected direction, and the O(n log n) ones must win.
    Random rng(5u);
    DynamicArray<int> big;
    for (int i = 0; i < 1000; i++) big.push(rng.nextInt(0, 100000));
    SortStats bubble, insertion, merge, heap, quick;
    { DynamicArray<int> a(big); bubbleSort(a, cmpInt, bubble); }
    { DynamicArray<int> a(big); insertionSort(a, cmpInt, insertion); }
    { DynamicArray<int> a(big); mergeSort(a, cmpInt, merge); }
    { DynamicArray<int> a(big); heapSort(a, cmpInt, heap); }
    { DynamicArray<int> a(big); quickSort(a, cmpInt, quick); }
    check("C11 random n=1000: merge/heap/quick use far fewer comparisons than bubble",
          merge.comparisons * 10 < bubble.comparisons && heap.comparisons * 10 < bubble.comparisons && quick.comparisons * 10 < bubble.comparisons);
    check("C12 random n=1000: bubble and insertion do the same number of swaps (= number of inversions)",
          bubble.swaps == insertion.swaps);
    check("C13 random n=1000: merge sort comparisons stay below n*log2(n) (about 9966)", merge.comparisons < 9966);

    // Quick sort worst case grows quadratically: doubling n should roughly quadruple the comparisons.
    SortStats q1, q2;
    { DynamicArray<int> a; for (int i = 0; i < 500; i++) a.push(i); quickSort(a, cmpInt, q1); }
    { DynamicArray<int> a; for (int i = 0; i < 1000; i++) a.push(i); quickSort(a, cmpInt, q2); }
    check("C14 quick, sorted n=500: exactly n(n-1)/2 = 124750 comparisons", q1.comparisons == 124750);
    check("C15 quick, sorted n=1000: exactly 499500 comparisons (4x for 2x the data)", q2.comparisons == 499500);

    // Quick sort on a long sorted array must not overflow the call stack (it recurses into the smaller side).
    SortStats q3;
    { DynamicArray<int> a; for (int i = 0; i < 20000; i++) a.push(i); quickSort(a, cmpInt, q3);
      check("C16 quick sort survives a sorted array of 20000 (call stack stays shallow)", isSorted(a, cmpInt) && a.getSize() == 20000); }
}

// ---------------------------------------------------------------------------
// Benchmark generator and runner
// ---------------------------------------------------------------------------
static void testBenchmark() {
    section("Benchmark data and runner");
    Random rng(1u);

    for (int c = 0; c < DATA_CASE_COUNT; c++) {
        DynamicArray<Student> d;
        generateStudentData(d, c, 200, rng);
        bool uniqueIds = true;
        long long idSum = 0;
        for (int i = 0; i < d.getSize(); i++) idSum += d[i].id;
        // IDs are 1001..1200, so the sum is fixed and every one must be present once
        uniqueIds = (idSum == 200LL * 1001 + 199LL * 200 / 2);
        bool allDistinct = true;
        DynamicArray<Student> copy(d);
        SortStats st;
        heapSort(copy, compareById, st);
        for (int i = 0; i < copy.getSize(); i++) if (copy[i].id != 1001 + i) allDistinct = false;
        check(string("generator '") + dataCaseName(c) + "': 200 records with the unique IDs 1001..1200",
              d.getSize() == 200 && uniqueIds && allDistinct);
    }

    DynamicArray<Student> d;
    generateStudentData(d, CASE_SORTED, 100, rng);
    check("B5  'Already sorted' data is in ascending ID order", isSorted(d, compareById));
    generateStudentData(d, CASE_REVERSE, 100, rng);
    check("B6  'Reverse sorted' data is in descending ID order", compareById(d[0], d[99]) > 0 && !isSorted(d, compareById));
    bool strictlyDescending = true;
    for (int i = 1; i < d.getSize(); i++) if (d[i - 1].id <= d[i].id) strictlyDescending = false;
    check("B7  'Reverse sorted' IDs strictly descend", strictlyDescending);
    generateStudentData(d, CASE_RANDOM, 100, rng);
    check("B8  'Random' data is not already sorted", !isSorted(d, compareById));

    generateStudentData(d, CASE_DUPLICATES, 500, rng);
    int distinct = 0;
    float seen[5];
    for (int i = 0; i < d.getSize(); i++) {
        bool found = false;
        for (int k = 0; k < distinct; k++) if (seen[k] == d[i].cgpa) found = true;
        if (!found) { if (distinct < 5) seen[distinct] = d[i].cgpa; distinct++; }
    }
    check("B9  'Many duplicates' uses exactly 5 distinct CGPA values over 500 records", distinct == 5);

    DynamicArray<Student> d1, d2;
    Random r1(42u), r2(42u);
    generateStudentData(d1, CASE_RANDOM, 100, r1);
    generateStudentData(d2, CASE_RANDOM, 100, r2);
    bool same = true;
    for (int i = 0; i < 100; i++) if (d1[i].id != d2[i].id || d1[i].cgpa != d2[i].cgpa) same = false;
    check("B10 the same seed gives the same data (results are reproducible)", same);

    generateStudentData(d, CASE_RANDOM, 0, rng);
    check("B11 generating 0 records gives an empty array", d.getSize() == 0);
    generateStudentData(d, CASE_RANDOM, 1, rng);
    check("B12 generating 1 record gives one record", d.getSize() == 1 && d[0].id == 1001);

    check("B13 intToStr writes digits", capture([]() { char b[12]; intToStr(1234567, b); cout << b; }) == "1234567" &&
                                        capture([]() { char b[12]; intToStr(0, b); cout << b; }) == "0");

    // Every algorithm, every case, sizes 50 and 500: output must be sorted. For 5000, only the
    // algorithms that are fast enough to keep the test quick (the benchmark itself runs all of them).
    int small[] = {50, 500};
    for (int c = 0; c < DATA_CASE_COUNT; c++) {
        for (int s = 0; s < 2; s++) {
            DynamicArray<Student> data;
            generateStudentData(data, c, small[s], rng);
            bool allOk = true;
            for (int algo = 0; algo < SORT_ALGO_COUNT; algo++) {
                BenchResult res = benchmarkOne(algo, data, benchmarkComparator(c));
                if (!res.correct) allOk = false;
            }
            check(string("benchmark '") + dataCaseName(c) + "' n=" + to_string(small[s]) + ": all 7 algorithms sort correctly", allOk);
        }
        DynamicArray<Student> data;
        generateStudentData(data, c, 5000, rng);
        int fast[] = {SHELL_SORT, MERGE_SORT, QUICK_SORT, HEAP_SORT};
        bool allOk = true;
        for (int k = 0; k < 4; k++) if (!benchmarkOne(fast[k], data, benchmarkComparator(c)).correct) allOk = false;
        check(string("benchmark '") + dataCaseName(c) + "' n=5000: shell, merge, quick and heap sort correctly", allOk);
    }

    // Expected shapes in the benchmark numbers
    {
        DynamicArray<Student> sortedData, reverseData;
        generateStudentData(sortedData, CASE_SORTED, 500, rng);
        generateStudentData(reverseData, CASE_REVERSE, 500, rng);
        BenchResult bubbleSorted = benchmarkOne(BUBBLE_SORT, sortedData, compareById);
        BenchResult insertionSorted = benchmarkOne(INSERTION_SORT, sortedData, compareById);
        BenchResult quickSorted = benchmarkOne(QUICK_SORT, sortedData, compareById);
        BenchResult mergeSorted = benchmarkOne(MERGE_SORT, sortedData, compareById);
        BenchResult insertionReverse = benchmarkOne(INSERTION_SORT, reverseData, compareById);
        BenchResult selectionReverse = benchmarkOne(SELECTION_SORT, reverseData, compareById);
        check("B14 sorted n=500: bubble and insertion need only 499 comparisons", bubbleSorted.stats.comparisons == 499 && insertionSorted.stats.comparisons == 499);
        check("B15 sorted n=500: quick sort is at its worst (124750 comparisons) and merge sort is far lower",
              quickSorted.stats.comparisons == 124750 && mergeSorted.stats.comparisons < 5000);
        check("B16 reverse n=500: insertion does 124750 swaps (its worst case)", insertionReverse.stats.swaps == 124750);
        check("B17 reverse n=500: selection does only 250 swaps (n/2) even though it is O(n^2)", selectionReverse.stats.swaps == 250);
    }

    // The printed benchmark: run it on small sizes and look for the headings and the 'yes' column.
    int tiny[] = {20, 40};
    string report = capture([&]() { runSortBenchmark(tiny, 2); });
    check("B18 runSortBenchmark prints every case and algorithm name",
          contains(report, "Random order, n = 20") && contains(report, "Already sorted, n = 40") &&
          contains(report, "Reverse sorted, n = 20") && contains(report, "Many duplicates, n = 40 (sorted by CGPA)") &&
          contains(report, "Bubble") && contains(report, "Insertion") && contains(report, "Selection") && contains(report, "Shell") &&
          contains(report, "Merge") && contains(report, "Quick") && contains(report, "Heap"));
    check("B19 runSortBenchmark reports every run as sorted (no 'NO')", !contains(report, " NO"));
    check("B20 sortAlgoName covers all 7 algorithms and rejects an unknown number",
          string(sortAlgoName(BUBBLE_SORT)) == "Bubble" && string(sortAlgoName(HEAP_SORT)) == "Heap" &&
          string(sortAlgoName(99)) == "Unknown");
}


static void testNewSampleData() {
    cout << "\n=== New 65-student sample data (values worked out independently) ===" << endl;
    StudentRecords r;
    int added = r.loadSampleData();
    check("W1  loadSampleData adds 65 records", added == 65 && r.getCount() == 65);
    DynamicArray<Student> arr;
    r.toArray(arr);
    bool valid = true, unique = true;
    for (int i = 0; i < arr.getSize(); i++) {
        if (!isValidStudent(arr[i])) valid = false;
        for (int j = i + 1; j < arr.getSize(); j++) if (arr[i].id == arr[j].id) unique = false;
    }
    check("W2  every record is valid", valid);
    check("W3  every ID is unique", unique);
    int shared = 0;
    for (int i = 0; i < arr.getSize(); i++) {
        for (int j = 0; j < arr.getSize(); j++) if (i != j && arr[i].cgpa == arr[j].cgpa) { shared++; break; }
    }
    check("W4  54 students share their CGPA with someone else (ties exist for the sort tests)", shared == 54);
    check("W5  loading the sample data twice adds nothing", r.loadSampleData() == 0 && r.getCount() == 65);

    DynamicArray<Student> out;
    sortRecords(r, SORT_BY_ID, MERGE_SORT, out);
    check("W6  by ID: first is 1180, last is 9738", out[0].id == 1180 && out[64].id == 9738);
    sortRecords(r, SORT_BY_NAME, MERGE_SORT, out);
    check("W7  by name: first is Affan Baloch, last is Zohaib Chaudhry",
          compareNames(out[0].name, "Affan Baloch") == 0 && compareNames(out[64].name, "Zohaib Chaudhry") == 0);
    sortRecords(r, SORT_BY_CGPA, MERGE_SORT, out);
    check("W8  by CGPA: lowest is 2.25, highest is 3.95", out[0].cgpa == 2.25f && out[64].cgpa == 3.95f);
    const int tie[3] = {9252, 5492, 1352};
    bool kept = true;
    for (int i = 0; i < 3; i++) if (out[65 - 3 + i].id != tie[i]) kept = false;
    check("W9  the 3 students with the top CGPA keep their original order (stable sort)", kept);

    DynamicArray<Student> reference;
    sortRecords(r, SORT_BY_ID, MERGE_SORT, reference);
    bool allSame = true;
    for (int algo = 0; algo < SORT_ALGO_COUNT; algo++) {
        sortRecords(r, SORT_BY_ID, algo, out);
        for (int i = 0; i < 65; i++) if (out[i].id != reference[i].id) allSame = false;
    }
    check("W10 all 7 algorithms give the same order by ID", allSame);
}

int main() {
    dsVerbose = false;   // some tests trigger errors on purpose; keep the output clean

    cout << "Testing student.h, utils.h and sorting.h" << endl;
    testStudentBasics();
    testStudentRecords();
    testSampleData();

    section("Sorting algorithms on integers (edge cases and random data)");
    for (int algo = 0; algo < SORT_ALGO_COUNT; algo++) testAlgorithmCorrectness(algo);

    testSortingRecords();
    testStability();
    testCounters();
    testBenchmark();
    testNewSampleData();

    cout << "\n-----------------------------------" << endl;
    cout << "Passed: " << passed << "   Failed: " << failed << endl;
    cout << (failed == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED") << endl;
    return failed == 0 ? 0 : 1;
}
