// =============================================================================
// test_search_hash.cpp : Test table for search.h and hash_table.h
//
// Build and run:
//   g++ -std=c++17 -Wall -Wextra -o test_sh test_search_hash.cpp && ./test_sh
//
// Each line prints PASS or FAIL; the exit code is 0 only if everything passed.
// (Test code may use <sstream> and <string>; the project modules do not.)
// =============================================================================
#include "search.h"
#include "test_data.h"
#include "hash_table.h"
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

// Array of n students with IDs 2, 4, 6, ... 2n (sorted). Odd numbers are therefore "not found".
static void makeEvenIdArray(DynamicArray<Student>& a, int n) {
    a.clear();
    for (int i = 1; i <= n; i++) a.push(makeStudent(2 * i, "S", 3.0f));
}

// ---------------------------------------------------------------------------
// Linear search
// ---------------------------------------------------------------------------
static void testLinearSearch() {
    section("Linear search (linked list and array)");

    StudentRecords empty;
    DynamicArray<Student> emptyArr;
    SearchStats st;
    check("LS1  list: empty store -> -1, 0 comparisons", linearSearchList(empty, 5, st) == -1 && st.comparisons == 0);
    st.reset();
    check("LS2  array: empty array -> -1, 0 comparisons", linearSearchArray(emptyArr, 5, st) == -1 && st.comparisons == 0);

    StudentRecords r;
    for (int i = 1; i <= 10; i++) r.addStudent(makeStudent(i * 10, "S", 3.0f));   // ids 10, 20, ... 100
    DynamicArray<Student> arr;
    r.toArray(arr);

    st.reset();
    check("LS3  list: first record found at 0 with 1 comparison", linearSearchList(r, 10, st) == 0 && st.comparisons == 1);
    st.reset();
    check("LS4  list: middle record (id 50) found at 4 with 5 comparisons", linearSearchList(r, 50, st) == 4 && st.comparisons == 5);
    st.reset();
    check("LS5  list: last record found at 9 with 10 comparisons (worst case)", linearSearchList(r, 100, st) == 9 && st.comparisons == 10);
    st.reset();
    check("LS6  list: missing id -> -1 after 10 comparisons (worst case)", linearSearchList(r, 55, st) == -1 && st.comparisons == 10);

    st.reset();
    check("LS7  array: first record found at 0 with 1 comparison", linearSearchArray(arr, 10, st) == 0 && st.comparisons == 1);
    st.reset();
    check("LS8  array: middle record (id 50) found at 4 with 5 comparisons", linearSearchArray(arr, 50, st) == 4 && st.comparisons == 5);
    st.reset();
    check("LS9  array: last record found at 9 with 10 comparisons", linearSearchArray(arr, 100, st) == 9 && st.comparisons == 10);
    st.reset();
    check("LS10 array: missing id -> -1 after 10 comparisons", linearSearchArray(arr, 55, st) == -1 && st.comparisons == 10);

    StudentRecords one;
    one.addStudent(makeStudent(7, "Solo", 3.0f));
    st.reset();
    check("LS11 list: single record found with 1 comparison", linearSearchList(one, 7, st) == 0 && st.comparisons == 1);
    st.reset();
    check("LS12 list: single record, wrong id -> -1 with 1 comparison", linearSearchList(one, 8, st) == -1 && st.comparisons == 1);

    StudentRecords sample;
    loadLegacyTestRecords(sample);
    DynamicArray<Student> sampleArr;
    sample.toArray(sampleArr);
    bool agree = true;
    for (int i = 0; i < sampleArr.getSize(); i++) {
        SearchStats a, b;
        int ia = linearSearchList(sample, sampleArr[i].id, a);
        int ib = linearSearchArray(sampleArr, sampleArr[i].id, b);
        if (ia != i || ib != i || a.comparisons != i + 1 || b.comparisons != i + 1) agree = false;
    }
    check("LS13 on the 40 sample records, list and array search agree for every id (position i costs i + 1)", agree);
}

// ---------------------------------------------------------------------------
// Binary search
// ---------------------------------------------------------------------------
static void testBinarySearch() {
    section("Binary search (iterative and recursive)");

    DynamicArray<Student> a;
    SearchStats st;
    check("BS1  empty array -> -1, 0 comparisons (iterative)", binarySearchIterative(a, 5, st) == -1 && st.comparisons == 0);
    st.reset();
    check("BS2  empty array -> -1, 0 comparisons (recursive)", binarySearchRecursive(a, 5, st) == -1 && st.comparisons == 0);

    a.push(makeStudent(10, "One", 3.0f));
    st.reset();
    check("BS3  single item found with 1 comparison (iterative)", binarySearchIterative(a, 10, st) == 0 && st.comparisons == 1);
    st.reset();
    check("BS4  single item found with 1 comparison (recursive)", binarySearchRecursive(a, 10, st) == 0 && st.comparisons == 1);
    st.reset();
    check("BS5  single item, id smaller -> -1 with 1 comparison", binarySearchIterative(a, 5, st) == -1 && st.comparisons == 1);
    st.reset();
    check("BS6  single item, id larger -> -1 with 1 comparison", binarySearchRecursive(a, 15, st) == -1 && st.comparisons == 1);

    makeEvenIdArray(a, 2);   // ids 2, 4
    bool twoOk = true;
    for (int k = 0; k <= 6; k++) {
        SearchStats x, y;
        int ri = binarySearchIterative(a, k, x);
        int rr = binarySearchRecursive(a, k, y);
        int expected = (k == 2) ? 0 : (k == 4 ? 1 : -1);
        if (ri != expected || rr != expected || x.comparisons != y.comparisons) twoOk = false;
    }
    check("BS7  two items: every id from 0 to 6 gives the right answer in both versions", twoOk);

    makeEvenIdArray(a, 7);   // ids 2, 4, ... 14, midpoint is index 3 (id 8)
    st.reset();
    check("BS8  the middle item is found with 1 comparison", binarySearchIterative(a, 8, st) == 3 && st.comparisons == 1);
    st.reset();
    check("BS9  first item (id 2) found at 0", binarySearchIterative(a, 2, st) == 0);
    st.reset();
    check("BS10 last item (id 14) found at 6", binarySearchRecursive(a, 14, st) == 6);
    st.reset();
    check("BS11 id below the smallest -> -1", binarySearchIterative(a, 1, st) == -1);
    st.reset();
    check("BS12 id above the largest -> -1", binarySearchRecursive(a, 99, st) == -1);
    st.reset();
    check("BS13 id between two stored ids -> -1", binarySearchIterative(a, 7, st) == -1);

    // For every size from 1 to 100: every present id is found at the right index, every absent id
    // is rejected, both versions agree on result AND comparison count, and nothing exceeds floor(log2 n) + 1.
    bool allCorrect = true, versionsAgree = true, withinBound = true, boundReached = true;
    for (int n = 1; n <= 100; n++) {
        makeEvenIdArray(a, n);
        int bound = log2Floor(n) + 1;
        long long worstFound = 0;
        for (int key = 0; key <= 2 * n + 1; key++) {
            SearchStats x, y;
            int ri = binarySearchIterative(a, key, x);
            int rr = binarySearchRecursive(a, key, y);
            int expected = (key >= 2 && key <= 2 * n && key % 2 == 0) ? key / 2 - 1 : -1;
            if (ri != expected || rr != expected) allCorrect = false;
            if (x.comparisons != y.comparisons) versionsAgree = false;
            if (x.comparisons > bound) withinBound = false;
            if (expected >= 0 && x.comparisons > worstFound) worstFound = x.comparisons;
        }
        if (worstFound != bound) boundReached = false;
    }
    check("BS14 sizes 1..100: every present and absent id gives the right answer (iterative and recursive)", allCorrect);
    check("BS15 sizes 1..100: iterative and recursive use the same number of comparisons for every query", versionsAgree);
    check("BS16 sizes 1..100: no search ever needs more than floor(log2 n) + 1 comparisons", withinBound);
    check("BS17 sizes 1..100: the bound floor(log2 n) + 1 is actually reached by some present id", boundReached);

    makeEvenIdArray(a, 40);
    int maxCmp = 0;
    for (int key = 0; key <= 81; key++) {
        SearchStats x;
        binarySearchIterative(a, key, x);
        if (x.comparisons > maxCmp) maxCmp = (int)x.comparisons;
    }
    check("BS18 n = 40: the worst case is exactly 6 comparisons (the project's number for the report)", maxCmp == 6);

    // The precondition: binary search is only valid on data sorted by ID.
    StudentRecords sample;
    loadLegacyTestRecords(sample);
    DynamicArray<Student> unsorted, sorted;
    sample.toArray(unsorted);
    sortRecords(sample, SORT_BY_ID, MERGE_SORT, sorted);
    int missedUnsorted = 0, missedSorted = 0;
    for (int i = 0; i < unsorted.getSize(); i++) {
        SearchStats x, y;
        if (binarySearchIterative(unsorted, unsorted[i].id, x) < 0) missedUnsorted++;
        if (binarySearchIterative(sorted, unsorted[i].id, y) < 0) missedSorted++;
    }
    check("BS19 isSortedById: false for the sample records in entry order, true after sorting",
          !isSortedById(unsorted) && isSortedById(sorted));
    check("BS20 on UNSORTED data binary search misses records that are really there", missedUnsorted > 0);
    check("BS21 on data sorted by ID, binary search finds all 40 records", missedSorted == 0);
    DynamicArray<Student> none, solo;
    solo.push(makeStudent(9, "Solo", 3.0f));
    check("BS22 isSortedById on empty and single-item arrays is true", isSortedById(none) && isSortedById(solo));
}

// ---------------------------------------------------------------------------
// Search comparison
// ---------------------------------------------------------------------------
static void testSearchComparison() {
    section("Search comparison on the 40 sample records");
    StudentRecords sample;
    loadLegacyTestRecords(sample);

    SearchSummary list = summarizeSearch(SEARCH_LINEAR_LIST, sample);
    SearchSummary arr = summarizeSearch(SEARCH_LINEAR_ARRAY, sample);
    SearchSummary it = summarizeSearch(SEARCH_BINARY_ITERATIVE, sample);
    SearchSummary rec = summarizeSearch(SEARCH_BINARY_RECURSIVE, sample);

    check("SC1  linear: 40 successful searches, average 20.5 comparisons (n(n+1)/2 / n), worst 40",
          list.foundQueries == 40 && list.avgFound == 20.5 && list.worstFound == 40);
    check("SC2  linear: every unsuccessful search costs exactly 40 comparisons",
          list.notFoundQueries > 0 && list.avgNotFound == 40.0 && list.worstNotFound == 40);
    check("SC3  linked list and array give identical linear-search numbers",
          list.avgFound == arr.avgFound && list.worstFound == arr.worstFound &&
          list.avgNotFound == arr.avgNotFound && list.worstNotFound == arr.worstNotFound);
    check("SC4  binary: worst case at most floor(log2 40) + 1 = 6, for found and not found",
          it.worstFound <= 6 && it.worstNotFound <= 6 && it.worstFound >= 1);
    check("SC5  binary needs far fewer comparisons than linear on average",
          it.avgFound < 6.0 && it.avgNotFound < 7.0 && it.avgFound * 3 < list.avgFound);
    check("SC6  iterative and recursive binary search report identical numbers",
          it.avgFound == rec.avgFound && it.worstFound == rec.worstFound &&
          it.avgNotFound == rec.avgNotFound && it.worstNotFound == rec.worstNotFound &&
          it.foundQueries == rec.foundQueries && it.notFoundQueries == rec.notFoundQueries);

    StudentRecords empty;
    SearchSummary e = summarizeSearch(SEARCH_BINARY_ITERATIVE, empty);
    check("SC7  an empty store gives an all-zero summary", e.foundQueries == 0 && e.notFoundQueries == 0 && e.avgFound == 0.0 && e.worstFound == 0);

    string report = capture([&]() { runSearchComparison(sample); });
    check("SC8  runSearchComparison prints all four methods and the theory line",
          contains(report, "Linear (linked list)") && contains(report, "Linear (array)") &&
          contains(report, "Binary (iterative)") && contains(report, "Binary (recursive)") &&
          contains(report, "floor(log2 n) + 1 = 6") && contains(report, "n = 40"));
    check("SC9  searchMethodName rejects an unknown number", string(searchMethodName(42)) == "Unknown");
    check("SC10 log2Floor: 1->0, 2->1, 3->1, 4->2, 40->5, 1024->10",
          log2Floor(1) == 0 && log2Floor(2) == 1 && log2Floor(3) == 1 && log2Floor(4) == 2 && log2Floor(40) == 5 && log2Floor(1024) == 10);
}

// ---------------------------------------------------------------------------
// Prime helpers and construction
// ---------------------------------------------------------------------------
static void testHashSetup() {
    section("Hash table: prime helpers and construction");

    check("P1  isPrime: 2, 3, 5, 97, 101, 211 are prime", isPrime(2) && isPrime(3) && isPrime(5) && isPrime(97) && isPrime(101) && isPrime(211));
    check("P2  isPrime: 0, 1, 4, 100, 121 are not prime", !isPrime(0) && !isPrime(1) && !isPrime(4) && !isPrime(100) && !isPrime(121));
    check("P3  nextPrime: 1->2, 2->2, 100->101, 101->101, 102->103", nextPrime(1) == 2 && nextPrime(2) == 2 && nextPrime(100) == 101 && nextPrime(101) == 101 && nextPrime(102) == 103);
    check("P4  largestPrimeBelow: 101->97, 211->199, 3->2, 2->0, 0->0",
          largestPrimeBelow(101) == 97 && largestPrimeBelow(211) == 199 && largestPrimeBelow(3) == 2 &&
          largestPrimeBelow(2) == 0 && largestPrimeBelow(0) == 0);

    HashTable chain(HASH_CHAINING, 100), linear(HASH_LINEAR_PROBING, 100), dbl(HASH_DOUBLE_HASHING, 100);
    check("P5  chaining and linear probing keep the requested size 100", chain.getCapacity() == 100 && linear.getCapacity() == 100);
    check("P6  double hashing rounds 100 up to the prime 101", dbl.getCapacity() == 101);
    check("P7  a new table is empty with load factor 0", chain.isEmpty() && linear.getSize() == 0 && dbl.loadFactor() == 0.0);
    check("P8  getMethod returns the chosen technique", chain.getMethod() == HASH_CHAINING && linear.getMethod() == HASH_LINEAR_PROBING && dbl.getMethod() == HASH_DOUBLE_HASHING);

    HashTable tiny0(HASH_LINEAR_PROBING, 0), tiny1(HASH_CHAINING, 1), tinyD(HASH_DOUBLE_HASHING, 1);
    check("P9  sizes below 2 are raised to 2", tiny0.getCapacity() == 2 && tiny1.getCapacity() == 2 && tinyD.getCapacity() == 2);
    HashTable d3(HASH_DOUBLE_HASHING, 3), d101(HASH_DOUBLE_HASHING, 101), d102(HASH_DOUBLE_HASHING, 102);
    check("P10 double hashing: 3 stays 3, 101 stays 101, 102 becomes 103", d3.getCapacity() == 3 && d101.getCapacity() == 101 && d102.getCapacity() == 103);

    bool hashesOk = true;
    for (int key = 1; key <= 5000; key++) {
        int h = dbl.homeSlot(key);
        int s = dbl.stepSize(key);
        if (h < 0 || h >= 101 || h != key % 101) hashesOk = false;
        if (s < 1 || s > 97) hashesOk = false;
    }
    check("P11 homeSlot is key mod 101 and stepSize is always between 1 and 97", hashesOk);
    check("P12 negative keys still give valid slot and step", dbl.homeSlot(-1) == 100 && dbl.stepSize(-1) >= 1 && dbl.stepSize(-1) <= 97);
    check("P13 known values: step(5) = 92, step(106) = 88, step(207) = 84", dbl.stepSize(5) == 92 && dbl.stepSize(106) == 88 && dbl.stepSize(207) == 84);
}

// ---------------------------------------------------------------------------
// Behaviour common to all three techniques
// ---------------------------------------------------------------------------
static void testHashCommon(int method) {
    string who = string(hashMethodName(method)) + ": ";
    HashTable t(method, 101);
    Student out;

    check(who + "search on an empty table returns false", !t.search(1001) && t.getLastProbes() == 1);
    check(who + "remove on an empty table returns false", !t.remove(1001));
    check(who + "insert returns HASH_INSERTED and the table has 1 item",
          t.insert(makeStudent(1001, "Ali", 3.5f)) == HASH_INSERTED && t.getSize() == 1 && !t.isEmpty());
    check(who + "search finds the record and returns its data",
          t.search(1001, &out) && out.id == 1001 && out.cgpa == 3.5f && compareNames(out.name, "Ali") == 0);
    check(who + "search without an output pointer works", t.search(1001));
    check(who + "a record in an otherwise empty table is found with 1 probe", t.search(1001) && t.getLastProbes() == 1);
    check(who + "inserting the same ID again returns HASH_DUPLICATE and changes nothing",
          t.insert(makeStudent(1001, "Other", 1.0f)) == HASH_DUPLICATE && t.getSize() == 1 &&
          t.search(1001, &out) && compareNames(out.name, "Ali") == 0);
    check(who + "search for a missing ID returns false", !t.search(2002));
    check(who + "invalid IDs (0 and negative) are rejected on insert",
          t.insert(makeStudent(0, "Zero", 3.0f)) == HASH_INVALID && t.insert(makeStudent(-3, "Neg", 3.0f)) == HASH_INVALID && t.getSize() == 1);
    check(who + "search and remove with an invalid ID return false", !t.search(0) && !t.search(-5) && !t.remove(0) && !t.remove(-5));

    check(who + "remove returns true and the removed record",
          t.remove(1001, &out) && out.id == 1001 && compareNames(out.name, "Ali") == 0 && t.getSize() == 0 && t.isEmpty());
    check(who + "after remove, search returns false", !t.search(1001));
    check(who + "remove of the same ID again returns false", !t.remove(1001));
    check(who + "an ID can be inserted again after being removed",
          t.insert(makeStudent(1001, "Ali Again", 2.5f)) == HASH_INSERTED && t.search(1001, &out) && compareNames(out.name, "Ali Again") == 0);
    check(who + "remove without an output pointer works", t.remove(1001) && t.isEmpty());

    // Several records that all share one home slot (same key mod 101) must all stay findable.
    t.insert(makeStudent(7, "A", 3.0f));
    t.insert(makeStudent(108, "B", 3.1f));
    t.insert(makeStudent(209, "C", 3.2f));
    t.insert(makeStudent(310, "D", 3.3f));
    bool allThere = t.getSize() == 4 && t.search(7) && t.search(108) && t.search(209) && t.search(310);
    check(who + "four records with the same home slot are all stored and found", allThere);
    check(who + "removing one of them leaves the others findable",
          t.remove(108) && t.search(7) && !t.search(108) && t.search(209) && t.search(310) && t.getSize() == 3);
    check(who + "removing the first one inserted leaves the others findable",
          t.remove(7) && !t.search(7) && t.search(209) && t.search(310) && t.getSize() == 2);

    string shown = capture([&]() { t.display(); });
    check(who + "display prints the technique name, size and the stored IDs",
          contains(shown, hashMethodName(method)) && contains(shown, "table size 101") && contains(shown, "items 2") &&
          contains(shown, "209") && contains(shown, "310"));
    HashTable emptyTable(method, 11);
    check(who + "display of an empty table says so", contains(capture([&]() { emptyTable.display(); }), "(table is empty)"));
}

// ---------------------------------------------------------------------------
// Exact probe counts with keys that all share home slot 5 in a table of 101
// ---------------------------------------------------------------------------
static void testHashCollisions() {
    section("Hash table: exact collisions and probes (keys 5, 106, 207 all hash to slot 5 of 101)");
    Student out;

    {
        HashTable t(HASH_CHAINING, 101);
        t.insert(makeStudent(5, "A", 3.0f));
        check("CH1  chaining: first key, no collision, 1 probe", t.getLastProbes() == 1 && t.getStats().collisions == 0);
        t.insert(makeStudent(106, "B", 3.0f));
        check("CH2  chaining: second key collides, 1 probe (one node compared)", t.getLastProbes() == 1 && t.getStats().collisions == 1);
        t.insert(makeStudent(207, "C", 3.0f));
        check("CH3  chaining: third key collides, 2 probes", t.getLastProbes() == 2 && t.getStats().collisions == 2);
        check("CH4  chaining: totals are 3 insertions, 2 collisions, 4 insert probes",
              t.getStats().insertions == 3 && t.getStats().collisions == 2 && t.getStats().insertProbes == 4);
        check("CH5  chaining: all three sit in bucket 5 (chain length 3, longest chain 3)",
              t.entriesAt(5) == 3 && t.longestChain() == 3 && t.keyAtSlot(5) == 5);
        check("CH6  chaining: search 5 = 1 probe, 106 = 2 probes, 207 = 3 probes",
              t.search(5) && t.getLastProbes() == 1 && t.search(106) && t.getLastProbes() == 2 && t.search(207) && t.getLastProbes() == 3);
        check("CH7  chaining: missing key 308 (same bucket) costs 3 probes; missing key 6 (empty bucket) costs 1",
              !t.search(308) && t.getLastProbes() == 3 && !t.search(6) && t.getLastProbes() == 1);
        check("CH8  chaining: removing the middle node shortens the chain, 207 now costs 2 probes",
              t.remove(106) && t.getLastProbes() == 2 && t.entriesAt(5) == 2 && t.search(207) && t.getLastProbes() == 2);
        check("CH9  chaining: other buckets are untouched", t.entriesAt(6) == 0 && t.keyAtSlot(6) == -1 && t.entriesAt(-1) == 0 && t.entriesAt(101) == 0);
    }

    {
        HashTable t(HASH_LINEAR_PROBING, 101);
        t.insert(makeStudent(5, "A", 3.0f));
        check("LP1  linear: first key lands in slot 5 with 1 probe", t.keyAtSlot(5) == 5 && t.getLastProbes() == 1);
        t.insert(makeStudent(106, "B", 3.0f));
        check("LP2  linear: second key moves to slot 6 (2 probes)", t.keyAtSlot(6) == 106 && t.getLastProbes() == 2);
        t.insert(makeStudent(207, "C", 3.0f));
        check("LP3  linear: third key moves to slot 7 (3 probes)", t.keyAtSlot(7) == 207 && t.getLastProbes() == 3);
        check("LP4  linear: totals are 3 insertions, 2 collisions, 6 insert probes",
              t.getStats().insertions == 3 && t.getStats().collisions == 2 && t.getStats().insertProbes == 6);
        check("LP5  linear: search 207 costs 3 probes; missing 308 costs 4 (slots 5, 6, 7, then empty 8)",
              t.search(207) && t.getLastProbes() == 3 && !t.search(308) && t.getLastProbes() == 4);
        check("LP6  linear: a key whose home slot belongs to another chain: search 6 (missing) costs 3 probes",
              !t.search(6) && t.getLastProbes() == 3);
        check("LP7  linear: longestChain is 0 for open addressing", t.longestChain() == 0);

        // Deletion markers
        check("LP8  linear: remove 106 leaves a deleted marker in slot 6",
              t.remove(106, &out) && out.id == 106 && t.slotIsDeleted(6) && t.keyAtSlot(6) == -1 && t.getSize() == 2);
        check("LP9  linear: searching 207 still works past the marker (3 probes)", t.search(207) && t.getLastProbes() == 3);
        check("LP10 linear: inserting 207 again is still detected as a duplicate (found beyond the marker)",
              t.insert(makeStudent(207, "Dup", 1.0f)) == HASH_DUPLICATE && t.getSize() == 2);
        check("LP11 linear: inserting 308 reuses the marker in slot 6 (4 probes: it still checks up to the empty slot 8)",
              t.insert(makeStudent(308, "D", 3.0f)) == HASH_INSERTED && t.keyAtSlot(6) == 308 && !t.slotIsDeleted(6) && t.getLastProbes() == 4);
        check("LP12 linear: all of 5, 308, 207 are findable", t.search(5) && t.search(308) && t.search(207));
        string shown = capture([&]() { t.remove(308); t.display(); });
        check("LP13 linear: display shows the deleted marker and the home slot of displaced keys",
              contains(shown, "<deleted>") && contains(shown, "(home slot 5)"));
    }

    {
        HashTable t(HASH_DOUBLE_HASHING, 101);
        t.insert(makeStudent(5, "A", 3.0f));
        check("DH1  double: first key lands in slot 5 with 1 probe", t.keyAtSlot(5) == 5 && t.getLastProbes() == 1);
        t.insert(makeStudent(106, "B", 3.0f));
        check("DH2  double: 106 jumps by its step 88 to slot (5 + 88) mod 101 = 93 (2 probes)", t.keyAtSlot(93) == 106 && t.getLastProbes() == 2);
        t.insert(makeStudent(207, "C", 3.0f));
        check("DH3  double: 207 jumps by its step 84 to slot (5 + 84) mod 101 = 89 (2 probes)", t.keyAtSlot(89) == 207 && t.getLastProbes() == 2);
        check("DH4  double: totals are 3 insertions, 2 collisions, 5 insert probes",
              t.getStats().insertions == 3 && t.getStats().collisions == 2 && t.getStats().insertProbes == 5);
        check("DH5  double: colliding keys scatter, so slots 6 and 7 stay empty", t.keyAtSlot(6) == -1 && t.keyAtSlot(7) == -1);
        check("DH6  double: search 207 costs 2 probes", t.search(207) && t.getLastProbes() == 2);
        check("DH7  double: missing key 308 costs 2 probes (slot 5, then slot 85 which is empty)", !t.search(308) && t.getLastProbes() == 2);
        check("DH8  double: remove 106 leaves a marker in slot 93, and 5 and 207 stay findable",
              t.remove(106) && t.slotIsDeleted(93) && t.search(5) && t.search(207));
    }

    // Sequential IDs never collide in a table at least as big as the key range: why spread-out IDs are used.
    for (int m = 0; m < HASH_METHOD_COUNT; m++) {
        HashTable t(m, 101);
        for (int id = 1001; id <= 1050; id++) t.insert(makeStudent(id, "S", 3.0f));
        check(string(hashMethodName(m)) + ": 50 consecutive IDs (1001..1050) into 101 slots cause 0 collisions and 50 probes in total",
              t.getStats().collisions == 0 && t.getStats().insertProbes == 50 && t.getSize() == 50);
    }
}

// ---------------------------------------------------------------------------
// Full tables
// ---------------------------------------------------------------------------
static void testHashFull() {
    section("Hash table: full tables, deletion markers and overflow");

    {
        HashTable t(HASH_LINEAR_PROBING, 5);
        for (int k = 1; k <= 5; k++) t.insert(makeStudent(k, "S", 3.0f));
        check("F1  linear (size 5): five keys with different home slots all fit, load factor 1.0",
              t.getSize() == 5 && t.loadFactor() == 1.0 && t.getStats().collisions == 0);
        check("F2  linear: a sixth key is refused with HASH_TABLE_FULL after 5 probes",
              t.insert(makeStudent(6, "S", 3.0f)) == HASH_TABLE_FULL && t.getLastProbes() == 5 && t.getSize() == 5 && t.getStats().failedInserts == 1);
        check("F3  linear: the refused insert did not count as an insertion or change the probe total",
              t.getStats().insertions == 5 && t.getStats().insertProbes == 5);
        bool allFound = true;
        for (int k = 1; k <= 5; k++) if (!t.search(k)) allFound = false;
        check("F4  linear: all five stored keys are still found in the full table", allFound);
        check("F5  linear: searching a missing key in a full table stops after 5 probes (no empty slot to stop at)",
              !t.search(11) && t.getLastProbes() == 5);
        check("F6  linear: a duplicate insert into a full table is HASH_DUPLICATE, not HASH_TABLE_FULL",
              t.insert(makeStudent(3, "Dup", 3.0f)) == HASH_DUPLICATE);

        for (int k = 1; k <= 5; k++) t.remove(k);
        check("F7  linear: after removing everything the table is empty but every slot holds a marker",
              t.isEmpty() && t.slotIsDeleted(0) && t.slotIsDeleted(1) && t.slotIsDeleted(4));
        check("F8  linear: searching a missing key when every slot is a marker stops after 5 probes", !t.search(99) && t.getLastProbes() == 5);
        check("F9  linear: inserting into a table of markers reuses one",
              t.insert(makeStudent(8, "Eight", 3.0f)) == HASH_INSERTED && t.getSize() == 1 && t.search(8) && t.getLastProbes() == 1);
    }

    {
        HashTable t(HASH_DOUBLE_HASHING, 5);
        for (int k = 1; k <= 5; k++) t.insert(makeStudent(k, "S", 3.0f));
        check("F10 double (size 5): five keys fit", t.getSize() == 5 && t.getCapacity() == 5);
        check("F11 double: a sixth key is refused after trying all 5 slots (the step reaches every slot because 5 is prime)",
              t.insert(makeStudent(6, "S", 3.0f)) == HASH_TABLE_FULL && t.getLastProbes() == 5 && t.getStats().failedInserts == 1);
        check("F12 double: searching a missing key in the full table stops after 5 probes", !t.search(11) && t.getLastProbes() == 5);
    }

    // Keys 5 + 101k all share home slot 5. Every one must still find a free slot until the table is full.
    for (int m = 1; m <= 2; m++) {
        HashTable t(m == 1 ? HASH_LINEAR_PROBING : HASH_DOUBLE_HASHING, 101);
        bool allIn = true;
        for (int k = 0; k < 101; k++) if (t.insert(makeStudent(5 + 101 * k, "S", 3.0f)) != HASH_INSERTED) allIn = false;
        check(string(hashMethodName(m)) + ": 101 keys with the same home slot fill all 101 slots (every slot is reachable)", allIn && t.getSize() == 101);
        check(string(hashMethodName(m)) + ": the 102nd key is refused",
              t.insert(makeStudent(5 + 101 * 101, "S", 3.0f)) == HASH_TABLE_FULL && t.getSize() == 101);
        bool allFound = true;
        for (int k = 0; k < 101; k++) if (!t.search(5 + 101 * k)) allFound = false;
        check(string(hashMethodName(m)) + ": all 101 keys are findable", allFound);
    }

    {
        HashTable t(HASH_CHAINING, 5);
        for (int k = 1; k <= 12; k++) t.insert(makeStudent(k, "S", 3.0f));
        check("F13 chaining (size 5): 12 keys all fit, load factor 2.4, longest chain 3 (keys 1, 6, 11)",
              t.getSize() == 12 && t.loadFactor() > 2.39 && t.loadFactor() < 2.41 && t.longestChain() == 3 && t.getStats().failedInserts == 0);
        bool allFound = true;
        for (int k = 1; k <= 12; k++) if (!t.search(k)) allFound = false;
        check("F14 chaining: all 12 keys are findable even though load factor is above 1", allFound);
    }
}

// ---------------------------------------------------------------------------
// Statistics, building from records, random data
// ---------------------------------------------------------------------------
static void testHashStatsAndData() {
    section("Hash table: statistics, records and random data");

    HashTable t(HASH_LINEAR_PROBING, 101);
    t.insert(makeStudent(5, "A", 3.0f));
    t.insert(makeStudent(106, "B", 3.0f));
    t.search(106);
    t.search(5);
    t.search(999999);
    check("HS1  stats count searches and probes (106: 2, 5: 1, missing 999999: 1+ probes)",
          t.getStats().searches == 3 && t.getStats().searchProbes >= 4);
    t.search(0);
    check("HS2  a search with an invalid key is not counted", t.getStats().searches == 3);
    t.resetStats();
    check("HS3  resetStats clears every counter",
          t.getStats().collisions == 0 && t.getStats().insertions == 0 && t.getStats().insertProbes == 0 &&
          t.getStats().failedInserts == 0 && t.getStats().searches == 0 && t.getStats().searchProbes == 0 && t.getLastProbes() == 0);
    check("HS4  resetStats keeps the stored records", t.getSize() == 2 && t.search(5) && t.search(106));

    // Sample records
    StudentRecords sample;
    loadLegacyTestRecords(sample);
    for (int m = 0; m < HASH_METHOD_COUNT; m++) {
        HashTable h(m, 101);
        int inserted = buildHashTable(h, sample);
        bool allMatch = (inserted == 40 && h.getSize() == 40);
        for (SinglyNode<Student>* n = sample.getList().getHead(); n != nullptr; n = n->next) {
            Student got;
            if (!h.search(n->data.id, &got) || compareNames(got.name, n->data.name) != 0 || got.cgpa != n->data.cgpa) allMatch = false;
        }
        check(string(hashMethodName(m)) + ": the 40 sample records are all stored and come back unchanged", allMatch);
        check(string(hashMethodName(m)) + ": building from the same records again inserts nothing (all duplicates)", buildHashTable(h, sample) == 0 && h.getSize() == 40);
        check(string(hashMethodName(m)) + ": an ID that is not in the sample records is not found", !h.search(1234));
    }

    // Random spread-out IDs: all three techniques store exactly the same set
    Random rng(2026u);
    DynamicArray<int> ids;
    generateUniqueIds(ids, 290, 10000, 99999, rng);
    check("HS5  generateUniqueIds gives 290 different values in range", ids.getSize() == 290);
    bool unique = true, inRange = true;
    for (int i = 0; i < ids.getSize(); i++) {
        if (ids[i] < 10000 || ids[i] > 99999) inRange = false;
        for (int j = i + 1; j < ids.getSize(); j++) if (ids[i] == ids[j]) unique = false;
    }
    check("HS6  the generated IDs are unique and inside 10000..99999", unique && inRange);
    DynamicArray<int> tooMany;
    generateUniqueIds(tooMany, 20, 1, 10, rng);
    check("HS7  asking for more unique values than the range holds gives an empty array", tooMany.getSize() == 0);
    generateUniqueIds(tooMany, 0, 1, 10, rng);
    check("HS8  asking for 0 values gives an empty array", tooMany.getSize() == 0);

    for (int m = 0; m < HASH_METHOD_COUNT; m++) {
        HashTable h(m, 101);
        bool allIn = true;
        for (int i = 0; i < 90; i++) {
            Student s = makeStudent(ids[i], "Rnd", (float)(ids[i] % 40) / 10.0f);
            if (h.insert(s) != HASH_INSERTED) allIn = false;
        }
        bool allFound = true;
        for (int i = 0; i < 90; i++) {
            Student got;
            if (!h.search(ids[i], &got) || got.id != ids[i] || got.cgpa != (float)(ids[i] % 40) / 10.0f) allFound = false;
        }
        bool noneMissing = true;
        for (int i = 90; i < 290; i++) if (h.search(ids[i])) noneMissing = false;
        check(string(hashMethodName(m)) + ": 90 random IDs in 101 slots are all stored and found with the right data", allIn && allFound && h.getSize() == 90);
        check(string(hashMethodName(m)) + ": 200 other IDs are all correctly not found", noneMissing);
        bool removedAll = true;
        for (int i = 0; i < 90; i++) if (!h.remove(ids[i])) removedAll = false;
        check(string(hashMethodName(m)) + ": removing all 90 empties the table", removedAll && h.isEmpty());
    }
}

// ---------------------------------------------------------------------------
// The experiment
// ---------------------------------------------------------------------------
static void testHashExperiment() {
    section("Hash experiment (the Section 8 comparison)");

    // Run several different random key sets: the same ordering must show up every time.
    bool lowLoadOk = true, highLoadOk = true, missOrderOk = true, foundOrderOk = true, overflowOk = true, overflowMissOk = true;
    bool equalCostOk = true, collisionOrderOk = true;
    unsigned int seeds[] = {1u, 7u, 99u, 12345u, 777777u};
    for (int s = 0; s < 5; s++) {
        Random rng(seeds[s]);
        DynamicArray<int> all, keys50, keys91, keys110, miss;
        generateUniqueIds(all, 110 + 200, 10000, 99999, rng);
        for (int i = 0; i < all.getSize(); i++) {
            if (i < 50) keys50.push(all[i]);
            if (i < 91) keys91.push(all[i]);
            if (i < 110) keys110.push(all[i]);
            if (i >= 110) miss.push(all[i]);
        }

        for (int m = 0; m < HASH_METHOD_COUNT; m++) {
            HashExperiment e = runHashExperiment(m, 101, keys50, miss);
            if (e.inserted != 50 || e.failed != 0 || e.capacity != 101 || e.keys != 50) lowLoadOk = false;
            if (e.loadFactor < 0.49 || e.loadFactor > 0.50) lowLoadOk = false;
        }

        HashExperiment ch = runHashExperiment(HASH_CHAINING, 101, keys91, miss);
        HashExperiment lp = runHashExperiment(HASH_LINEAR_PROBING, 101, keys91, miss);
        HashExperiment dh = runHashExperiment(HASH_DOUBLE_HASHING, 101, keys91, miss);
        if (ch.inserted != 91 || lp.inserted != 91 || dh.inserted != 91) highLoadOk = false;
        if (!(lp.avgMissProbes > dh.avgMissProbes && dh.avgMissProbes > ch.avgMissProbes * 3)) missOrderOk = false;
        if (!(lp.avgFoundProbes > dh.avgFoundProbes && dh.avgFoundProbes > ch.avgFoundProbes)) foundOrderOk = false;
        if (!(ch.avgInsertProbes < dh.avgInsertProbes && dh.avgInsertProbes < lp.avgInsertProbes)) foundOrderOk = false;
        // For open addressing without deletions, finding a key costs exactly what inserting it cost.
        if (lp.avgInsertProbes != lp.avgFoundProbes || dh.avgInsertProbes != dh.avgFoundProbes) equalCostOk = false;
        // A home slot is occupied whenever its bucket would be non-empty, so chaining never has more collisions.
        if (ch.collisions > lp.collisions || ch.collisions > dh.collisions) collisionOrderOk = false;

        HashExperiment och = runHashExperiment(HASH_CHAINING, 101, keys110, miss);
        HashExperiment olp = runHashExperiment(HASH_LINEAR_PROBING, 101, keys110, miss);
        HashExperiment odh = runHashExperiment(HASH_DOUBLE_HASHING, 101, keys110, miss);
        if (och.inserted != 110 || och.failed != 0) overflowOk = false;
        if (olp.inserted != 101 || olp.failed != 9 || odh.inserted != 101 || odh.failed != 9) overflowOk = false;
        if (olp.avgMissProbes != 101.0 || odh.avgMissProbes != 101.0) overflowMissOk = false;   // no empty slot: every miss scans all 101
    }
    check("E1  at about 50% load every technique stores every key (5 different random key sets)", lowLoadOk);
    check("E2  at about 90% load every technique still stores every key", highLoadOk);
    check("E3  at 90% load, not-found searches: linear probing > double hashing > 3 x chaining (every key set)", missOrderOk);
    check("E4  at 90% load, found searches and insertions cost: chaining < double hashing < linear probing", foundOrderOk);
    check("E5  for open addressing without deletions, average insert probes equal average found probes", equalCostOk);
    check("E5b chaining never has more collisions than linear probing or double hashing", collisionOrderOk);
    check("E6  overflow (110 keys, 101 slots): chaining stores all 110; both open-addressing methods store 101 and refuse 9", overflowOk);
    check("E7  overflow: with no empty slot left, every not-found search in open addressing scans all 101 slots", overflowMissOk);

    Random rng(5u);
    DynamicArray<int> all, keys, miss;
    generateUniqueIds(all, 90 + 50, 10000, 99999, rng);
    for (int i = 0; i < all.getSize(); i++) {
        if (i < 90) keys.push(all[i]);
        else miss.push(all[i]);
    }
    HashExperiment small = runHashExperiment(HASH_DOUBLE_HASHING, 100, keys, miss);
    check("E8  the experiment reports the capacity actually used (100 requested, 101 used for double hashing)", small.capacity == 101);
    HashExperiment ch = runHashExperiment(HASH_CHAINING, 101, keys, miss);
    check("E9  chaining reports its longest chain, and 0 collisions is impossible with 90 keys in 101 slots",
          ch.longestChain >= 2 && ch.collisions > 0);
    DynamicArray<int> noKeys, noMiss;
    HashExperiment none = runHashExperiment(HASH_LINEAR_PROBING, 101, noKeys, noMiss);
    check("E10 an experiment with no keys gives zeros", none.inserted == 0 && none.collisions == 0 && none.avgInsertProbes == 0.0 &&
                                                       none.avgFoundProbes == 0.0 && none.avgMissProbes == 0.0 && none.loadFactor == 0.0);

    string report = capture([&]() { runHashComparison(); });
    check("E11 runHashComparison prints all five scenarios",
          contains(report, "table size 101, about 50% full") && contains(report, "table size 101, about 90% full") &&
          contains(report, "table size 211, about 50% full") && contains(report, "table size 211, about 90% full") &&
          contains(report, "OVERFLOW"));
    check("E12 runHashComparison prints every technique and the column headings",
          contains(report, "Chaining") && contains(report, "Linear probing") && contains(report, "Double hashing") &&
          contains(report, "Collisions") && contains(report, "Not-found avg") && contains(report, "Longest chain"));
    check("E13 hashMethodName rejects an unknown number", string(hashMethodName(9)) == "Unknown");
}


static void testNewDataHashing() {
    cout << "\n=== Hashing and searching the new 65-student data (values worked out independently) ===" << endl;
    StudentRecords r;
    r.loadSampleData();
    HashTable table(HASH_CHAINING, 101);
    int stored = buildHashTable(table, r);
    check("H1  all 65 IDs are stored in a 101-slot chaining table", stored == 65 && table.getSize() == 65);
    check("H2  inserting the 65 IDs in list order causes 20 collisions", table.getStats().collisions == 20);
    check("H3  the longest chain holds 3 IDs", table.longestChain() == 3);
    DynamicArray<Student> arr;
    r.toArray(arr);
    bool allFound = true;
    for (int i = 0; i < arr.getSize(); i++) { Student s; if (!table.search(arr[i].id, &s) || s.id != arr[i].id) allFound = false; }
    check("H4  every ID is found in the table", allFound);
    check("H5  an ID that is not stored is not found", !table.search(1, nullptr));

    DynamicArray<Student> sorted;
    sortRecords(r, SORT_BY_ID, MERGE_SORT, sorted);
    bool binOk = true;
    long long worst = 0;
    for (int i = 0; i < sorted.getSize(); i++) {
        SearchStats st;
        if (binarySearchIterative(sorted, sorted[i].id, st) != i) binOk = false;
        if (st.comparisons > worst) worst = st.comparisons;
    }
    check("H6  binary search finds all 65 IDs, never needing more than 7 comparisons (log2(66) rounded up)", binOk && worst <= 7);
    SearchStats ls;
    linearSearchArray(arr, -1, ls);
    check("H7  linear search for a missing ID looks at all 65 records", ls.comparisons == 65);
}

int main() {
    dsVerbose = false;   // some tests trigger errors on purpose; keep the output clean

    cout << "Testing search.h and hash_table.h" << endl;
    testLinearSearch();
    testBinarySearch();
    testSearchComparison();
    testHashSetup();

    section("Hash table: behaviour common to all three techniques");
    for (int m = 0; m < HASH_METHOD_COUNT; m++) testHashCommon(m);

    testHashCollisions();
    testHashFull();
    testHashStatsAndData();
    testHashExperiment();
    testNewDataHashing();

    cout << "\n-----------------------------------" << endl;
    cout << "Passed: " << passed << "   Failed: " << failed << endl;
    cout << (failed == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED") << endl;
    return failed == 0 ? 0 : 1;
}
