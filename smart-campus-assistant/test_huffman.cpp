// =============================================================================
// test_huffman.cpp : Test table for huffman.h (min-heap, Huffman coder, bit packing, report)
//
// Build and run:
//   g++ -std=c++17 -Wall -Wextra -o test_huffman test_huffman.cpp && ./test_huffman
//
// Each line prints PASS or FAIL; the exit code is 0 only if everything passed.
// Besides hand-worked examples, the tests check the coder against independent facts about
// optimal prefix codes: the total size equals what a simple second implementation gets, no code
// starts another code, the code lengths fill the code space exactly (Kraft equality), and the
// average code length lies within one bit of the entropy.
// (Test code may use <cmath>, <sstream> and <string>; the project modules do not.)
// =============================================================================
#include "huffman.h"
#include "utils.h"
#include <cmath>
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

static bool contains(const string& text, const string& part) {
    return text.find(part) != string::npos;
}

static string bitsToString(const DynamicArray<char>& bits) {
    string s;
    for (int i = 0; i < bits.getSize(); i++) s += bits[i];
    return s;
}

static DynamicArray<char> bitsFrom(const string& s) {
    DynamicArray<char> bits;
    for (size_t i = 0; i < s.size(); i++) bits.push(s[i]);
    return bits;
}

static bool sameText(const DynamicArray<char>& decoded, const string& original) {
    if ((size_t)decoded.getSize() != original.size()) return false;
    for (int i = 0; i < decoded.getSize(); i++) if (decoded[i] != original[i]) return false;
    return true;
}

static int cmpInt(const int& a, const int& b) { return (a < b) ? -1 : (a > b ? 1 : 0); }

// A second, deliberately simple way to get the optimal size: repeatedly merge the two smallest
// weights; the total of all merged weights is the number of bits. (One symbol: 1 bit each.)
static long long simpleOptimalBits(const long long* freqs, int k) {
    if (k == 1) return freqs[0];
    long long* w = new long long[k];
    for (int i = 0; i < k; i++) w[i] = freqs[i];
    int count = k;
    long long total = 0;
    while (count > 1) {
        int a = 0;
        for (int i = 1; i < count; i++) if (w[i] < w[a]) a = i;
        long long first = w[a];
        w[a] = w[count - 1];
        count--;
        int b = 0;
        for (int i = 1; i < count; i++) if (w[i] < w[b]) b = i;
        long long second = w[b];
        w[b] = first + second;
        total += first + second;
    }
    delete[] w;
    return total;
}

// Checks every fact an optimal prefix code must satisfy. Returns "" if all hold, else a reason.
static string codeProblems(const HuffmanCoder& coder, const string& text) {
    long long freqs[256];
    int symbols[256];
    int k = 0;
    for (int c = 0; c < 256; c++) {
        if (coder.getFrequency((unsigned char)c) > 0) {
            freqs[k] = coder.getFrequency((unsigned char)c);
            symbols[k] = c;
            k++;
        }
    }
    long long counted[256] = {0};
    for (size_t i = 0; i < text.size(); i++) counted[(unsigned char)text[i]]++;
    for (int c = 0; c < 256; c++) if (counted[c] != coder.getFrequency((unsigned char)c)) return "frequency table is wrong";
    if (k != coder.getDistinctSymbols()) return "distinct count is wrong";
    if (coder.getTotalSymbols() != (long long)text.size()) return "total is wrong";

    if (coder.getCompressedBits() != simpleOptimalBits(freqs, k)) return "not the optimal size";

    for (int i = 0; i < k; i++) {
        const char* bits = coder.getCodeBits((unsigned char)symbols[i]);
        int len = coder.getCodeLength((unsigned char)symbols[i]);
        if (len < 1 || (int)string(bits).size() != len) return "code length does not match the code";
        for (int p = 0; p < len; p++) if (bits[p] != '0' && bits[p] != '1') return "code has a character that is not 0 or 1";
    }
    // no code starts another
    for (int i = 0; i < k; i++) {
        for (int j = 0; j < k; j++) {
            if (i == j) continue;
            string a = coder.getCodeBits((unsigned char)symbols[i]);
            string b = coder.getCodeBits((unsigned char)symbols[j]);
            if (a.size() <= b.size() && b.compare(0, a.size(), a) == 0) return "one code starts another";
        }
    }
    // equal frequencies or more frequent never get a longer code
    for (int i = 0; i < k; i++)
        for (int j = 0; j < k; j++)
            if (freqs[i] > freqs[j] && coder.getCodeLength((unsigned char)symbols[i]) > coder.getCodeLength((unsigned char)symbols[j]))
                return "a rarer character has a shorter code";
    if (k >= 2) {
        int maxLen = coder.getMaxCodeLength();
        if (maxLen < 63) {
            long long sum = 0;
            for (int i = 0; i < k; i++) sum += 1LL << (maxLen - coder.getCodeLength((unsigned char)symbols[i]));
            if (sum != (1LL << maxLen)) return "code lengths do not fill the code space exactly";
        }
        if (coder.getNodeCount() != 2 * k - 1) return "node count is not 2k - 1";
        // average length within one bit of the entropy
        double entropy = 0.0;
        for (int i = 0; i < k; i++) {
            double p = (double)freqs[i] / (double)text.size();
            entropy -= p * log2(p);
        }
        double avg = (double)coder.getCompressedBits() / (double)text.size();
        if (avg < entropy - 1e-9 || avg >= entropy + 1.0) return "average length is outside entropy .. entropy + 1";
    }
    return "";
}

// ---------------------------------------------------------------------------
struct Job {
    int priority;
    int id;
    Job() : priority(0), id(0) {}
};
static int cmpJob(const Job& a, const Job& b) { return (a.priority < b.priority) ? -1 : (a.priority > b.priority ? 1 : 0); }

static void testMinHeap() {
    section("MinHeap");
    MinHeap<int> h(cmpInt);

    check("H1  a new heap is empty", h.isEmpty() && h.getSize() == 0 && h.isValidHeap());
    h.extractMin();
    check("H2  extractMin on an empty heap sets the error flag and returns 0", h.hadError() && h.extractMin() == 0);
    h.peekMin();
    check("H3  peekMin on an empty heap sets the error flag", h.hadError());

    h.insert(42);
    check("H4  insert one item: size 1, it is the minimum", h.getSize() == 1 && h.peekMin() == 42 && !h.hadError() && h.isValidHeap());
    check("H5  extractMin returns it and empties the heap", h.extractMin() == 42 && h.isEmpty());

    int values[] = {5, 3, 8, 1, 9, 2, 7};
    for (int i = 0; i < 7; i++) {
        h.insert(values[i]);
        if (!h.isValidHeap()) break;
    }
    check("H6  seven inserts keep the heap property, minimum is 1", h.getSize() == 7 && h.peekMin() == 1 && h.isValidHeap());
    check("H7  peekMin does not remove", h.peekMin() == 1 && h.getSize() == 7);
    bool sorted = true;
    int expected[] = {1, 2, 3, 5, 7, 8, 9};
    for (int i = 0; i < 7; i++) if (h.extractMin() != expected[i] || !h.isValidHeap()) sorted = false;
    check("H8  extracting everything gives 1 2 3 5 7 8 9 and the heap stays valid", sorted && h.isEmpty());

    MinHeap<int> asc(cmpInt), desc(cmpInt), dup(cmpInt);
    for (int i = 0; i < 100; i++) asc.insert(i);
    for (int i = 99; i >= 0; i--) desc.insert(i);
    for (int i = 0; i < 100; i++) dup.insert(i % 5);
    bool ascOk = true, descOk = true, dupOk = true;
    for (int i = 0; i < 100; i++) {
        if (asc.extractMin() != i) ascOk = false;
        if (desc.extractMin() != i) descOk = false;
        if (dup.extractMin() != i / 20) dupOk = false;
    }
    check("H9  ascending and descending input both come out sorted", ascOk && descOk);
    check("H10 duplicates: 100 values from {0..4} come out as twenty 0s, twenty 1s ...", dupOk);

    // random values against a sorted copy
    Random rng(99u);
    MinHeap<int> big(cmpInt);
    DynamicArray<int> reference;
    bool alwaysValid = true;
    for (int i = 0; i < 1000; i++) {
        int v = rng.nextInt(-500, 500);
        big.insert(v);
        reference.push(v);
        if (!big.isValidHeap()) alwaysValid = false;
    }
    SortStats st;
    mergeSort(reference, cmpInt, st);
    bool matches = true;
    for (int i = 0; i < 1000; i++) {
        if (big.extractMin() != reference[i]) matches = false;
        if (!big.isValidHeap()) alwaysValid = false;
    }
    check("H11 1000 random values come out in exactly sorted order", matches && big.isEmpty());
    check("H12 the heap property holds after every one of the 2000 operations", alwaysValid);

    // mixed inserts and extracts against a simple model
    MinHeap<int> mixed(cmpInt);
    DynamicArray<int> model;
    bool modelOk = true;
    for (int step = 0; step < 3000; step++) {
        if (model.isEmpty() || rng.nextInt(0, 2) > 0) {
            int v = rng.nextInt(0, 99);
            mixed.insert(v);
            model.push(v);
        } else {
            int best = 0;
            for (int i = 1; i < model.getSize(); i++) if (model[i] < model[best]) best = i;
            int expectedMin = model[best];
            model.set(best, model[model.getSize() - 1]);
            model.pop();
            if (mixed.extractMin() != expectedMin) modelOk = false;
        }
        if (mixed.getSize() != model.getSize() || !mixed.isValidHeap()) modelOk = false;
    }
    check("H13 3000 random inserts and extracts agree with a simple list model, size and heap property included", modelOk);

    MinHeap<int> counted(cmpInt);
    for (int i = 0; i < 1024; i++) counted.insert(rng.nextInt(0, 100000));
    while (!counted.isEmpty()) counted.extractMin();
    check("H14 1024 inserts + 1024 extracts need far fewer comparisons than n squared (O(log n) each)",
          counted.getComparisons() > 0 && counted.getComparisons() < 40LL * 1024);
    counted.resetComparisons();
    check("H15 resetComparisons clears the counter", counted.getComparisons() == 0);

    MinHeap<int> c(cmpInt);
    c.insert(1);
    c.insert(2);
    c.clear();
    check("H16 clear empties the heap, and it works again afterwards", c.isEmpty() && (c.insert(7), c.peekMin() == 7));

    // a different type with its own comparator
    MinHeap<Job> jobs(cmpJob);
    for (int i = 0; i < 50; i++) {
        Job j;
        j.priority = (i * 37) % 11;
        j.id = i;
        jobs.insert(j);
    }
    bool jobsOk = true;
    int last = -1;
    while (!jobs.isEmpty()) {
        Job j = jobs.extractMin();
        if (j.priority < last) jobsOk = false;
        last = j.priority;
    }
    check("H17 a heap of structs with its own comparator extracts them in priority order", jobsOk);

    // a heap of pointers (this is how the Huffman coder uses it)
    HuffmanNode a(1, 5, 0), b(2, 3, 1), d(3, 3, 2), e(4, 9, 3);
    MinHeap<HuffmanNode*> nodes(compareHuffmanNodes);
    nodes.insert(&a);
    nodes.insert(&b);
    nodes.insert(&d);
    nodes.insert(&e);
    HuffmanNode* first = nodes.extractMin();
    HuffmanNode* second = nodes.extractMin();
    check("H18 a heap of node pointers orders by frequency, and equal frequencies by creation order",
          first == &b && second == &d && nodes.extractMin() == &a && nodes.extractMin() == &e);
    check("H19 compareHuffmanNodes: smaller frequency first, then smaller order, equal nodes compare 0",
          compareHuffmanNodes(&b, &a) < 0 && compareHuffmanNodes(&a, &b) > 0 && compareHuffmanNodes(&b, &d) < 0 && compareHuffmanNodes(&b, &b) == 0);
}

// ---------------------------------------------------------------------------
static void testHandWorkedCodes() {
    section("Huffman coder: examples worked out by hand");

    HuffmanCoder c;
    check("HC1  a coder that has built nothing has no tree", !c.hasTree() && c.getDistinctSymbols() == 0 && c.getTotalSymbols() == 0 && c.getNodeCount() == 0);
    check("HC2  build(\"aaaabbc\") succeeds", c.build("aaaabbc") && c.hasTree());
    check("HC3  frequencies a = 4, b = 2, c = 1; 3 distinct characters, 7 in total, 5 nodes",
          c.getFrequency('a') == 4 && c.getFrequency('b') == 2 && c.getFrequency('c') == 1 && c.getFrequency('z') == 0 &&
          c.getDistinctSymbols() == 3 && c.getTotalSymbols() == 7 && c.getNodeCount() == 5);
    check("HC4  codes: a = 1, b = 01, c = 00",
          string(c.getCodeBits('a')) == "1" && string(c.getCodeBits('b')) == "01" && string(c.getCodeBits('c')) == "00");
    check("HC5  code lengths 1, 2, 2; a character that does not occur has length 0",
          c.getCodeLength('a') == 1 && c.getCodeLength('b') == 2 && c.getCodeLength('c') == 2 && c.getCodeLength('z') == 0 && c.getMaxCodeLength() == 2);
    check("HC6  original 56 bits, compressed 4x1 + 2x2 + 1x2 = 10 bits", c.getOriginalBits() == 56 && c.getCompressedBits() == 10);
    DynamicArray<char> bits, text;
    check("HC7  encoding 'aaaabbc' gives 1111010100", c.encode("aaaabbc", bits) && bitsToString(bits) == "1111010100");
    check("HC8  decoding it gives the text back", c.decode(bits, text) && sameText(text, "aaaabbc"));
    check("HC9  the same codes encode a different text made of the same characters: 'cab' -> 00 1 01",
          c.encode("cab", bits) && bitsToString(bits) == "00101");

    check("HC10 displayTree prints the tree sideways with frequencies",
          capture([&]() { c.displayTree(); }) == "      'a' (4)\n(7)\n            'b' (2)\n      (3)\n            'c' (1)\n");

    // Fibonacci frequencies make the deepest possible tree
    string fib;
    const int fibCounts[8] = {1, 1, 2, 3, 5, 8, 13, 21};
    for (int i = 0; i < 8; i++) fib += string(fibCounts[i], (char)('a' + i));
    HuffmanCoder f;
    check("HC11 Fibonacci frequencies (1 1 2 3 5 8 13 21): 54 characters, 8 distinct, 15 nodes",
          f.build(fib.c_str()) && f.getTotalSymbols() == 54 && f.getDistinctSymbols() == 8 && f.getNodeCount() == 15);
    check("HC12 the codes: h = 0, g = 10, f = 110, e = 1110, d = 11110, c = 111110, a = 1111110, b = 1111111",
          string(f.getCodeBits('h')) == "0" && string(f.getCodeBits('g')) == "10" && string(f.getCodeBits('f')) == "110" &&
          string(f.getCodeBits('e')) == "1110" && string(f.getCodeBits('d')) == "11110" && string(f.getCodeBits('c')) == "111110" &&
          string(f.getCodeBits('a')) == "1111110" && string(f.getCodeBits('b')) == "1111111");
    check("HC13 the longest code is 7 bits and the total is 21 + 26 + 24 + 20 + 15 + 12 + 7 + 7 = 132 bits (against 432)",
          f.getMaxCodeLength() == 7 && f.getCompressedBits() == 132 && f.getOriginalBits() == 432);
    check("HC14 the Fibonacci coder passes every optimality check", codeProblems(f, fib).empty());

    // exactly two characters
    HuffmanCoder two;
    check("HC15 two characters 'abab': a = 0, b = 1, one bit each, 4 bits in total",
          two.build("abab") && string(two.getCodeBits('a')) == "0" && string(two.getCodeBits('b')) == "1" && two.getCompressedBits() == 4 && two.getNodeCount() == 3);
    check("HC16 two characters round trip: 'abba' -> 0110 -> 'abba'",
          two.encode("abba", bits) && bitsToString(bits) == "0110" && two.decode(bits, text) && sameText(text, "abba"));

    // one character only
    HuffmanCoder one;
    check("HC17 one distinct character 'aaaa': it gets the 1-bit code 0, 4 bits instead of 32",
          one.build("aaaa") && string(one.getCodeBits('a')) == "0" && one.getCodeLength('a') == 1 &&
          one.getCompressedBits() == 4 && one.getOriginalBits() == 32 && one.getNodeCount() == 1 && one.getDistinctSymbols() == 1);
    check("HC18 one distinct character: encode gives 0000 and decode gives 'aaaa' back",
          one.encode("aaaa", bits) && bitsToString(bits) == "0000" && one.decode(bits, text) && sameText(text, "aaaa"));
    check("HC19 one distinct character: displayTree shows just the leaf", capture([&]() { one.displayTree(); }) == "'a' (4)\n");
    check("HC20 a text of a single character 'z' works", one.build("z") && one.encode("z", bits) && bitsToString(bits) == "0" && one.decode(bits, text) && sameText(text, "z"));
    check("HC21 one distinct character: a '1' bit in the stream is rejected", !one.decode(bitsFrom("010"), text) && text.getSize() == 0);
}

// ---------------------------------------------------------------------------
static void testErrorsAndEdges() {
    section("Errors and edge cases");
    HuffmanCoder c;
    DynamicArray<char> bits, text;

    check("ER1  build(nullptr) fails and leaves no tree", !c.build(nullptr) && !c.hasTree());
    check("ER2  build(\"\") fails and leaves no tree", !c.build("") && !c.hasTree());
    check("ER3  encode and decode without a tree fail", !c.encode("abc", bits) && bits.getSize() == 0 && !c.decode(bitsFrom("01"), text) && text.getSize() == 0);

    c.build("aaaabbc");
    check("ER4  encode(nullptr) fails", !c.encode(nullptr, bits));
    check("ER5  encoding a character that was not in the original text fails and returns no bits",
          !c.encode("abcd", bits) && bits.getSize() == 0);
    check("ER6  encoding an empty text gives an empty bit stream", c.encode("", bits) && bits.getSize() == 0);
    check("ER7  decoding an empty bit stream gives an empty text", c.decode(bits, text) && text.getSize() == 0);
    check("ER8  a character other than 0 or 1 in the stream is rejected", !c.decode(bitsFrom("1121"), text) && text.getSize() == 0 && !c.decode(bitsFrom("1 1"), text));
    check("ER9  a stream that stops in the middle of a code is rejected: '1100' is a a c, but '110' ends after half of c = 00",
          c.decode(bitsFrom("1100"), text) && sameText(text, "aac") && !c.decode(bitsFrom("110"), text) && text.getSize() == 0);
    check("ER10 a bit stream of only complete codes decodes: 11 00 01 -> 'a' 'a' 'c' 'b'... (1,1,00,01)",
          c.decode(bitsFrom("110001"), text) && sameText(text, "aacb"));

    // rebuilding replaces everything
    c.build("xyzxyzxyz");
    check("ER11 build a second time replaces the tree: old characters are gone, new ones exist",
          c.getFrequency('a') == 0 && c.getCodeLength('a') == 0 && c.getFrequency('x') == 3 && c.getDistinctSymbols() == 3 && c.getTotalSymbols() == 9);
    check("ER12 after a failed build the old tree is gone too", !c.build("") && !c.hasTree() && c.getDistinctSymbols() == 0 && c.getCompressedBits() == 0);

    // determinism
    HuffmanCoder a, b;
    a.build("aabbbc");
    b.build("cbbbaa");
    check("ER13 the same characters in a different order give exactly the same codes",
          string(a.getCodeBits('a')) == string(b.getCodeBits('a')) && string(a.getCodeBits('b')) == string(b.getCodeBits('b')) &&
          string(a.getCodeBits('c')) == string(b.getCodeBits('c')));
    HuffmanCoder a2;
    a2.build("aabbbc");
    check("ER14 building twice from the same text gives the same codes", string(a.getCodeBits('c')) == string(a2.getCodeBits('c')) &&
                                                                         string(a.getCodeBits('a')) == string(a2.getCodeBits('a')));

    // non-ASCII bytes (UTF-8 letters are several bytes, some above 127)
    string utf8 = "caf\xC3\xA9 na\xC3\xAF" "ve r\xC3\xA9sum\xC3\xA9";
    HuffmanCoder u;
    u.build(utf8.c_str());
    check("ER15 bytes above 127 are counted as separate characters and round-trip exactly",
          u.getFrequency(0xC3) == 4 && u.getFrequency(0xA9) == 3 && u.encode(utf8.c_str(), bits) && u.decode(bits, text) && sameText(text, utf8) &&
          codeProblems(u, utf8).empty());

    // the highest and lowest possible bytes, one of each: a 255-leaf tree
    string everyByte;
    for (int ch = 1; ch <= 255; ch++) everyByte += (char)ch;
    HuffmanCoder all;
    check("ER16 all 255 byte values once each: 255 distinct, 509 nodes", all.build(everyByte.c_str()) && all.getDistinctSymbols() == 255 && all.getNodeCount() == 509);
    int shortest = 99, longest = 0;
    for (int ch = 1; ch <= 255; ch++) {
        int len = all.getCodeLength((unsigned char)ch);
        if (len < shortest) shortest = len;
        if (len > longest) longest = len;
    }
    check("ER17 all 255 bytes: codes are 7 or 8 bits, total 7 + 254 x 8 = 2039 bits",
          shortest == 7 && longest == 8 && all.getCompressedBits() == 2039 && codeProblems(all, everyByte).empty());
    check("ER18 all 255 bytes round-trip", all.encode(everyByte.c_str(), bits) && all.decode(bits, text) && sameText(text, everyByte));

    // newline and tab characters
    string spaced = "a b\tc\nd\r\ne  f";
    HuffmanCoder s;
    s.build(spaced.c_str());
    string table = capture([&]() { s.displayCodeTable(); });
    check("ER19 whitespace shows as space, \\n, \\t and \\r in the code table",
          contains(table, "space") && contains(table, "\\n") && contains(table, "\\t") && contains(table, "\\r") && codeProblems(s, spaced).empty());
}

// ---------------------------------------------------------------------------
static void testRandomTexts() {
    section("Random texts checked against independent facts");
    Random rng(2718281u);
    int trials = 200;
    bool lossless = true, optimal = true, packedOk = true, bitsOnly = true;
    string firstProblem;
    for (int t = 0; t < trials; t++) {
        int alphabet = rng.nextInt(1, 40);
        int length = rng.nextInt(1, 600);
        string text;
        for (int i = 0; i < length; i++) {
            // skewed: the smaller of two random draws, so some characters are much more common
            int x = rng.nextInt(0, alphabet - 1), y = rng.nextInt(0, alphabet - 1);
            int pick = (t % 4 == 0) ? rng.nextInt(0, alphabet - 1) : (x < y ? x : y);
            text += (char)(33 + pick);
        }
        HuffmanCoder coder;
        coder.build(text.c_str());
        string problem = codeProblems(coder, text);
        if (!problem.empty()) {
            optimal = false;
            if (firstProblem.empty()) firstProblem = problem;
        }
        DynamicArray<char> bits, decoded, again;
        DynamicArray<unsigned char> bytes;
        coder.encode(text.c_str(), bits);
        for (int i = 0; i < bits.getSize(); i++) if (bits[i] != '0' && bits[i] != '1') bitsOnly = false;
        if (bits.getSize() != coder.getCompressedBits()) lossless = false;
        if (!coder.decode(bits, decoded) || !sameText(decoded, text)) lossless = false;
        packBits(bits, bytes);
        if (bytes.getSize() != (bits.getSize() + 7) / 8) packedOk = false;
        if (!unpackBits(bytes, bits.getSize(), again) || bitsToString(again) != bitsToString(bits)) packedOk = false;
        CompressionResult r = compressAndVerify(text.c_str());
        if (!r.ok || !r.lossless || r.compressedBits != coder.getCompressedBits() || r.packedBytes != bytes.getSize()) lossless = false;
    }
    check("RT1  200 random texts: encode then decode gives the original every time", lossless);
    check("RT2  200 random texts: the encoded stream contains only '0' and '1'", bitsOnly);
    check("RT3  200 random texts: size equals a second simple implementation, no code starts another, Kraft equality, "
          "rarer characters never get shorter codes, average length within one bit of the entropy" +
              (firstProblem.empty() ? string("") : " [first problem: " + firstProblem + "]"),
          optimal);
    check("RT4  200 random texts: packing into bytes and unpacking gives the same bits, in ceil(bits / 8) bytes", packedOk);

    // a long text
    string big;
    for (int i = 0; i < 100000; i++) big += (char)('a' + (i * 7 + (i / 13)) % 26);
    HuffmanCoder coder;
    coder.build(big.c_str());
    DynamicArray<char> bits, decoded;
    coder.encode(big.c_str(), bits);
    check("RT5  a text of 100000 characters round-trips and passes the optimality checks",
          coder.decode(bits, decoded) && sameText(decoded, big) && codeProblems(coder, big).empty());

    // skewed text compresses a lot, uniform text does not
    string skewed(10000, 'a');
    for (int i = 0; i < 100; i++) skewed[i * 100] = 'b';
    CompressionResult sk = compressAndVerify(skewed.c_str());
    check("RT6  a text that is 99% one letter compresses to about 1 bit per character (saved over 85%)",
          sk.ok && sk.lossless && sk.avgBitsPerChar >= 1.0 && sk.avgBitsPerChar < 1.2 && sk.savedPercent > 85.0);
    string uniform;
    for (int i = 0; i < 256 * 4; i++) uniform += (char)(1 + i % 255);
    CompressionResult un = compressAndVerify(uniform.c_str());
    check("RT7  255 equally common bytes cannot be compressed much: about 8 bits per character (saved under 2%)",
          un.ok && un.lossless && un.avgBitsPerChar > 7.9 && un.avgBitsPerChar <= 8.0 && un.savedPercent < 2.0);
}

// ---------------------------------------------------------------------------
static void testPacking() {
    section("Bit packing");
    DynamicArray<unsigned char> bytes;
    DynamicArray<char> bits;

    packBits(bitsFrom(""), bytes);
    check("PK1  no bits give no bytes", bytes.getSize() == 0);
    packBits(bitsFrom("10000001"), bytes);
    check("PK2  '10000001' is the single byte 0x81", bytes.getSize() == 1 && bytes[0] == 0x81);
    packBits(bitsFrom("1"), bytes);
    check("PK3  '1' is the byte 0x80 (the first bit goes in the highest position)", bytes.getSize() == 1 && bytes[0] == 0x80);
    packBits(bitsFrom("0"), bytes);
    check("PK4  '0' is the byte 0x00", bytes.getSize() == 1 && bytes[0] == 0x00);
    packBits(bitsFrom("111111111"), bytes);
    check("PK5  nine 1-bits are the two bytes 0xFF 0x80", bytes.getSize() == 2 && bytes[0] == 0xFF && bytes[1] == 0x80);
    packBits(bitsFrom("0101010110101010"), bytes);
    check("PK6  sixteen bits are exactly two bytes: 0x55 0xAA", bytes.getSize() == 2 && bytes[0] == 0x55 && bytes[1] == 0xAA);
    packBits(bitsFrom("00000001"), bytes);
    check("PK7  '00000001' is 0x01", bytes.getSize() == 1 && bytes[0] == 0x01);

    packBits(bitsFrom("10000001"), bytes);
    check("PK8  unpack 8 bits gives '10000001' back", unpackBits(bytes, 8, bits) && bitsToString(bits) == "10000001");
    check("PK9  unpack fewer bits gives just the first ones ('1000')", unpackBits(bytes, 4, bits) && bitsToString(bits) == "1000");
    check("PK10 unpack 0 bits gives an empty stream", unpackBits(bytes, 0, bits) && bits.getSize() == 0);
    check("PK11 asking for more bits than the bytes hold is refused", !unpackBits(bytes, 9, bits) && bits.getSize() == 0);
    check("PK12 a negative bit count is refused", !unpackBits(bytes, -1, bits));
    DynamicArray<unsigned char> none;
    check("PK13 no bytes and 0 bits is fine; no bytes and 1 bit is refused", unpackBits(none, 0, bits) && !unpackBits(none, 1, bits));

    Random rng(31337u);
    bool roundTrips = true;
    for (int t = 0; t < 300; t++) {
        int n = rng.nextInt(0, 70);
        string s;
        for (int i = 0; i < n; i++) s += (rng.nextInt(0, 1) == 0) ? '0' : '1';
        DynamicArray<char> original = bitsFrom(s), back;
        DynamicArray<unsigned char> packed;
        packBits(original, packed);
        if (packed.getSize() != (n + 7) / 8) roundTrips = false;
        if (!unpackBits(packed, n, back) || bitsToString(back) != s) roundTrips = false;
    }
    check("PK14 300 random bit strings of length 0..70 pack and unpack exactly, in ceil(n / 8) bytes", roundTrips);
}

// ---------------------------------------------------------------------------
static void testNoticeAndReport() {
    section("The notice and the compression report");

    const char* notice = sampleNotice();
    int len = textLength(notice);
    check("NR1  the sample notice is at least 500 characters long (the assignment's minimum)", len >= 500 && len >= MIN_NOTICE_LENGTH);
    check("NR2  textLength of null and empty text is 0", textLength(nullptr) == 0 && textLength("") == 0 && textLength("abc") == 3);

    CompressionResult r = compressAndVerify(notice);
    check("NR3  the sample notice compresses losslessly (direct decode and after packing into bytes)", r.ok && r.lossless && r.textLength == len);
    check("NR4  original size is 8 bits per character", r.originalBits == 8LL * len);
    check("NR5  compressed size is smaller, with a ratio between 0.4 and 0.7 (ordinary English text needs about 4 to 5 bits per character)",
          r.compressedBits < r.originalBits && r.ratio > 0.4 && r.ratio < 0.7 && r.avgBitsPerChar > 3.2 && r.avgBitsPerChar < 5.6);
    check("NR6  ratio, saved percentage and bytes agree with each other",
          fabs(r.ratio - (double)r.compressedBits / (double)r.originalBits) < 1e-12 &&
          fabs(r.savedPercent - 100.0 * (1.0 - r.ratio)) < 1e-9 && r.packedBytes == (int)((r.compressedBits + 7) / 8));
    check("NR7  the sample notice has between 25 and 60 different characters", r.distinctSymbols >= 25 && r.distinctSymbols <= 60);
    HuffmanCoder coder;
    coder.build(notice);
    check("NR8  the sample notice passes every optimality check", codeProblems(coder, string(notice)).empty());

    check("NR9  compressAndVerify of null or empty text reports not ok", !compressAndVerify(nullptr).ok && !compressAndVerify("").ok);
    CompressionResult one = compressAndVerify("aaaa");
    check("NR10 compressAndVerify on 'aaaa': 32 -> 4 bits, ratio 0.125, 87.5% saved, 1 byte, lossless",
          one.ok && one.originalBits == 32 && one.compressedBits == 4 && one.ratio == 0.125 && one.savedPercent == 87.5 && one.packedBytes == 1 && one.lossless);

    string report;
    bool result = false;
    report = capture([&]() { result = runCompressionReport(notice); });
    check("NR11 the report prints and returns true for the sample notice", result && contains(report, "HUFFMAN COMPRESSION REPORT"));
    check("NR12 the report shows the number of characters and the original size",
          contains(report, "Characters in the notice:      " + to_string(len)) &&
          contains(report, "Original size (8 bits each):   " + to_string(8LL * len) + " bits"));
    check("NR13 the report shows the compressed size in bits and bytes",
          contains(report, "Compressed size:               " + to_string(r.compressedBits) + " bits (" + to_string(r.packedBytes) + " bytes when packed)"));
    check("NR14 the report shows ratio, space saved and the lossless confirmation",
          contains(report, "Compression ratio:") && contains(report, "Space saved:") && contains(report, "yes (lossless)") &&
          !contains(report, "NO") && contains(report, "First 64 bits"));
    check("NR15 the report lists 64 bits of compressed data made only of 0 and 1", [&]() {
        size_t pos = report.find("First 64 bits of the compressed data: ");
        if (pos == string::npos) return false;
        pos += string("First 64 bits of the compressed data: ").size();
        for (int i = 0; i < 64; i++) if (report[pos + i] != '0' && report[pos + i] != '1') return false;
        return report.compare(pos + 64, 3, "...") == 0;
    }());

    bool shortResult = true;
    string shortReport = capture([&]() { shortResult = runCompressionReport("Too short."); });
    check("NR16 a notice under 500 characters is refused with a message that shows its length",
          !shortResult && contains(shortReport, "at least 500 characters (it has 10)") && !contains(shortReport, "HUFFMAN COMPRESSION REPORT"));
    bool allowed = false;
    string smallReport = capture([&]() { allowed = runCompressionReport("Too short but allowed.", false); });
    check("NR17 with the minimum switched off, a short text is compressed and reported", allowed && contains(smallReport, "HUFFMAN COMPRESSION REPORT"));
    bool emptyResult = true;
    string emptyReport = capture([&]() { emptyResult = runCompressionReport("", false); });
    check("NR18 an empty text gives 'There is no text to compress.'", !emptyResult && contains(emptyReport, "There is no text to compress."));
    bool nullResult = true;
    string nullReport = capture([&]() { nullResult = runCompressionReport(nullptr); });
    check("NR19 a null text is refused", !nullResult && contains(nullReport, "at least 500 characters (it has 0)"));
    string exactly500(500, 'q');
    bool exactResult = false;
    capture([&]() { exactResult = runCompressionReport(exactly500.c_str()); });
    string just499(499, 'q');
    bool shortByOne = true;
    capture([&]() { shortByOne = runCompressionReport(just499.c_str()); });
    check("NR20 exactly 500 characters is accepted, 499 is refused", exactResult && !shortByOne);

    // The code table
    string table = capture([&]() { coder.displayCodeTable(); });
    check("NR21 the code table has headings, the totals line and shows space and \\n",
          contains(table, "Character") && contains(table, "Frequency") && contains(table, "Code") && contains(table, "Length") &&
          contains(table, "Distinct characters: " + to_string(r.distinctSymbols) + ", total characters: " + to_string(len)) &&
          contains(table, "space") && contains(table, "\\n"));
    // first data row is the most frequent character
    long long bestFreq = 0;
    int best = 0;
    for (int c = 0; c < 256; c++) if (coder.getFrequency((unsigned char)c) > bestFreq) { bestFreq = coder.getFrequency((unsigned char)c); best = c; }
    char name[8];
    describeSymbol(best, name);
    size_t afterDashes = table.find("------\n");
    size_t firstRow = (afterDashes == string::npos) ? string::npos : afterDashes + 7;
    check("NR22 the first row of the code table is the most frequent character",
          firstRow != string::npos && table.compare(firstRow, string(name).size(), name) == 0 &&
          contains(table, to_string(bestFreq)));
    HuffmanCoder empty;
    check("NR23 the code table and tree of a coder with no tree say so",
          contains(capture([&]() { empty.displayCodeTable(); }), "Distinct characters: 0, total characters: 0") &&
          contains(capture([&]() { empty.displayTree(); }), "(no tree built)"));
    check("NR24 the printed tree has the root frequency (the total) on an unindented line",
          contains(capture([&]() { coder.displayTree(); }), "\n(" + to_string(len) + ")\n"));

    // describeSymbol
    char buf[8];
    describeSymbol(' ', buf);
    bool d1 = string(buf) == "space";
    describeSymbol('\n', buf);
    bool d2 = string(buf) == "\\n";
    describeSymbol('A', buf);
    bool d3 = string(buf) == "A";
    describeSymbol(0xC3, buf);
    bool d4 = string(buf) == "0xC3";
    describeSymbol(1, buf);
    bool d5 = string(buf) == "0x01";
    describeSymbol('~', buf);
    bool d6 = string(buf) == "~";
    describeSymbol(127, buf);
    bool d7 = string(buf) == "0x7F";
    check("NR25 describeSymbol: space, \\n, a letter, 0xC3, 0x01, ~ and 0x7F", d1 && d2 && d3 && d4 && d5 && d6 && d7);

    // The comparison of rows in the table sort
    CodeRow x, y;
    x.symbol = 'a'; x.freq = 5;
    y.symbol = 'b'; y.freq = 5;
    CodeRow z;
    z.symbol = 'c'; z.freq = 9;
    check("NR26 table rows: higher frequency first, equal frequencies in character order",
          compareCodeRows(z, x) < 0 && compareCodeRows(x, z) > 0 && compareCodeRows(x, y) < 0 && compareCodeRows(y, x) > 0 && compareCodeRows(x, x) == 0);
}

int main() {
    dsVerbose = false;   // some tests trigger errors on purpose; keep the output clean

    cout << "Testing huffman.h" << endl;
    testMinHeap();
    testHandWorkedCodes();
    testErrorsAndEdges();
    testRandomTexts();
    testPacking();
    testNoticeAndReport();

    cout << "\n-----------------------------------" << endl;
    cout << "Passed: " << passed << "   Failed: " << failed << endl;
    cout << (failed == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED") << endl;
    return failed == 0 ? 0 : 1;
}
