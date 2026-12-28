// =============================================================================
// utils.h : Helpers shared by the modules
//
//   Random              small pseudo-random generator (same seed = same numbers,
//                       so benchmark results can be reproduced in the report)
//   intToStr            integer to text, written by hand
//   generateStudentData builds the benchmark inputs: random, sorted, reverse
//                       sorted and many-duplicates
//
// More helpers (input validation, pause, screen clear) will be added here when
// the main menu is built.
// =============================================================================
#ifndef UTILS_H
#define UTILS_H

#include "custom_ds.h"
#include "student.h"

using namespace std;

// ---------------------------------------------------------------------------
// xorshift32 pseudo-random generator
// ---------------------------------------------------------------------------
class Random {
private:
    unsigned int state;

public:
    explicit Random(unsigned int seed = 2463534242u) : state(seed != 0 ? seed : 2463534242u) {}

    unsigned int next() {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }

    // Random integer in [lo, hi], both included.
    int nextInt(int lo, int hi) {
        unsigned int range = (unsigned int)(hi - lo + 1);
        return lo + (int)(next() % range);
    }
};

// Writes the decimal digits of value (>= 0) into buf, which must hold at least 12 chars.
inline void intToStr(int value, char* buf) {
    if (value <= 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }
    char tmp[12];
    int len = 0;
    while (value > 0) {
        tmp[len++] = (char)('0' + value % 10);
        value /= 10;
    }
    for (int i = 0; i < len; i++) buf[i] = tmp[len - 1 - i];
    buf[len] = '\0';
}

// ---------------------------------------------------------------------------
// Benchmark inputs
// ---------------------------------------------------------------------------
enum DataCase { CASE_RANDOM = 0, CASE_SORTED = 1, CASE_REVERSE = 2, CASE_DUPLICATES = 3, DATA_CASE_COUNT = 4 };

inline const char* dataCaseName(int dataCase) {
    if (dataCase == CASE_SORTED) return "Already sorted";
    if (dataCase == CASE_REVERSE) return "Reverse sorted";
    if (dataCase == CASE_DUPLICATES) return "Many duplicates";
    return "Random order";
}

// Fills out with n students. IDs are always unique (1001 .. 1000+n), so:
//   CASE_RANDOM      IDs in shuffled order, CGPA random in 2.00 .. 4.00
//   CASE_SORTED      IDs ascending
//   CASE_REVERSE     IDs descending
//   CASE_DUPLICATES  IDs shuffled, but CGPA is one of only 5 values (2.0, 2.5, 3.0, 3.5, 4.0)
// Because IDs are unique, "many duplicates" can only be sorted by CGPA, and the
// other three cases are sorted by ID (see benchmarkComparator in sorting.h).
inline void generateStudentData(DynamicArray<Student>& out, int dataCase, int n, Random& rng) {
    out.clear();
    if (n <= 0) return;

    int* ids = new int[n];
    for (int i = 0; i < n; i++) ids[i] = 1001 + i;

    if (dataCase == CASE_REVERSE) {
        for (int i = 0; i < n; i++) ids[i] = 1001 + (n - 1 - i);
    } else if (dataCase == CASE_RANDOM || dataCase == CASE_DUPLICATES) {
        for (int i = n - 1; i > 0; i--) {          // Fisher-Yates shuffle
            int j = rng.nextInt(0, i);
            int tmp = ids[i];
            ids[i] = ids[j];
            ids[j] = tmp;
        }
    }

    static const float dupValues[5] = {2.0f, 2.5f, 3.0f, 3.5f, 4.0f};
    for (int i = 0; i < n; i++) {
        Student s;
        s.id = ids[i];
        char digits[12];
        intToStr(ids[i], digits);
        s.name[0] = 'S';
        copyName(s.name + 1, digits);
        if (dataCase == CASE_DUPLICATES) s.cgpa = dupValues[rng.nextInt(0, 4)];
        else s.cgpa = (float)rng.nextInt(200, 400) / 100.0f;
        out.push(s);
    }
    delete[] ids;
}

// Fills out with n DIFFERENT random integers in [lo, hi] (used for hashing experiments,
// where the keys must be spread out; consecutive keys would never collide).
// If the range holds fewer than n values, out is left empty.
inline void generateUniqueIds(DynamicArray<int>& out, int n, int lo, int hi, Random& rng) {
    out.clear();
    if (n <= 0 || hi < lo || hi - lo + 1 < n) return;
    while (out.getSize() < n) {
        int v = rng.nextInt(lo, hi);
        bool duplicate = false;
        for (int i = 0; i < out.getSize(); i++) {
            if (out[i] == v) { duplicate = true; break; }
        }
        if (!duplicate) out.push(v);
    }
}

// ---------------------------------------------------------------------------
// Console input helpers (used by main.cpp)
//
// All of them return false only when the input has ended (end of file), so a
// menu loop can stop cleanly. Bad input is never fatal: the helpers ask again.
// ---------------------------------------------------------------------------

// Prints the prompt and reads one line (at most size-1 characters) into buf.
inline bool readLine(const char* prompt, char* buf, int size) {
    cout << prompt;
    cout.flush();
    if (!cin.getline(buf, size)) {
        if (cin.eof()) {
            buf[0] = '\0';
            return false;
        }
        cin.clear();                    // line was longer than the buffer: drop the rest of it
        cin.ignore(100000, '\n');
    }
    return true;
}

// Reads a whole number from text such as "42" or "-7". No spaces, no other characters.
inline bool parseInt(const char* s, int& out) {
    int i = 0;
    bool negative = false;
    if (s[i] == '-') { negative = true; i++; }
    else if (s[i] == '+') { i++; }
    if (s[i] == '\0') return false;
    long long value = 0;
    for (; s[i] != '\0'; i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        value = value * 10 + (s[i] - '0');
        if (value > 2000000000LL) return false;
    }
    out = (int)(negative ? -value : value);
    return true;
}

// Reads a decimal number such as "3.45" or "4". No exponent form.
inline bool parseFloat(const char* s, float& out) {
    int i = 0;
    bool negative = false;
    if (s[i] == '-') { negative = true; i++; }
    else if (s[i] == '+') { i++; }
    if (s[i] == '\0') return false;
    double value = 0.0;
    bool anyDigit = false;
    for (; s[i] >= '0' && s[i] <= '9'; i++) { value = value * 10.0 + (s[i] - '0'); anyDigit = true; }
    if (s[i] == '.') {
        i++;
        double scale = 0.1;
        for (; s[i] >= '0' && s[i] <= '9'; i++) { value += (s[i] - '0') * scale; scale /= 10.0; anyDigit = true; }
    }
    if (!anyDigit || s[i] != '\0') return false;
    out = (float)(negative ? -value : value);
    return true;
}

// Asks until the person types a whole number in [lo, hi].
inline bool readInt(const char* prompt, int& out, int lo, int hi) {
    char line[64];
    while (true) {
        if (!readLine(prompt, line, 64)) return false;
        int v;
        if (parseInt(line, v) && v >= lo && v <= hi) {
            out = v;
            return true;
        }
        cout << "Please enter a whole number from " << lo << " to " << hi << "." << endl;
    }
}

// Asks until the person types a number in [lo, hi].
inline bool readFloat(const char* prompt, float& out, float lo, float hi) {
    char line[64];
    while (true) {
        if (!readLine(prompt, line, 64)) return false;
        float v;
        if (parseFloat(line, v) && v >= lo && v <= hi) {
            out = v;
            return true;
        }
        cout << "Please enter a number from " << lo << " to " << hi << "." << endl;
    }
}

// ---- Field validation used by the menu forms ----
inline bool isLetterChar(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }

// Trims spaces at both ends, in place.
inline void trimLine(char* s) {
    int start = 0, end = 0;
    while (s[start] == ' ' || s[start] == '\t') start++;
    while (s[start + end] != '\0') end++;
    while (end > 0 && (s[start + end - 1] == ' ' || s[start + end - 1] == '\t' || s[start + end - 1] == '\r')) end--;
    for (int i = 0; i < end; i++) s[i] = s[start + i];
    s[end] = '\0';
}

// Asks until the text is not blank and fits in buf. With nameRule, only letters,
// spaces, . ' - are allowed and at least two letters are required.
inline bool readText(const char* prompt, char* buf, int size, bool nameRule = false) {
    char line[512];
    while (true) {
        if (!readLine(prompt, line, 512)) return false;
        trimLine(line);
        int len = 0, letters = 0;
        bool ok = true;
        for (; line[len] != '\0'; len++) {
            char c = line[len];
            if (isLetterChar(c)) letters++;
            else if (nameRule && c != ' ' && c != '.' && c != '\'' && c != '-') ok = false;
        }
        if (len == 0) cout << "This field cannot be empty." << endl;
        else if (len >= size) cout << "Too long: use at most " << size - 1 << " characters." << endl;
        else if (nameRule && (!ok || letters < 2)) cout << "Use letters, spaces, . ' - only (at least 2 letters)." << endl;
        else {
            for (int i = 0; i <= len; i++) buf[i] = line[i];
            return true;
        }
    }
}

// Course code: 2 to 4 letters followed by 3 digits. Stored in capitals.
inline bool readCourseCode(const char* prompt, char* buf, int size) {
    while (true) {
        if (!readText(prompt, buf, size)) return false;
        int letters = 0, digits = 0, i = 0;
        for (; isLetterChar(buf[i]); i++) {
            if (buf[i] >= 'a') buf[i] = static_cast<char>(buf[i] - 'a' + 'A');
            letters++;
        }
        for (; buf[i] >= '0' && buf[i] <= '9'; i++) digits++;
        if (buf[i] == '\0' && letters >= 2 && letters <= 4 && digits == 3) return true;
        cout << "Enter a code such as CS201." << endl;
    }
}

inline void pauseScreen() {
    char dummy[8];
    readLine("\nPress Enter to continue...", dummy, 8);
}

#endif // UTILS_H
