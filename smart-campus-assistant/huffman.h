// =============================================================================
// huffman.h : Notice compression with Huffman coding (Module 6)
//
//   MinHeap<T>       binary min-heap (the priority queue), built on DynamicArray
//   HuffmanCoder     frequency table -> Huffman tree -> code table -> encode / decode
//   packBits / unpackBits   turn the '0'/'1' text into real bytes and back
//   compressAndVerify / runCompressionReport   the numbers asked for in Section 8
//
// How Huffman coding works
//   1. Count how often each character occurs (the frequency table).
//   2. Make one tree node per character, and put them all in a min-heap ordered by frequency.
//   3. Repeatedly take the two rarest nodes, join them under a new node whose frequency is the
//      sum, and put that back. When one node is left, it is the root of the Huffman tree.
//   4. Walk from the root to every leaf: a step to the left adds a 0, a step to the right a 1.
//      Frequent characters end up near the root, so they get SHORT codes.
//   5. No code is the start of another code, so a stream of bits can be decoded unambiguously by
//      walking the tree from the root and starting again after each leaf.
//
// Ties between equal frequencies are broken by creation order (leaves in character order, then
// new nodes in the order they were made), so the same text always gives the same codes.
//
// Sizes: original = 8 bits per character. Compressed = sum over characters of
// (frequency x code length). The table the decoder needs is NOT counted, as the assignment defines it.
//
// MinHeap operation       Result                                            Time
// ----------------------  ------------------------------------------------  --------
// insert(item)            item added                                        O(log n)
// extractMin()            smallest item removed and returned (heap not      O(log n)
//                         empty; otherwise error flag and T())
// peekMin()               smallest item, not removed                        O(1)
// getSize, isEmpty, clear as expected                                       O(1)
//
// HuffmanCoder operation  Result                                            Time
// ----------------------  ------------------------------------------------  --------
// build(text)             tree and codes built; false for null/empty text    O(n + k log k)  (k <= 256 distinct)
// encode(text, bits)      text -> '0'/'1' characters                         O(n)
// decode(bits, text)      '0'/'1' characters -> text; false on a bad bit or  O(bits)
//                         if the stream stops in the middle of a code
//
// Only <iostream> and <iomanip> are used from the standard library.
// =============================================================================
#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <iostream>
#include <iomanip>
#include "custom_ds.h"
#include "sorting.h"

using namespace std;

const int MIN_NOTICE_LENGTH = 500;     // the assignment's minimum notice size, in characters

inline int textLength(const char* text) {
    if (text == nullptr) return 0;
    int n = 0;
    while (text[n] != '\0') n++;
    return n;
}

// ---------------------------------------------------------------------------
// Min-heap (priority queue). The smallest item under `compare` is always at the top.
// ---------------------------------------------------------------------------
template <typename T>
class MinHeap {
private:
    DynamicArray<T> items;
    int (*compare)(const T&, const T&);
    mutable bool error;
    long long comparisons;

    void fail(const char* msg) const {
        error = true;
        dsError(msg);
    }

    bool lessThan(const T& a, const T& b) {
        comparisons++;
        return compare(a, b) < 0;
    }

    void siftUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (lessThan(items[i], items[parent])) {
                items.swap(i, parent);
                i = parent;
            } else {
                break;
            }
        }
    }

    void siftDown(int i) {
        int n = items.getSize();
        while (true) {
            int left = 2 * i + 1;
            int right = left + 1;
            int smallest = i;
            if (left < n && lessThan(items[left], items[smallest])) smallest = left;
            if (right < n && lessThan(items[right], items[smallest])) smallest = right;
            if (smallest == i) break;
            items.swap(i, smallest);
            i = smallest;
        }
    }

public:
    explicit MinHeap(int (*compareFunction)(const T&, const T&)) : compare(compareFunction), error(false), comparisons(0) {}

    bool hadError() const { return error; }

    void insert(const T& item) {
        error = false;
        items.push(item);
        siftUp(items.getSize() - 1);
    }

    T extractMin() {
        error = false;
        if (items.isEmpty()) {
            fail("heap is empty");
            return T();
        }
        T top = items[0];
        T last = items.pop();
        if (!items.isEmpty()) {
            items[0] = last;
            siftDown(0);
        }
        return top;
    }

    T peekMin() const {
        error = false;
        if (items.isEmpty()) {
            fail("heap is empty");
            return T();
        }
        return items[0];
    }

    int getSize() const { return items.getSize(); }
    bool isEmpty() const { return items.isEmpty(); }
    void clear() { items.clear(); error = false; }

    long long getComparisons() const { return comparisons; }
    void resetComparisons() { comparisons = 0; }

    // True if no item is smaller than its parent (used by the tests after every operation).
    bool isValidHeap() const {
        for (int i = 1; i < items.getSize(); i++) {
            int parent = (i - 1) / 2;
            if (compare(items[i], items[parent]) < 0) return false;
        }
        return true;
    }
};

// ---------------------------------------------------------------------------
// Huffman tree
// ---------------------------------------------------------------------------
struct HuffmanNode {
    int symbol;                 // 0..255 for a leaf, -1 for an inner node
    long long freq;
    int order;                  // creation number, breaks ties between equal frequencies
    HuffmanNode* left;
    HuffmanNode* right;

    HuffmanNode(int s, long long f, int o) : symbol(s), freq(f), order(o), left(nullptr), right(nullptr) {}
    bool isLeaf() const { return left == nullptr && right == nullptr; }
};

inline int compareHuffmanNodes(HuffmanNode* const& a, HuffmanNode* const& b) {
    if (a->freq != b->freq) return (a->freq < b->freq) ? -1 : 1;
    if (a->order != b->order) return (a->order < b->order) ? -1 : 1;
    return 0;
}

const int MAX_CODE_LEN = 256;   // with at most 256 different characters a code never exceeds 255 bits

struct HuffmanCode {
    int length;                 // 0 = this character does not occur
    char bits[MAX_CODE_LEN + 2];
    HuffmanCode() : length(0) { bits[0] = '\0'; }
};

// One row of the printed code table
struct CodeRow {
    int symbol;
    long long freq;
    int length;
    CodeRow() : symbol(0), freq(0), length(0) {}
};

// Most frequent first; equal frequencies in character order
inline int compareCodeRows(const CodeRow& a, const CodeRow& b) {
    if (a.freq != b.freq) return (a.freq > b.freq) ? -1 : 1;
    return (a.symbol < b.symbol) ? -1 : (a.symbol > b.symbol ? 1 : 0);
}

// How a character is shown in tables: space, \n, \t, \r, the character itself, or 0xNN
inline void describeSymbol(int symbol, char* out) {
    if (symbol == ' ') { out[0] = 's'; out[1] = 'p'; out[2] = 'a'; out[3] = 'c'; out[4] = 'e'; out[5] = '\0'; return; }
    if (symbol == '\n') { out[0] = '\\'; out[1] = 'n'; out[2] = '\0'; return; }
    if (symbol == '\t') { out[0] = '\\'; out[1] = 't'; out[2] = '\0'; return; }
    if (symbol == '\r') { out[0] = '\\'; out[1] = 'r'; out[2] = '\0'; return; }
    if (symbol > 32 && symbol < 127) { out[0] = (char)symbol; out[1] = '\0'; return; }
    const char* hex = "0123456789ABCDEF";
    out[0] = '0';
    out[1] = 'x';
    out[2] = hex[(symbol >> 4) & 15];
    out[3] = hex[symbol & 15];
    out[4] = '\0';
}

class HuffmanCoder {
private:
    HuffmanNode* root;
    long long freq[256];
    HuffmanCode codes[256];
    int distinct;
    long long total;
    int nodeCount;

    HuffmanCoder(const HuffmanCoder&) = delete;
    HuffmanCoder& operator=(const HuffmanCoder&) = delete;

    static void destroy(HuffmanNode* node) {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    void resetAll() {
        destroy(root);
        root = nullptr;
        for (int i = 0; i < 256; i++) {
            freq[i] = 0;
            codes[i] = HuffmanCode();
        }
        distinct = 0;
        total = 0;
        nodeCount = 0;
    }

    // Walk the tree: left adds '0', right adds '1'; at a leaf, record the path as its code.
    void assignCodes(const HuffmanNode* node, char* path, int depth) {
        if (node->isLeaf()) {
            codes[node->symbol].length = depth;
            for (int i = 0; i < depth; i++) codes[node->symbol].bits[i] = path[i];
            codes[node->symbol].bits[depth] = '\0';
            return;
        }
        path[depth] = '0';
        assignCodes(node->left, path, depth + 1);
        path[depth] = '1';
        assignCodes(node->right, path, depth + 1);
    }

    static void printTree(const HuffmanNode* node, int depth) {
        if (node == nullptr) return;
        printTree(node->right, depth + 1);
        for (int i = 0; i < depth * 6; i++) cout << ' ';
        if (node->isLeaf()) {
            char name[8];
            describeSymbol(node->symbol, name);
            cout << "'" << name << "' (" << node->freq << ")" << endl;
        } else {
            cout << "(" << node->freq << ")" << endl;
        }
        printTree(node->left, depth + 1);
    }

public:
    HuffmanCoder() : root(nullptr), distinct(0), total(0), nodeCount(0) { resetAll(); }
    ~HuffmanCoder() { destroy(root); }

    // Builds the frequency table, the tree and the codes for this text. False if the text is null or empty.
    // A text with only ONE different character gets the 1-bit code "0" for it.
    bool build(const char* text) {
        resetAll();
        if (text == nullptr || text[0] == '\0') return false;
        for (int i = 0; text[i] != '\0'; i++) {
            freq[(unsigned char)text[i]]++;
            total++;
        }

        MinHeap<HuffmanNode*> heap(compareHuffmanNodes);
        int order = 0;
        for (int c = 0; c < 256; c++) {
            if (freq[c] > 0) {
                heap.insert(new HuffmanNode(c, freq[c], order++));
                distinct++;
                nodeCount++;
            }
        }
        while (heap.getSize() > 1) {
            HuffmanNode* a = heap.extractMin();      // the two rarest nodes
            HuffmanNode* b = heap.extractMin();
            HuffmanNode* parent = new HuffmanNode(-1, a->freq + b->freq, order++);
            parent->left = a;
            parent->right = b;
            nodeCount++;
            heap.insert(parent);
        }
        root = heap.extractMin();

        if (root->isLeaf()) {                        // only one different character
            codes[root->symbol].length = 1;
            codes[root->symbol].bits[0] = '0';
            codes[root->symbol].bits[1] = '\0';
        } else {
            char path[MAX_CODE_LEN + 2];
            assignCodes(root, path, 0);
        }
        return true;
    }

    bool hasTree() const { return root != nullptr; }
    int getDistinctSymbols() const { return distinct; }
    long long getTotalSymbols() const { return total; }
    int getNodeCount() const { return nodeCount; }
    long long getFrequency(unsigned char c) const { return freq[c]; }
    int getCodeLength(unsigned char c) const { return codes[c].length; }
    const char* getCodeBits(unsigned char c) const { return codes[c].bits; }
    const HuffmanNode* getRoot() const { return root; }

    int getMaxCodeLength() const {
        int longest = 0;
        for (int c = 0; c < 256; c++) if (codes[c].length > longest) longest = codes[c].length;
        return longest;
    }

    long long getOriginalBits() const { return total * 8; }

    long long getCompressedBits() const {
        long long bits = 0;
        for (int c = 0; c < 256; c++) bits += freq[c] * codes[c].length;
        return bits;
    }

    // Replaces each character by its code, as '0' and '1' characters. False if there is no tree, or the
    // text contains a character that was not in the text the tree was built from (bits is then empty).
    bool encode(const char* text, DynamicArray<char>& bits) const {
        bits.clear();
        if (root == nullptr || text == nullptr) return false;
        for (int i = 0; text[i] != '\0'; i++) {
            const HuffmanCode& code = codes[(unsigned char)text[i]];
            if (code.length == 0) {
                bits.clear();
                return false;
            }
            for (int k = 0; k < code.length; k++) bits.push(code.bits[k]);
        }
        return true;
    }

    // Walks the tree: 0 = left, 1 = right; at a leaf, output that character and start again at the root.
    // False if there is no tree, a character other than '0'/'1' appears, or the stream ends in the
    // middle of a code (text is then empty).
    bool decode(const DynamicArray<char>& bits, DynamicArray<char>& text) const {
        text.clear();
        if (root == nullptr) return false;
        if (root->isLeaf()) {                        // single-character text: every bit is the code "0"
            for (int i = 0; i < bits.getSize(); i++) {
                if (bits[i] != '0') {
                    text.clear();
                    return false;
                }
                text.push((char)root->symbol);
            }
            return true;
        }
        const HuffmanNode* node = root;
        for (int i = 0; i < bits.getSize(); i++) {
            if (bits[i] == '0') node = node->left;
            else if (bits[i] == '1') node = node->right;
            else {
                text.clear();
                return false;
            }
            if (node->isLeaf()) {
                text.push((char)node->symbol);
                node = root;
            }
        }
        if (node != root) {
            text.clear();
            return false;
        }
        return true;
    }

    // Character, frequency, code and code length, most frequent first.
    void displayCodeTable() const {
        cout << left << setw(10) << "Character" << right << setw(10) << "Frequency"
                  << "  " << left << setw(24) << "Code" << right << setw(7) << "Length" << endl;
        cout << "------------------------------------------------------" << endl;
        DynamicArray<CodeRow> rows;
        for (int c = 0; c < 256; c++) {
            if (freq[c] > 0) {
                CodeRow r;
                r.symbol = c;
                r.freq = freq[c];
                r.length = codes[c].length;
                rows.push(r);
            }
        }
        SortStats st;
        mergeSort(rows, compareCodeRows, st);
        for (int i = 0; i < rows.getSize(); i++) {
            char name[8];
            describeSymbol(rows[i].symbol, name);
            cout << left << setw(10) << name << right << setw(10) << rows[i].freq << "  "
                      << left << setw(24) << codes[rows[i].symbol].bits << right << setw(7) << rows[i].length << endl;
        }
        cout << "Distinct characters: " << distinct << ", total characters: " << total << endl;
    }

    // The tree sideways (root at the left edge, right branches above, left branches below).
    void displayTree() const {
        if (root == nullptr) {
            cout << "(no tree built)" << endl;
            return;
        }
        printTree(root, 0);
    }
};

// ---------------------------------------------------------------------------
// Bit packing: 8 bits per byte, first bit in the highest position, the last byte padded with 0s.
// "10000001" -> 0x81, "1" -> 0x80
// ---------------------------------------------------------------------------
inline void packBits(const DynamicArray<char>& bits, DynamicArray<unsigned char>& bytes) {
    bytes.clear();
    unsigned char current = 0;
    int filled = 0;
    for (int i = 0; i < bits.getSize(); i++) {
        current = (unsigned char)(current << 1);
        if (bits[i] == '1') current = (unsigned char)(current | 1);
        filled++;
        if (filled == 8) {
            bytes.push(current);
            current = 0;
            filled = 0;
        }
    }
    if (filled > 0) {
        current = (unsigned char)(current << (8 - filled));
        bytes.push(current);
    }
}

// Turns the first bitCount bits of the bytes back into '0'/'1' characters.
// False if bitCount is negative or more than the bytes can hold.
inline bool unpackBits(const DynamicArray<unsigned char>& bytes, int bitCount, DynamicArray<char>& bits) {
    bits.clear();
    if (bitCount < 0 || bitCount > bytes.getSize() * 8) return false;
    for (int i = 0; i < bitCount; i++) {
        unsigned char b = bytes[i / 8];
        bits.push(((b >> (7 - i % 8)) & 1) ? '1' : '0');
    }
    return true;
}

// ---------------------------------------------------------------------------
// Compress, decompress and check (Section 8, "Compression")
// ---------------------------------------------------------------------------
struct CompressionResult {
    bool ok;                    // false if the text was null or empty
    int textLength;
    int distinctSymbols;
    int maxCodeLength;
    long long originalBits;     // 8 bits per character
    long long compressedBits;
    double ratio;               // compressed / original
    double savedPercent;        // 100 * (1 - ratio)
    double avgBitsPerChar;
    int packedBytes;            // size of the compressed data as real bytes
    bool lossless;              // decoded text equals the original, both directly and after packing into bytes

    CompressionResult() : ok(false), textLength(0), distinctSymbols(0), maxCodeLength(0), originalBits(0), compressedBits(0),
                          ratio(0.0), savedPercent(0.0), avgBitsPerChar(0.0), packedBytes(0), lossless(false) {}
};

inline CompressionResult compressAndVerify(const char* text) {
    CompressionResult r;
    HuffmanCoder coder;
    if (!coder.build(text)) return r;

    DynamicArray<char> bits, decoded, bitsAgain, decodedAgain;
    DynamicArray<unsigned char> bytes;
    coder.encode(text, bits);

    r.ok = true;
    r.textLength = textLength(text);
    r.distinctSymbols = coder.getDistinctSymbols();
    r.maxCodeLength = coder.getMaxCodeLength();
    r.originalBits = coder.getOriginalBits();
    r.compressedBits = coder.getCompressedBits();
    r.ratio = (double)r.compressedBits / (double)r.originalBits;
    r.savedPercent = 100.0 * (1.0 - r.ratio);
    r.avgBitsPerChar = (double)r.compressedBits / (double)r.textLength;

    packBits(bits, bytes);
    r.packedBytes = bytes.getSize();

    bool direct = coder.decode(bits, decoded) && decoded.getSize() == r.textLength;
    for (int i = 0; direct && i < r.textLength; i++) if (decoded[i] != text[i]) direct = false;
    bool viaBytes = unpackBits(bytes, bits.getSize(), bitsAgain) && coder.decode(bitsAgain, decodedAgain) && decodedAgain.getSize() == r.textLength;
    for (int i = 0; viaBytes && i < r.textLength; i++) if (decodedAgain[i] != text[i]) viaBytes = false;
    r.lossless = direct && viaBytes && bits.getSize() == r.compressedBits;
    return r;
}

// A campus notice of more than 500 characters, for the demo and the report.
inline const char* sampleNotice() {
    return "NOTICE TO ALL STUDENTS AND FACULTY\n"
           "The Fall 2026 semester examinations will begin on Monday, 14 December 2026, and will continue until "
           "Friday, 18 December 2026, in the main examination hall and the computer laboratories. Students must "
           "carry their university ID cards and admit slips to every paper; entry will not be allowed after the "
           "first fifteen minutes. Mobile phones, smart watches and any written material are strictly prohibited "
           "inside the examination halls. The library will remain open until ten at night throughout the "
           "examination period, and the cafeteria will serve extended hours. Students with clearance issues or "
           "fee dues should contact the Admin Block before 10 December 2026. The date sheet is available on the "
           "notice boards of every department. We wish all students the very best of luck.\n"
           "Controller of Examinations";
}

// Prints the compression report. If enforceMinimum is true, a text shorter than 500 characters is refused.
// Returns true if the report was produced and the decoded text matched the original.
inline bool runCompressionReport(const char* text, bool enforceMinimum = true) {
    int len = textLength(text);
    if (enforceMinimum && len < MIN_NOTICE_LENGTH) {
        cout << "The notice must have at least " << MIN_NOTICE_LENGTH << " characters (it has " << len << ")." << endl;
        return false;
    }
    HuffmanCoder coder;
    if (!coder.build(text)) {
        cout << "There is no text to compress." << endl;
        return false;
    }
    CompressionResult r = compressAndVerify(text);
    DynamicArray<char> bits;
    coder.encode(text, bits);

    ios::fmtflags oldFlags = cout.flags();
    streamsize oldPrecision = cout.precision();

    cout << "HUFFMAN COMPRESSION REPORT\n" << endl;
    cout << "Characters in the notice:      " << r.textLength << endl;
    cout << "Distinct characters:           " << r.distinctSymbols << endl;
    cout << "Longest code:                  " << r.maxCodeLength << " bits" << endl;
    cout << "Original size (8 bits each):   " << r.originalBits << " bits (" << r.textLength << " bytes)" << endl;
    cout << "Compressed size:               " << r.compressedBits << " bits (" << r.packedBytes << " bytes when packed)" << endl;
    cout << fixed << setprecision(2);
    cout << "Average code length:           " << r.avgBitsPerChar << " bits per character" << endl;
    cout << "Compression ratio:             " << r.ratio << "  (compressed / original)" << endl;
    cout << setprecision(1);
    cout << "Space saved:                   " << r.savedPercent << "%" << endl;
    cout << "Decoded text equals original:  " << (r.lossless ? "yes (lossless)" : "NO") << endl;

    cout << "\nFirst 64 bits of the compressed data: ";
    for (int i = 0; i < bits.getSize() && i < 64; i++) cout << bits[i];
    cout << "..." << endl;
    cout << "(The code table is needed to decode and is not counted in the compressed size.)" << endl;

    cout.flags(oldFlags);
    cout.precision(oldPrecision);
    return r.lossless;
}

#endif // HUFFMAN_H
