// =============================================================================
// bst.h : Course catalog (Module 4)
//
//   CourseTree        binary search tree of courses, ordered by course code
//   CourseHierarchy   recursive Department -> Program -> Course listing
//
// Course codes are compared alphabetically and ignoring case ("cs201" and
// "CS201" are the same course). Names are plain char arrays with hand-written
// helpers; nothing from the standard library is used except <iostream>/<iomanip>.
//
// CourseTree operations (h = height of the tree; n = number of courses)
// -----------------------------------------------------------------------------------------
// insert(course)            true if added; false if invalid or the code already exists   O(h)
// find(code, &comparisons)  pointer to the course, or nullptr                            O(h)
// remove(code, &removed)    true if removed; handles leaf, one child and two children    O(h)
//                           (two children: the inorder successor takes the node's place)
// findMin / findMax         first / last course in code order, or nullptr                O(h)
// collectInorder            all courses, ascending by code (left, node, right)           O(n)
// collectPreorder           node, left, right                                            O(n)
// collectPostorder          left, right, node                                            O(n)
// collectLevelOrder         level by level, left to right (uses the custom Queue)        O(n)
// display*()                prints the same orders as tables                             O(n)
// height()                  number of levels (empty = 0, single course = 1)              O(n)
// isValidBst()              checks the ordering rule holds everywhere (used by tests)    O(n)
// getCount, isEmpty, clear  as expected                                                  O(1), O(1), O(n)
//
// h is about log2(n) when courses arrive in mixed order, but equals n when they arrive
// already sorted (the tree degenerates into a list).
//
// CourseHierarchy
//   build(tree)    groups the courses by department and program        O(n * (d + p + c))
//   display()      prints the hierarchy using a recursive function     O(n)
// =============================================================================
#ifndef BST_H
#define BST_H

#include <iostream>
#include <iomanip>
#include "custom_ds.h"
#include "student.h"
#include "utils.h"

using namespace std;

const int CODE_LEN = 20;
const int DEPT_LEN = 50;
const int PROGRAM_LEN = 50;
const int COURSE_NAME_LEN = 100;

struct Course {
    char code[CODE_LEN];            // e.g. "CS201"
    char name[COURSE_NAME_LEN];     // e.g. "Data Structures"
    int creditHours;
    char department[DEPT_LEN];      // e.g. "Computer Science"
    char program[PROGRAM_LEN];      // e.g. "BSCS"

    Course() : creditHours(0) {
        code[0] = '\0';
        name[0] = '\0';
        department[0] = '\0';
        program[0] = '\0';
    }
};

// ---------------------------------------------------------------------------
// String helpers
// ---------------------------------------------------------------------------

// Copies src into dst, which holds dstSize chars. Truncates if too long.
inline void copyBounded(char* dst, const char* src, int dstSize) {
    int i = 0;
    while (src[i] != '\0' && i < dstSize - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

// Appends src to dst (which holds dstSize chars). Truncates if too long.
inline void appendBounded(char* dst, const char* src, int dstSize) {
    int len = 0;
    while (dst[len] != '\0') len++;
    int i = 0;
    while (src[i] != '\0' && len + i < dstSize - 1) {
        dst[len + i] = src[i];
        i++;
    }
    dst[len + i] = '\0';
}

// Alphabetical comparison that ignores case completely (unlike compareNames, which breaks ties).
inline int compareCodes(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        char x = lowerChar(a[i]);
        char y = lowerChar(b[i]);
        if (x != y) return (x < y) ? -1 : 1;
        i++;
    }
    if (a[i] != '\0') return 1;
    if (b[i] != '\0') return -1;
    return 0;
}

inline Course makeCourse(const char* code, const char* name, int creditHours, const char* department, const char* program) {
    Course c;
    copyBounded(c.code, code, CODE_LEN);
    copyBounded(c.name, name, COURSE_NAME_LEN);
    c.creditHours = creditHours;
    copyBounded(c.department, department, DEPT_LEN);
    copyBounded(c.program, program, PROGRAM_LEN);
    return c;
}

// A course is valid if code, name, department and program are not empty and it has 1..6 credit hours.
inline bool isValidCourse(const Course& c) {
    return c.code[0] != '\0' && c.name[0] != '\0' && c.department[0] != '\0' && c.program[0] != '\0' &&
           c.creditHours >= 1 && c.creditHours <= 6;
}

inline void printCourseHeader() {
    cout << left << setw(9) << "Code" << setw(36) << "Course name" << setw(9) << "Credits"
              << setw(24) << "Department" << "Program" << endl;
    cout << "---------------------------------------------------------------------------------------" << endl;
}

inline void printCourseRow(const Course& c) {
    cout << left << setw(9) << c.code << setw(36) << c.name << setw(9) << c.creditHours
              << setw(24) << c.department << c.program << endl;
}

inline void displayCourseArray(const char* title, const DynamicArray<Course>& courses) {
    cout << title << endl;
    printCourseHeader();
    for (int i = 0; i < courses.getSize(); i++) printCourseRow(courses[i]);
    cout << "Total: " << courses.getSize() << " course(s)" << endl;
}

// ---------------------------------------------------------------------------
// Binary search tree
// ---------------------------------------------------------------------------
struct CourseNode {
    Course data;
    CourseNode* left;
    CourseNode* right;
    explicit CourseNode(const Course& c) : data(c), left(nullptr), right(nullptr) {}
};

class CourseTree {
private:
    CourseNode* root;
    int count;

    CourseTree(const CourseTree&) = delete;
    CourseTree& operator=(const CourseTree&) = delete;

    static void destroy(CourseNode* node) {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    // Removes the node with this code from the subtree and returns the new subtree root.
    static CourseNode* removeNode(CourseNode* node, const char* code, bool& removed, Course* out) {
        if (node == nullptr) return nullptr;
        int c = compareCodes(code, node->data.code);
        if (c < 0) {
            node->left = removeNode(node->left, code, removed, out);
        } else if (c > 0) {
            node->right = removeNode(node->right, code, removed, out);
        } else {
            if (!removed) {
                removed = true;
                if (out != nullptr) *out = node->data;
            }
            if (node->left == nullptr) {           // leaf or only a right child
                CourseNode* child = node->right;
                delete node;
                return child;
            }
            if (node->right == nullptr) {          // only a left child
                CourseNode* child = node->left;
                delete node;
                return child;
            }
            // Two children: the inorder successor (smallest course of the right subtree)
            // takes this node's place, and is then removed from the right subtree.
            CourseNode* successor = node->right;
            while (successor->left != nullptr) successor = successor->left;
            Course successorData = successor->data;
            node->data = successorData;
            node->right = removeNode(node->right, successorData.code, removed, nullptr);
        }
        return node;
    }

    static void inorderCollect(const CourseNode* node, DynamicArray<Course>& out) {
        if (node == nullptr) return;
        inorderCollect(node->left, out);
        out.push(node->data);
        inorderCollect(node->right, out);
    }

    static void preorderCollect(const CourseNode* node, DynamicArray<Course>& out) {
        if (node == nullptr) return;
        out.push(node->data);
        preorderCollect(node->left, out);
        preorderCollect(node->right, out);
    }

    static void postorderCollect(const CourseNode* node, DynamicArray<Course>& out) {
        if (node == nullptr) return;
        postorderCollect(node->left, out);
        postorderCollect(node->right, out);
        out.push(node->data);
    }

    static int heightOf(const CourseNode* node) {
        if (node == nullptr) return 0;
        int l = heightOf(node->left);
        int r = heightOf(node->right);
        return 1 + (l > r ? l : r);
    }

    // Every code in the subtree must lie strictly between lo and hi (null = no bound).
    static bool validRange(const CourseNode* node, const char* lo, const char* hi) {
        if (node == nullptr) return true;
        if (lo != nullptr && compareCodes(node->data.code, lo) <= 0) return false;
        if (hi != nullptr && compareCodes(node->data.code, hi) >= 0) return false;
        return validRange(node->left, lo, node->data.code) && validRange(node->right, node->data.code, hi);
    }

    static void printShape(const CourseNode* node, int depth) {
        if (node == nullptr) return;
        printShape(node->right, depth + 1);
        for (int i = 0; i < depth * 6; i++) cout << ' ';
        cout << node->data.code << endl;
        printShape(node->left, depth + 1);
    }

public:
    CourseTree() : root(nullptr), count(0) {}
    ~CourseTree() { destroy(root); }

    bool insert(const Course& c) {
        if (!isValidCourse(c)) return false;
        CourseNode* parent = nullptr;
        CourseNode* cur = root;
        int dir = 0;
        while (cur != nullptr) {
            dir = compareCodes(c.code, cur->data.code);
            if (dir == 0) return false;            // code already in the catalog
            parent = cur;
            cur = (dir < 0) ? cur->left : cur->right;
        }
        CourseNode* node = new CourseNode(c);
        if (parent == nullptr) root = node;
        else if (dir < 0) parent->left = node;
        else parent->right = node;
        count++;
        return true;
    }

    // If comparisons is given, it receives the number of codes compared on the way down.
    Course* find(const char* code, int* comparisons = nullptr) const {
        int steps = 0;
        CourseNode* cur = root;
        while (cur != nullptr) {
            steps++;
            int c = compareCodes(code, cur->data.code);
            if (c == 0) {
                if (comparisons != nullptr) *comparisons = steps;
                return &(cur->data);
            }
            cur = (c < 0) ? cur->left : cur->right;
        }
        if (comparisons != nullptr) *comparisons = steps;
        return nullptr;
    }

    bool remove(const char* code, Course* removedOut = nullptr) {
        bool removed = false;
        root = removeNode(root, code, removed, removedOut);
        if (removed) count--;
        return removed;
    }

    Course* findMin() const {
        if (root == nullptr) return nullptr;
        CourseNode* cur = root;
        while (cur->left != nullptr) cur = cur->left;
        return &(cur->data);
    }

    Course* findMax() const {
        if (root == nullptr) return nullptr;
        CourseNode* cur = root;
        while (cur->right != nullptr) cur = cur->right;
        return &(cur->data);
    }

    // ----- traversals ---------------------------------------------------------
    void collectInorder(DynamicArray<Course>& out) const { out.clear(); inorderCollect(root, out); }
    void collectPreorder(DynamicArray<Course>& out) const { out.clear(); preorderCollect(root, out); }
    void collectPostorder(DynamicArray<Course>& out) const { out.clear(); postorderCollect(root, out); }

    void collectLevelOrder(DynamicArray<Course>& out) const {
        out.clear();
        if (root == nullptr) return;
        Queue<CourseNode*> pending;
        pending.enqueue(root);
        while (!pending.isEmpty()) {
            CourseNode* n = pending.dequeue();
            out.push(n->data);
            if (n->left != nullptr) pending.enqueue(n->left);
            if (n->right != nullptr) pending.enqueue(n->right);
        }
    }

    void displayInorder() const {
        DynamicArray<Course> v;
        collectInorder(v);
        displayCourseArray("INORDER (left, node, right): sorted by course code", v);
    }
    void displayPreorder() const {
        DynamicArray<Course> v;
        collectPreorder(v);
        displayCourseArray("PREORDER (node, left, right)", v);
    }
    void displayPostorder() const {
        DynamicArray<Course> v;
        collectPostorder(v);
        displayCourseArray("POSTORDER (left, right, node)", v);
    }
    void displayLevelOrder() const {
        DynamicArray<Course> v;
        collectLevelOrder(v);
        displayCourseArray("LEVEL ORDER (level by level)", v);
    }

    // Prints the tree sideways: the root is at the left edge, right subtrees above, left subtrees below.
    void displayShape() const {
        if (root == nullptr) {
            cout << "(the catalog is empty)" << endl;
            return;
        }
        printShape(root, 0);
    }

    // ----- information --------------------------------------------------------
    int getCount() const { return count; }
    bool isEmpty() const { return count == 0; }
    int height() const { return heightOf(root); }
    bool isValidBst() const { return validRange(root, nullptr, nullptr); }
    const CourseNode* getRoot() const { return root; }

    void clear() {
        destroy(root);
        root = nullptr;
        count = 0;
    }

    // 18 sample courses in 4 departments and 5 programs, inserted in a mixed order so the
    // tree has a realistic shape. Returns how many were added.
    int loadSampleCourses() {
        const Course rows[] = {
            makeCourse("CS201", "Data Structures", 3, "Computer Science", "BSCS"),
            makeCourse("EE201", "Digital Logic Design", 3, "Electrical Engineering", "BEE"),
            makeCourse("CS102", "Object Oriented Programming", 3, "Computer Science", "BSCS"),
            makeCourse("MT101", "Calculus I", 3, "Mathematics", "BS Mathematics"),
            makeCourse("CS301", "Operating Systems", 3, "Computer Science", "BSCS"),
            makeCourse("EE101", "Circuit Analysis", 4, "Electrical Engineering", "BEE"),
            makeCourse("CS101", "Programming Fundamentals", 3, "Computer Science", "BSCS"),
            makeCourse("CS202", "Database Systems", 3, "Computer Science", "BSCS"),
            makeCourse("MG201", "Principles of Marketing", 3, "Management Sciences", "BBA"),
            makeCourse("SE201", "Software Requirements Engineering", 3, "Computer Science", "BSSE"),
            makeCourse("EE301", "Signals and Systems", 3, "Electrical Engineering", "BEE"),
            makeCourse("CS401", "Artificial Intelligence", 3, "Computer Science", "BSCS"),
            makeCourse("MT201", "Probability and Statistics", 3, "Mathematics", "BS Mathematics"),
            makeCourse("CS302", "Computer Networks", 3, "Computer Science", "BSCS"),
            makeCourse("SE301", "Software Design and Architecture", 3, "Computer Science", "BSSE"),
            makeCourse("MG101", "Introduction to Business", 3, "Management Sciences", "BBA"),
            makeCourse("EE202", "Electronics", 4, "Electrical Engineering", "BEE"),
            makeCourse("MT102", "Linear Algebra", 3, "Mathematics", "BS Mathematics")
        };
        int added = 0;
        int total = (int)(sizeof(rows) / sizeof(rows[0]));
        for (int i = 0; i < total; i++) {
            if (insert(rows[i])) added++;
        }
        return added;
    }
};

// ---------------------------------------------------------------------------
// Department -> Program -> Course hierarchy (a general tree, printed recursively)
//
// Each node keeps its first child and its next sibling, so a node can have any number of
// children. Departments and programs are kept in alphabetical order; courses inside a
// program are in code order.
// ---------------------------------------------------------------------------
enum HierLevel { HIER_ROOT = 0, HIER_DEPARTMENT = 1, HIER_PROGRAM = 2, HIER_COURSE = 3 };

const int HIER_LABEL_LEN = 200;

struct HierNode {
    int level;
    char label[HIER_LABEL_LEN];
    HierNode* firstChild;
    HierNode* nextSibling;

    HierNode(int lvl, const char* text) : level(lvl), firstChild(nullptr), nextSibling(nullptr) {
        copyBounded(label, text, HIER_LABEL_LEN);
    }
};

// "CS201  Data Structures (3 credit hours)"
inline void makeCourseLabel(const Course& c, char* out, int outSize) {
    out[0] = '\0';
    appendBounded(out, c.code, outSize);
    appendBounded(out, "  ", outSize);
    appendBounded(out, c.name, outSize);
    appendBounded(out, " (", outSize);
    char digits[12];
    intToStr(c.creditHours, digits);
    appendBounded(out, digits, outSize);
    appendBounded(out, (c.creditHours == 1) ? " credit hour)" : " credit hours)", outSize);
}

class CourseHierarchy {
private:
    HierNode* root;

    CourseHierarchy(const CourseHierarchy&) = delete;
    CourseHierarchy& operator=(const CourseHierarchy&) = delete;

    static void destroy(HierNode* node) {
        while (node != nullptr) {
            HierNode* next = node->nextSibling;
            destroy(node->firstChild);
            delete node;
            node = next;
        }
    }

    // Finds the child with this name (ignoring case) or adds it in alphabetical position.
    static HierNode* findOrAddChild(HierNode* parent, int level, const char* name) {
        HierNode* prev = nullptr;
        HierNode* cur = parent->firstChild;
        while (cur != nullptr) {
            int c = compareCodes(name, cur->label);
            if (c == 0) return cur;
            if (c < 0) break;
            prev = cur;
            cur = cur->nextSibling;
        }
        HierNode* node = new HierNode(level, name);
        node->nextSibling = cur;
        if (prev == nullptr) parent->firstChild = node;
        else prev->nextSibling = node;
        return node;
    }

    static void appendChild(HierNode* parent, int level, const char* text) {
        HierNode* node = new HierNode(level, text);
        if (parent->firstChild == nullptr) {
            parent->firstChild = node;
            return;
        }
        HierNode* last = parent->firstChild;
        while (last->nextSibling != nullptr) last = last->nextSibling;
        last->nextSibling = node;
    }

    // The recursive listing: print every node of this sibling list, and for each one
    // call this function again on its children, one indentation step deeper.
    static void printNodes(const HierNode* first, int depth) {
        for (const HierNode* n = first; n != nullptr; n = n->nextSibling) {
            for (int i = 0; i < depth * 2; i++) cout << ' ';
            if (n->level == HIER_DEPARTMENT) cout << "Department: " << n->label << endl;
            else if (n->level == HIER_PROGRAM) cout << "Program: " << n->label << endl;
            else cout << n->label << endl;
            printNodes(n->firstChild, depth + 1);
        }
    }

    static int countAtLevel(const HierNode* first, int level) {
        int total = 0;
        for (const HierNode* n = first; n != nullptr; n = n->nextSibling) {
            if (n->level == level) total++;
            total += countAtLevel(n->firstChild, level);
        }
        return total;
    }

public:
    CourseHierarchy() : root(nullptr) {}
    ~CourseHierarchy() { destroy(root); }

    void clear() {
        destroy(root);
        root = nullptr;
    }

    // Rebuilds the hierarchy from the courses currently in the tree.
    void build(const CourseTree& tree) {
        clear();
        root = new HierNode(HIER_ROOT, "University Course Catalog");
        DynamicArray<Course> courses;
        tree.collectInorder(courses);          // ascending code order
        for (int i = 0; i < courses.getSize(); i++) {
            const Course& c = courses[i];
            HierNode* dept = findOrAddChild(root, HIER_DEPARTMENT, c.department);
            HierNode* prog = findOrAddChild(dept, HIER_PROGRAM, c.program);
            char label[HIER_LABEL_LEN];
            makeCourseLabel(c, label, HIER_LABEL_LEN);
            appendChild(prog, HIER_COURSE, label);
        }
    }

    void display() const {
        if (root == nullptr || root->firstChild == nullptr) {
            cout << "(no courses in the catalog)" << endl;
            return;
        }
        cout << root->label << endl;
        printNodes(root->firstChild, 1);
    }

    int getDepartmentCount() const { return countAtLevel(root, HIER_DEPARTMENT); }
    int getProgramCount() const { return countAtLevel(root, HIER_PROGRAM); }
    int getCourseCount() const { return countAtLevel(root, HIER_COURSE); }
};

#endif // BST_H
