// =============================================================================
// student.h : Student record and record management (Module 1)
//
// Records live in a singly linked list (LinkedList<Student> from custom_ds.h).
// Sorting works on a DynamicArray copy of the records (see sorting.h), because
// the sorts need fast index access and a linked list does not give that.
//
// Only <iostream> and <iomanip> are used here. Names are plain char arrays and
// the string helpers below are written by hand.
// =============================================================================
#ifndef STUDENT_H
#define STUDENT_H

#include <iostream>
#include <iomanip>
#include "custom_ds.h"

using namespace std;

const int NAME_LEN = 100;   // 99 characters + the terminating '\0'

struct Student {
    int id;
    char name[NAME_LEN];
    float cgpa;

    Student() : id(0), cgpa(0.0f) { name[0] = '\0'; }
};

// Two records are "equal" if they have the same ID (IDs are unique).
inline bool operator==(const Student& a, const Student& b) { return a.id == b.id; }

// Prints  4821 | Ahmed Raza | 3.45
inline ostream& operator<<(ostream& os, const Student& s) {
    ios::fmtflags oldFlags = os.flags();
    streamsize oldPrecision = os.precision();
    os << s.id << " | " << s.name << " | " << fixed << setprecision(2) << s.cgpa;
    os.flags(oldFlags);
    os.precision(oldPrecision);
    return os;
}

// ---------------------------------------------------------------------------
// Small string helpers (hand-written, so no <cstring> is needed)
// ---------------------------------------------------------------------------

// Copies src into dst (which holds NAME_LEN chars). Truncates if too long.
inline void copyName(char* dst, const char* src) {
    int i = 0;
    while (src[i] != '\0' && i < NAME_LEN - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

inline char lowerChar(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c; }

// Alphabetical comparison, ignoring case. Returns <0, 0 or >0.
// If two names differ only in case, the raw characters break the tie so that the
// result is consistent (antisymmetric).
inline int compareNames(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        char x = lowerChar(a[i]);
        char y = lowerChar(b[i]);
        if (x != y) return (x < y) ? -1 : 1;
        i++;
    }
    if (a[i] != '\0') return 1;    // b is a prefix of a, so b comes first
    if (b[i] != '\0') return -1;
    for (int k = 0; a[k] != '\0'; k++) {   // same letters ignoring case
        if (a[k] != b[k]) return (a[k] < b[k]) ? -1 : 1;
    }
    return 0;
}

inline Student makeStudent(int id, const char* name, float cgpa) {
    Student s;
    s.id = id;
    copyName(s.name, name);
    s.cgpa = cgpa;
    return s;
}

// A record is valid if the ID is positive, the name is not empty and 0.0 <= CGPA <= 4.0.
inline bool isValidStudent(const Student& s) {
    return s.id > 0 && s.name[0] != '\0' && s.cgpa >= 0.0f && s.cgpa <= 4.0f;
}

// ---------------------------------------------------------------------------
// Comparators, used by the sorting algorithms. Each returns <0, 0 or >0.
// ---------------------------------------------------------------------------
enum SortKey { SORT_BY_ID = 0, SORT_BY_NAME = 1, SORT_BY_CGPA = 2 };

typedef int (*StudentCompare)(const Student&, const Student&);

inline int compareById(const Student& a, const Student& b) {
    return (a.id < b.id) ? -1 : (a.id > b.id ? 1 : 0);
}
inline int compareByName(const Student& a, const Student& b) {
    return compareNames(a.name, b.name);
}
inline int compareByCgpa(const Student& a, const Student& b) {
    return (a.cgpa < b.cgpa) ? -1 : (a.cgpa > b.cgpa ? 1 : 0);
}

inline StudentCompare comparatorFor(SortKey key) {
    if (key == SORT_BY_NAME) return compareByName;
    if (key == SORT_BY_CGPA) return compareByCgpa;
    return compareById;
}

inline const char* sortKeyName(SortKey key) {
    if (key == SORT_BY_NAME) return "Name";
    if (key == SORT_BY_CGPA) return "CGPA";
    return "ID";
}

// ---------------------------------------------------------------------------
// Table printing, shared by StudentRecords::displayAll and the sorted views
// ---------------------------------------------------------------------------
inline void printStudentHeader() {
    cout << left << setw(8) << "ID" << setw(32) << "Name" << "CGPA" << endl;
    cout << "-------------------------------------------" << endl;
}

inline void printStudentRow(const Student& s) {
    ios::fmtflags oldFlags = cout.flags();
    streamsize oldPrecision = cout.precision();
    cout << left << setw(8) << s.id << setw(32) << s.name
              << fixed << setprecision(2) << s.cgpa << endl;
    cout.flags(oldFlags);
    cout.precision(oldPrecision);
}

inline void displayStudentArray(const DynamicArray<Student>& arr) {
    printStudentHeader();
    for (int i = 0; i < arr.getSize(); i++) printStudentRow(arr[i]);
    cout << "Total: " << arr.getSize() << " record(s)" << endl;
}

// =============================================================================
// StudentRecords : the record store for Module 1
//
// Operation                       Precondition / result                          Time
// ------------------------------  ---------------------------------------------  ----
// addStudent(s)                   valid record and unused ID -> true, appended;  O(n)  (duplicate-ID check)
//                                 otherwise false and nothing changes
// deleteStudent(id, &removed)     ID exists -> true, record removed and copied   O(n)
//                                 to removed; otherwise false
// findById(id)                    pointer to the record, or nullptr              O(n)
// indexOf(id)                     position in the list, or -1                    O(n)
// modifyStudent(id, name, cgpa)   ID exists and new values valid -> true;        O(n)
//                                 old record copied to *before
// displayAll()                    prints every record as a table                 O(n)
// toArray(out)                    out is cleared, then filled with all records   O(n)
// loadSampleData()                adds the 65 sample records             O(n^2)
// getCount(), isEmpty(), clear()  as expected                                    O(1), O(1), O(n)
// =============================================================================
class StudentRecords {
private:
    LinkedList<Student> list;

public:
    int indexOf(int id) const {
        int i = 0;
        for (SinglyNode<Student>* n = list.getHead(); n != nullptr; n = n->next, i++) {
            if (n->data.id == id) return i;
        }
        return -1;
    }

    Student* findById(int id) const {
        for (SinglyNode<Student>* n = list.getHead(); n != nullptr; n = n->next) {
            if (n->data.id == id) return &(n->data);
        }
        return nullptr;
    }

    bool addStudent(const Student& s) {
        if (!isValidStudent(s)) return false;
        if (findById(s.id) != nullptr) return false;   // IDs must be unique
        list.insertEnd(s);
        return true;
    }

    // Inserts at a given position (used when an undo has to put a deleted record back).
    bool addStudentAt(int index, const Student& s) {
        if (!isValidStudent(s)) return false;
        if (index < 0 || index > list.getSize()) return false;
        if (findById(s.id) != nullptr) return false;
        list.insertAt(index, s);
        return true;
    }

    bool deleteStudent(int id, Student* removed = nullptr) {
        int idx = indexOf(id);
        if (idx < 0) return false;
        Student s = list.deleteAt(idx);
        if (removed != nullptr) *removed = s;
        return true;
    }

    bool modifyStudent(int id, const char* newName, float newCgpa, Student* before = nullptr) {
        Student* target = findById(id);
        if (target == nullptr) return false;
        Student updated = makeStudent(id, newName, newCgpa);
        if (!isValidStudent(updated)) return false;
        if (before != nullptr) *before = *target;
        *target = updated;
        return true;
    }

    int getCount() const { return list.getSize(); }
    bool isEmpty() const { return list.isEmpty(); }
    void clear() { list.clear(); }
    const LinkedList<Student>& getList() const { return list; }

    void displayAll() const {
        printStudentHeader();
        for (SinglyNode<Student>* n = list.getHead(); n != nullptr; n = n->next) printStudentRow(n->data);
        cout << "Total: " << list.getSize() << " record(s)" << endl;
    }

    void toArray(DynamicArray<Student>& out) const {
        out.clear();
        for (SinglyNode<Student>* n = list.getHead(); n != nullptr; n = n->next) out.push(n->data);
    }

    // 65 hand-made records: spread-out unique IDs, new names, CGPAs from 2.25 to 3.95 with many
    // repeated values (for the sorting and hashing tests). Returns how many records were added.
    int loadSampleData() {
        struct Row { int id; const char* name; float cgpa; };
        static const Row rows[] = {
            {6737, "Taimoor Kakar", 2.25f}, {3962, "Ramsha Afridi", 3.15f},
            {5416, "Eman Gillani", 2.55f}, {8700, "Minahil Gillani", 2.50f},
            {9252, "Aleena Kayani", 3.95f}, {7911, "Moiz Soomro", 3.30f},
            {5813, "Hajra Orakzai", 3.20f}, {8762, "Tayyab Naqvi", 3.65f},
            {3999, "Ubaid Lashari", 2.30f}, {6437, "Zohaib Chaudhry", 3.45f},
            {9608, "Shehryar Rana", 3.20f}, {8997, "Taimoor Lodhi", 2.85f},
            {8384, "Eman Lashari", 3.65f}, {3067, "Zara Zaidi", 3.55f},
            {9738, "Tayyab Tanoli", 2.55f}, {9696, "Dua Niazi", 3.35f},
            {5586, "Furqan Warraich", 3.80f}, {2649, "Sehrish Cheema", 3.00f},
            {4611, "Sehrish Rizvi", 3.40f}, {4890, "Rimsha Hashmi", 3.10f},
            {1180, "Ramsha Raja", 3.30f}, {2625, "Rida Hashmi", 2.35f},
            {8540, "Ibrahim Rana", 3.55f}, {6513, "Moiz Orakzai", 2.25f},
            {7784, "Laraib Lodhi", 3.10f}, {4089, "Salman Awan", 3.25f},
            {1545, "Hajra Lodhi", 3.10f}, {6866, "Hamdan Bokhari", 2.55f},
            {3668, "Affan Baloch", 3.15f}, {6862, "Salman Soomro", 3.50f},
            {4647, "Shayan Memon", 3.20f}, {2897, "Ubaid Orakzai", 2.25f},
            {5695, "Aleena Gillani", 3.90f}, {4613, "Ammar Warraich", 3.25f},
            {5928, "Pareesa Durrani", 2.80f}, {5492, "Anaya Afridi", 3.95f},
            {3272, "Ammar Rizvi", 2.35f}, {2762, "Hamdan Durrani", 2.55f},
            {5420, "Minahil Naqvi", 2.70f}, {2679, "Alizeh Zaidi", 2.55f},
            {8244, "Mubashir Mahsud", 2.55f}, {3906, "Shehryar Soomro", 2.30f},
            {2837, "Anaya Awan", 2.60f}, {2090, "Fiza Warraich", 3.85f},
            {6936, "Murtaza Chaudhry", 3.30f}, {4139, "Areeba Awan", 3.15f},
            {2841, "Areeba Zaidi", 2.25f}, {9400, "Laraib Kakar", 3.55f},
            {6237, "Javeria Cheema", 2.60f}, {5634, "Zara Rana", 3.30f},
            {2147, "Shayan Kayani", 3.50f}, {5868, "Hoorain Gondal", 3.40f},
            {6254, "Nawal Baloch", 3.40f}, {3744, "Danish Chaudhry", 2.95f},
            {5373, "Dua Tanoli", 3.50f}, {5296, "Mahnoor Cheema", 2.90f},
            {2130, "Alizeh Rizvi", 2.60f}, {1327, "Danish Afridi", 2.75f},
            {7844, "Hoorain Memon", 3.90f}, {5311, "Rida Bhatti", 2.25f},
            {7891, "Wahab Lashari", 3.90f}, {1352, "Furqan Bhatti", 3.95f},
            {2038, "Rayyan Bhatti", 3.45f}, {2680, "Rayyan Memon", 3.00f},
            {4953, "Wahab Janjua", 2.65f}
        };
        int added = 0;
        int total = (int)(sizeof(rows) / sizeof(rows[0]));
        for (int i = 0; i < total; i++) {
            if (addStudent(makeStudent(rows[i].id, rows[i].name, rows[i].cgpa))) added++;
        }
        return added;
    }
};

#endif // STUDENT_H
