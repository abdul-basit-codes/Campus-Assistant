// =============================================================================
// test_bst.cpp : Test table for bst.h (course catalog tree and hierarchy)
//
// Build and run:
//   g++ -std=c++17 -Wall -Wextra -o test_bst test_bst.cpp && ./test_bst
//
// Each line prints PASS or FAIL; the exit code is 0 only if everything passed.
// (Test code may use <sstream> and <string>; the project modules do not.)
// =============================================================================
#include "bst.h"
#include "sorting.h"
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

// "C500 C300 C800" : the course codes of an array, in order
static string codesOf(const DynamicArray<Course>& v) {
    string s;
    for (int i = 0; i < v.getSize(); i++) {
        if (i > 0) s += " ";
        s += v[i].code;
    }
    return s;
}

static string inorderOf(const CourseTree& t) { DynamicArray<Course> v; t.collectInorder(v); return codesOf(v); }
static string preorderOf(const CourseTree& t) { DynamicArray<Course> v; t.collectPreorder(v); return codesOf(v); }
static string postorderOf(const CourseTree& t) { DynamicArray<Course> v; t.collectPostorder(v); return codesOf(v); }
static string levelorderOf(const CourseTree& t) { DynamicArray<Course> v; t.collectLevelOrder(v); return codesOf(v); }

static Course course(const char* code) {
    return makeCourse(code, "Course", 3, "Dept", "Prog");
}

// A small tree with a known shape:
//              C500
//          C300      C800
//        C100 C400  C600 C900
static void buildSmallTree(CourseTree& t) {
    const char* codes[] = {"C500", "C300", "C800", "C100", "C400", "C600", "C900"};
    for (int i = 0; i < 7; i++) t.insert(course(codes[i]));
}

// ---------------------------------------------------------------------------
static void testCourseHelpers() {
    section("Course and string helpers");

    Course c = makeCourse("CS201", "Data Structures", 3, "Computer Science", "BSCS");
    check("CH1  makeCourse stores all five fields",
          compareCodes(c.code, "CS201") == 0 && compareCodes(c.name, "Data Structures") == 0 && c.creditHours == 3 &&
          compareCodes(c.department, "Computer Science") == 0 && compareCodes(c.program, "BSCS") == 0);

    string long30(30, 'a'), long150(150, 'b'), long80(80, 'c');
    Course t = makeCourse(long30.c_str(), long150.c_str(), 3, long80.c_str(), long80.c_str());
    auto len = [](const char* s) { int n = 0; while (s[n] != '\0') n++; return n; };
    check("CH2  over-long text is cut to fit and stays terminated (code 19, name 99, department 49, program 49)",
          len(t.code) == 19 && len(t.name) == 99 && len(t.department) == 49 && len(t.program) == 49);

    check("CH3  a valid course passes isValidCourse", isValidCourse(c));
    check("CH4  an empty code is invalid", !isValidCourse(makeCourse("", "N", 3, "D", "P")));
    check("CH5  an empty name is invalid", !isValidCourse(makeCourse("C1", "", 3, "D", "P")));
    check("CH6  an empty department is invalid", !isValidCourse(makeCourse("C1", "N", 3, "", "P")));
    check("CH7  an empty program is invalid", !isValidCourse(makeCourse("C1", "N", 3, "D", "")));
    check("CH8  credit hours 0 and 7 are invalid; 1 and 6 are valid",
          !isValidCourse(makeCourse("C1", "N", 0, "D", "P")) && !isValidCourse(makeCourse("C1", "N", 7, "D", "P")) &&
          isValidCourse(makeCourse("C1", "N", 1, "D", "P")) && isValidCourse(makeCourse("C1", "N", 6, "D", "P")));

    check("CH9  compareCodes ignores case completely", compareCodes("cs201", "CS201") == 0 && compareCodes("CS201", "cS201") == 0);
    check("CH10 compareCodes orders alphabetically", compareCodes("CS101", "CS102") < 0 && compareCodes("EE101", "CS999") > 0);
    check("CH11 compareCodes: a prefix comes first", compareCodes("CS1", "CS10") < 0 && compareCodes("CS10", "CS1") > 0);
    check("CH12 compareCodes: empty string comes first, two empty strings are equal",
          compareCodes("", "A") < 0 && compareCodes("A", "") > 0 && compareCodes("", "") == 0);

    char buf[8];
    copyBounded(buf, "abcdefghij", 8);
    check("CH13 copyBounded cuts to size - 1 characters and terminates", len(buf) == 7 && compareCodes(buf, "abcdefg") == 0);
    appendBounded(buf, "xyz", 8);
    check("CH14 appendBounded does not grow past the buffer", len(buf) == 7);
    char buf2[16];
    copyBounded(buf2, "ab", 16);
    appendBounded(buf2, "cd", 16);
    check("CH15 appendBounded appends when there is room", compareCodes(buf2, "abcd") == 0);

    char label[HIER_LABEL_LEN];
    makeCourseLabel(c, label, HIER_LABEL_LEN);
    check("CH16 makeCourseLabel gives 'code  name (3 credit hours)'", compareCodes(label, "CS201  Data Structures (3 credit hours)") == 0);
    makeCourseLabel(makeCourse("LB1", "Lab", 1, "D", "P"), label, HIER_LABEL_LEN);
    check("CH17 makeCourseLabel says 'credit hour' for 1 credit", compareCodes(label, "LB1  Lab (1 credit hour)") == 0);
    char small[20];
    makeCourseLabel(c, small, 20);
    check("CH18 makeCourseLabel into a small buffer is cut and terminated", len(small) == 19);
}

// ---------------------------------------------------------------------------
static void testEmptyTree() {
    section("Empty tree");
    CourseTree t;
    int comparisons = -1;
    check("E1  a new tree is empty with count 0 and height 0", t.isEmpty() && t.getCount() == 0 && t.height() == 0 && t.getRoot() == nullptr);
    check("E2  find on an empty tree returns nullptr after 0 comparisons", t.find("C1", &comparisons) == nullptr && comparisons == 0);
    check("E3  remove on an empty tree returns false", !t.remove("C1"));
    check("E4  findMin and findMax on an empty tree return nullptr", t.findMin() == nullptr && t.findMax() == nullptr);
    check("E5  all four traversals of an empty tree are empty",
          inorderOf(t) == "" && preorderOf(t) == "" && postorderOf(t) == "" && levelorderOf(t) == "");
    check("E6  an empty tree is a valid BST", t.isValidBst());
    check("E7  displayShape of an empty tree says so", contains(capture([&]() { t.displayShape(); }), "(the catalog is empty)"));
    string shown = capture([&]() { t.displayInorder(); });
    check("E8  displayInorder of an empty tree prints the heading and 'Total: 0'", contains(shown, "INORDER") && contains(shown, "Total: 0 course(s)"));
    t.clear();
    check("E9  clear on an empty tree is harmless", t.isEmpty());
}

static void testInsertAndFind() {
    section("Insert and find");
    CourseTree t;
    int comparisons = 0;

    check("I1  the first insert succeeds and becomes the root",
          t.insert(course("C500")) && t.getCount() == 1 && t.height() == 1 && compareCodes(t.getRoot()->data.code, "C500") == 0);
    check("I2  find the root with 1 comparison", t.find("C500", &comparisons) != nullptr && comparisons == 1);
    check("I3  a duplicate code is refused", !t.insert(course("C500")) && t.getCount() == 1);
    check("I4  a duplicate that differs only in case is refused", !t.insert(course("c500")) && t.getCount() == 1);
    check("I5  invalid courses are refused",
          !t.insert(makeCourse("", "N", 3, "D", "P")) && !t.insert(makeCourse("X1", "N", 9, "D", "P")) && t.getCount() == 1);

    CourseTree s;
    buildSmallTree(s);
    check("I6  seven inserts give count 7, height 3, valid BST", s.getCount() == 7 && s.height() == 3 && s.isValidBst());
    check("I7  inorder is sorted: C100 C300 C400 C500 C600 C800 C900", inorderOf(s) == "C100 C300 C400 C500 C600 C800 C900");
    check("I8  preorder: C500 C300 C100 C400 C800 C600 C900", preorderOf(s) == "C500 C300 C100 C400 C800 C600 C900");
    check("I9  postorder: C100 C400 C300 C600 C900 C800 C500", postorderOf(s) == "C100 C400 C300 C600 C900 C800 C500");
    check("I10 level order: C500 C300 C800 C100 C400 C600 C900", levelorderOf(s) == "C500 C300 C800 C100 C400 C600 C900");

    check("I11 find counts comparisons down the path: C500 -> 1, C300 -> 2, C400 -> 3, C900 -> 3",
          s.find("C500", &comparisons) && comparisons == 1 && s.find("C300", &comparisons) && comparisons == 2 &&
          s.find("C400", &comparisons) && comparisons == 3 && s.find("C900", &comparisons) && comparisons == 3);
    check("I12 missing codes: C450 -> 3 comparisons, C050 -> 3, C950 -> 3",
          s.find("C450", &comparisons) == nullptr && comparisons == 3 && s.find("C050", &comparisons) == nullptr && comparisons == 3 &&
          s.find("C950", &comparisons) == nullptr && comparisons == 3);
    check("I13 find ignores case", s.find("c400") != nullptr && compareCodes(s.find("c400")->code, "C400") == 0);
    check("I14 find without the comparison counter works", s.find("C600") != nullptr);
    check("I15 findMin is C100 and findMax is C900", compareCodes(s.findMin()->code, "C100") == 0 && compareCodes(s.findMax()->code, "C900") == 0);

    Course* found = s.find("C300");
    found->creditHours = 5;
    check("I16 the pointer from find lets you edit the stored course", s.find("C300")->creditHours == 5);

    check("I17 an inserted code smaller than everything becomes the new minimum",
          s.insert(course("C001")) && compareCodes(s.findMin()->code, "C001") == 0 && s.getCount() == 8 && s.isValidBst());
    check("I18 an inserted code larger than everything becomes the new maximum",
          s.insert(course("C999")) && compareCodes(s.findMax()->code, "C999") == 0 && s.getCount() == 9 && s.isValidBst());

    s.clear();
    check("I19 clear empties the tree", s.isEmpty() && s.getCount() == 0 && s.height() == 0 && s.find("C500") == nullptr);
    check("I20 the tree works normally after clear", s.insert(course("C700")) && s.getCount() == 1 && s.find("C700") != nullptr);
}

// ---------------------------------------------------------------------------
static void testDelete() {
    section("Delete: leaf, one child, two children, root");

    { // leaf
        CourseTree t;
        buildSmallTree(t);
        Course removed;
        check("D1  delete a leaf (C100) returns true and the removed course",
              t.remove("C100", &removed) && compareCodes(removed.code, "C100") == 0 && t.getCount() == 6);
        check("D2  the leaf is gone, the rest is intact and still a valid BST",
              t.find("C100") == nullptr && inorderOf(t) == "C300 C400 C500 C600 C800 C900" && t.isValidBst());
        check("D3  after the leaf is gone, C300 has only a right child; shape: C500 C300 C400 C800 C600 C900",
              preorderOf(t) == "C500 C300 C400 C800 C600 C900");

        // one child (C300 now has only the right child C400)
        check("D4  delete a node with one child (C300): its child takes its place",
              t.remove("C300") && preorderOf(t) == "C500 C400 C800 C600 C900" && t.getCount() == 5 && t.isValidBst());
    }

    { // only a left child
        CourseTree t;
        t.insert(course("C500"));
        t.insert(course("C300"));
        t.insert(course("C100"));      // C500 -> left C300 -> left C100
        check("D5  delete a node with only a LEFT child (C300)", t.remove("C300") && preorderOf(t) == "C500 C100" && t.isValidBst());
        check("D6  delete the root when it has only a left child", t.remove("C500") && preorderOf(t) == "C100" && t.getCount() == 1);
    }

    { // only a right child at the root
        CourseTree t;
        t.insert(course("C500"));
        t.insert(course("C700"));
        t.insert(course("C900"));
        check("D7  delete the root when it has only a right child", t.remove("C500") && preorderOf(t) == "C700 C900" && t.isValidBst());
    }

    { // two children
        CourseTree t;
        buildSmallTree(t);
        check("D8  delete a node with two children (C800): its inorder successor C900 takes its place",
              t.remove("C800") && preorderOf(t) == "C500 C300 C100 C400 C900 C600" && t.getCount() == 6 && t.isValidBst());
        check("D9  inorder is still sorted without C800", inorderOf(t) == "C100 C300 C400 C500 C600 C900");
        check("D10 delete the root (two children): the successor C600 becomes the root",
              t.remove("C500") && compareCodes(t.getRoot()->data.code, "C600") == 0 && preorderOf(t) == "C600 C300 C100 C400 C900" &&
              t.isValidBst() && t.getCount() == 5);
        check("D11 delete the remaining nodes one by one: tree stays valid and ends empty",
              t.remove("C100") && t.isValidBst() && t.remove("C400") && t.isValidBst() && t.remove("C300") && t.isValidBst() &&
              t.remove("C900") && t.isValidBst() && t.remove("C600") && t.isEmpty() && t.getRoot() == nullptr && t.height() == 0);
    }

    { // successor that itself has a right child
        CourseTree t;
        const char* codes[] = {"C500", "C300", "C800", "C600", "C700", "C650"};
        for (int i = 0; i < 6; i++) t.insert(course(codes[i]));
        check("D12 setup: preorder C500 C300 C800 C600 C700 C650", preorderOf(t) == "C500 C300 C800 C600 C700 C650");
        check("D13 delete the root: successor C600 has a right child (C700 subtree) which moves up",
              t.remove("C500") && preorderOf(t) == "C600 C300 C800 C700 C650" && inorderOf(t) == "C300 C600 C650 C700 C800" &&
              t.isValidBst() && t.getCount() == 5);
    }

    { // misc
        CourseTree t;
        buildSmallTree(t);
        check("D14 delete a missing code returns false and changes nothing", !t.remove("C777") && t.getCount() == 7 && t.isValidBst());
        check("D15 delete ignores case", t.remove("c400") && t.find("C400") == nullptr && t.getCount() == 6);
        check("D16 deleting the same code twice: the second time returns false", !t.remove("C400") && t.getCount() == 6);
        Course removed;
        CourseTree one;
        one.insert(makeCourse("ONLY1", "Only Course", 4, "D", "P"));
        check("D17 delete the only course: tree becomes empty and the course is returned",
              one.remove("ONLY1", &removed) && one.isEmpty() && removed.creditHours == 4 && compareCodes(removed.name, "Only Course") == 0);
        check("D18 remove without an output pointer works", t.remove("C300") && t.getCount() == 5);
    }

    { // sample catalog
        CourseTree t;
        t.loadSampleCourses();
        check("D19 sample: delete CS301 (two children): successor CS302 takes its place",
              t.remove("CS301") && t.getCount() == 17 && t.isValidBst() &&
              preorderOf(t) == "CS201 CS102 CS101 EE201 CS302 CS202 EE101 CS401 MT101 MG201 EE301 EE202 MG101 SE201 MT201 MT102 SE301");
        CourseTree u;
        u.loadSampleCourses();
        check("D20 sample: delete the root CS201: successor CS202 becomes the root",
              u.remove("CS201") && compareCodes(u.getRoot()->data.code, "CS202") == 0 && u.isValidBst() && u.getCount() == 17 &&
              preorderOf(u) == "CS202 CS102 CS101 EE201 CS301 EE101 CS401 CS302 MT101 MG201 EE301 EE202 MG101 SE201 MT201 MT102 SE301");
    }
}

// ---------------------------------------------------------------------------
static void testSampleCatalog() {
    section("Sample catalog: 18 courses");
    CourseTree t;
    check("S1  loadSampleCourses adds 18 courses", t.loadSampleCourses() == 18 && t.getCount() == 18);
    check("S2  loading again adds nothing (all codes exist)", t.loadSampleCourses() == 0 && t.getCount() == 18);
    check("S3  the tree is a valid BST with root CS201", t.isValidBst() && compareCodes(t.getRoot()->data.code, "CS201") == 0);
    check("S4  inorder gives all 18 codes sorted",
          inorderOf(t) == "CS101 CS102 CS201 CS202 CS301 CS302 CS401 EE101 EE201 EE202 EE301 MG101 MG201 MT101 MT102 MT201 SE201 SE301");
    check("S5  preorder",
          preorderOf(t) == "CS201 CS102 CS101 EE201 CS301 CS202 EE101 CS401 CS302 MT101 MG201 EE301 EE202 MG101 SE201 MT201 MT102 SE301");
    check("S6  postorder",
          postorderOf(t) == "CS101 CS102 CS202 CS302 CS401 EE101 CS301 EE202 MG101 EE301 MG201 MT102 MT201 SE301 SE201 MT101 EE201 CS201");
    check("S7  level order",
          levelorderOf(t) == "CS201 CS102 EE201 CS101 CS301 MT101 CS202 EE101 MG201 SE201 CS401 EE301 MT201 SE301 CS302 EE202 MG101 MT102");
    check("S8  the tree has 6 levels (the minimum possible for 18 courses is 5)", t.height() == 6);
    check("S9  findMin is CS101 and findMax is SE301", compareCodes(t.findMin()->code, "CS101") == 0 && compareCodes(t.findMax()->code, "SE301") == 0);

    int comparisons = 0;
    check("S10 find CS201 (root) costs 1 comparison; MT102 and CS302 (deepest) cost 6",
          t.find("CS201", &comparisons) && comparisons == 1 && t.find("MT102", &comparisons) && comparisons == 6 &&
          t.find("CS302", &comparisons) && comparisons == 6);
    check("S11 find returns the right details", t.find("CS201") != nullptr && t.find("CS201")->creditHours == 3 &&
          compareCodes(t.find("CS201")->name, "Data Structures") == 0 && compareCodes(t.find("EE101")->department, "Electrical Engineering") == 0);
    check("S12 a code that is not in the catalog is not found", t.find("PH101") == nullptr);

    string in = capture([&]() { t.displayInorder(); });
    check("S13 displayInorder prints a heading, a table header, every course and the total",
          contains(in, "INORDER") && contains(in, "Course name") && contains(in, "Data Structures") && contains(in, "Total: 18 course(s)") &&
          in.find("CS101") < in.find("SE301"));
    check("S14 displayPreorder, displayPostorder and displayLevelOrder print their headings and totals",
          contains(capture([&]() { t.displayPreorder(); }), "PREORDER") && contains(capture([&]() { t.displayPostorder(); }), "POSTORDER") &&
          contains(capture([&]() { t.displayLevelOrder(); }), "LEVEL ORDER") &&
          contains(capture([&]() { t.displayPostorder(); }), "Total: 18 course(s)"));

    string shape = capture([&]() { t.displayShape(); });
    int lines = 0;
    for (size_t i = 0; i < shape.size(); i++) if (shape[i] == '\n') lines++;
    check("S15 displayShape prints one line per course, with the root unindented", lines == 18 && contains(shape, "\nCS201\n"));
    check("S16 displayShape prints the largest code first, indented 4 levels (24 spaces)",
          shape.substr(0, 30) == string(24, ' ') + "SE301\n");
}

// ---------------------------------------------------------------------------
static void testStress() {
    section("Many courses: random order, sorted order, random deletions");

    Random rng(31415u);
    DynamicArray<int> ids;
    generateUniqueIds(ids, 300, 1000, 9999, rng);

    CourseTree t;
    bool allInserted = true;
    for (int i = 0; i < ids.getSize(); i++) {
        char digits[12];
        intToStr(ids[i], digits);
        char code[8] = "C";
        appendBounded(code, digits, 8);
        if (!t.insert(course(code))) allInserted = false;
    }
    check("X1  300 random codes are all inserted and the tree is a valid BST", allInserted && t.getCount() == 300 && t.isValidBst());

    DynamicArray<Course> sortedOut;
    t.collectInorder(sortedOut);
    bool inorderSorted = (sortedOut.getSize() == 300);
    for (int i = 1; i < sortedOut.getSize(); i++) if (compareCodes(sortedOut[i - 1].code, sortedOut[i].code) >= 0) inorderSorted = false;
    check("X2  inorder of 300 random courses is strictly ascending", inorderSorted);
    check("X3  random insertion order keeps the tree shallow (height under 40 for 300 courses)", t.height() < 40);

    DynamicArray<Course> level;
    t.collectLevelOrder(level);
    check("X4  level order and the other traversals each return all 300 courses",
          level.getSize() == 300 && preorderOf(t).size() == postorderOf(t).size());

    // Delete every second course (in the random order of insertion); check after each deletion.
    bool deletionsOk = true;
    int expectedCount = 300;
    for (int i = 0; i < ids.getSize(); i += 2) {
        char digits[12];
        intToStr(ids[i], digits);
        char code[8] = "C";
        appendBounded(code, digits, 8);
        if (!t.remove(code)) deletionsOk = false;
        expectedCount--;
        if (t.getCount() != expectedCount || !t.isValidBst() || t.find(code) != nullptr) deletionsOk = false;
    }
    check("X5  150 random deletions: count, ordering rule and 'not found afterwards' hold after every single one", deletionsOk && t.getCount() == 150);

    bool remainingFound = true;
    for (int i = 1; i < ids.getSize(); i += 2) {
        char digits[12];
        intToStr(ids[i], digits);
        char code[8] = "C";
        appendBounded(code, digits, 8);
        if (t.find(code) == nullptr) remainingFound = false;
    }
    check("X6  all 150 courses that were not deleted are still found", remainingFound);

    t.collectInorder(sortedOut);
    inorderSorted = (sortedOut.getSize() == 150);
    for (int i = 1; i < sortedOut.getSize(); i++) if (compareCodes(sortedOut[i - 1].code, sortedOut[i].code) >= 0) inorderSorted = false;
    check("X7  inorder of the remaining 150 is still strictly ascending", inorderSorted);

    bool allGone = true;
    for (int i = 1; i < ids.getSize(); i += 2) {
        char digits[12];
        intToStr(ids[i], digits);
        char code[8] = "C";
        appendBounded(code, digits, 8);
        if (!t.remove(code) || !t.isValidBst()) allGone = false;
    }
    check("X8  deleting the remaining 150 leaves an empty, valid tree", allGone && t.isEmpty() && t.height() == 0);

    // Worst case: already sorted input turns the tree into a list.
    CourseTree up, down;
    for (int i = 1; i <= 200; i++) {
        char digits[12];
        intToStr(1000 + i, digits);
        char codeUp[8] = "C";
        appendBounded(codeUp, digits, 8);
        up.insert(course(codeUp));
        char digitsDown[12];
        intToStr(2000 - i, digitsDown);
        char codeDown[8] = "C";
        appendBounded(codeDown, digitsDown, 8);
        down.insert(course(codeDown));
    }
    int comparisons = 0;
    check("X9  200 codes inserted in ascending order give height 200 (a list), and find of the last one costs 200",
          up.height() == 200 && up.isValidBst() && up.find("C1200", &comparisons) != nullptr && comparisons == 200);
    check("X10 200 codes inserted in descending order also give height 200", down.height() == 200 && down.isValidBst());
    check("X11 the same kind of data in random order is far shallower than 200", t.height() == 0 && up.height() > 5 * 20);
}

// ---------------------------------------------------------------------------
static void testHierarchy() {
    section("Department -> Program -> Course hierarchy");

    CourseTree t;
    t.loadSampleCourses();
    CourseHierarchy h;
    h.build(t);

    check("H1  the sample catalog has 4 departments, 5 programs and 18 courses",
          h.getDepartmentCount() == 4 && h.getProgramCount() == 5 && h.getCourseCount() == 18);

    const char* expected =
        "University Course Catalog\n"
        "  Department: Computer Science\n"
        "    Program: BSCS\n"
        "      CS101  Programming Fundamentals (3 credit hours)\n"
        "      CS102  Object Oriented Programming (3 credit hours)\n"
        "      CS201  Data Structures (3 credit hours)\n"
        "      CS202  Database Systems (3 credit hours)\n"
        "      CS301  Operating Systems (3 credit hours)\n"
        "      CS302  Computer Networks (3 credit hours)\n"
        "      CS401  Artificial Intelligence (3 credit hours)\n"
        "    Program: BSSE\n"
        "      SE201  Software Requirements Engineering (3 credit hours)\n"
        "      SE301  Software Design and Architecture (3 credit hours)\n"
        "  Department: Electrical Engineering\n"
        "    Program: BEE\n"
        "      EE101  Circuit Analysis (4 credit hours)\n"
        "      EE201  Digital Logic Design (3 credit hours)\n"
        "      EE202  Electronics (4 credit hours)\n"
        "      EE301  Signals and Systems (3 credit hours)\n"
        "  Department: Management Sciences\n"
        "    Program: BBA\n"
        "      MG101  Introduction to Business (3 credit hours)\n"
        "      MG201  Principles of Marketing (3 credit hours)\n"
        "  Department: Mathematics\n"
        "    Program: BS Mathematics\n"
        "      MT101  Calculus I (3 credit hours)\n"
        "      MT102  Linear Algebra (3 credit hours)\n"
        "      MT201  Probability and Statistics (3 credit hours)\n";
    check("H2  display prints the exact hierarchy: departments and programs alphabetical, courses in code order, indented by level",
          capture([&]() { h.display(); }) == string(expected));

    h.build(t);
    check("H3  building again does not duplicate anything", h.getDepartmentCount() == 4 && h.getProgramCount() == 5 && h.getCourseCount() == 18);

    t.remove("MG101");
    t.remove("MG201");
    h.build(t);
    check("H4  after removing both BBA courses and rebuilding: 3 departments, 4 programs, 16 courses",
          h.getDepartmentCount() == 3 && h.getProgramCount() == 4 && h.getCourseCount() == 16);
    check("H5  the empty department no longer appears", !contains(capture([&]() { h.display(); }), "Management Sciences"));

    CourseTree empty;
    CourseHierarchy he;
    check("H6  a hierarchy that was never built has zero counts", he.getDepartmentCount() == 0 && he.getProgramCount() == 0 && he.getCourseCount() == 0);
    check("H7  displaying a hierarchy that was never built says there are no courses",
          contains(capture([&]() { he.display(); }), "(no courses in the catalog)"));
    he.build(empty);
    check("H8  building from an empty catalog gives zero counts and the same message",
          he.getCourseCount() == 0 && contains(capture([&]() { he.display(); }), "(no courses in the catalog)"));
    h.clear();
    check("H9  clear empties the hierarchy", h.getCourseCount() == 0 && contains(capture([&]() { h.display(); }), "(no courses in the catalog)"));

    // Grouping ignores case; programs sort alphabetically whatever order they arrive in.
    CourseTree mixed;
    mixed.insert(makeCourse("A100", "First", 3, "computer science", "bscs"));
    mixed.insert(makeCourse("A200", "Second", 3, "COMPUTER SCIENCE", "BSCS"));
    mixed.insert(makeCourse("A300", "Third", 1, "Computer Science", "Zeta"));
    mixed.insert(makeCourse("A400", "Fourth", 3, "Computer Science", "Alpha"));
    CourseHierarchy hm;
    hm.build(mixed);
    check("H10 'computer science', 'COMPUTER SCIENCE' and 'Computer Science' are one department; 'bscs' and 'BSCS' are one program",
          hm.getDepartmentCount() == 1 && hm.getProgramCount() == 3 && hm.getCourseCount() == 4);
    string text = capture([&]() { hm.display(); });
    check("H11 programs appear alphabetically: Alpha, then bscs, then Zeta",
          text.find("Program: Alpha") < text.find("Program: bscs") && text.find("Program: bscs") < text.find("Program: Zeta"));
    check("H12 the department and program keep the spelling of the first course that created them",
          contains(text, "Department: computer science") && !contains(text, "Department: COMPUTER SCIENCE"));
    check("H13 a 1-credit course says 'credit hour' (singular)", contains(text, "A300  Third (1 credit hour)"));
    check("H14 courses inside a program are in code order", text.find("A100") < text.find("A200"));

    // Many programs under many departments
    CourseTree big;
    for (int d = 0; d < 6; d++) {
        for (int p = 0; p < 4; p++) {
            for (int c = 0; c < 5; c++) {
                char code[CODE_LEN] = "X";
                char digits[12];
                intToStr(d * 100 + p * 10 + c + 1000, digits);
                appendBounded(code, digits, CODE_LEN);
                char dept[DEPT_LEN] = "Dept";
                char prog[PROGRAM_LEN] = "Prog";
                char dd[12], pp[12];
                intToStr(d, dd);
                intToStr(p, pp);
                appendBounded(dept, dd, DEPT_LEN);
                appendBounded(prog, pp, PROGRAM_LEN);
                big.insert(makeCourse(code, "N", 3, dept, prog));
            }
        }
    }
    CourseHierarchy hb;
    hb.build(big);
    check("H15 6 departments x 4 programs x 5 courses: counts 6, 24 (per department they repeat names), 120",
          hb.getDepartmentCount() == 6 && hb.getProgramCount() == 24 && hb.getCourseCount() == 120);
}

int main() {
    dsVerbose = false;   // some tests trigger errors on purpose; keep the output clean

    cout << "Testing bst.h" << endl;
    testCourseHelpers();
    testEmptyTree();
    testInsertAndFind();
    testDelete();
    testSampleCatalog();
    testStress();
    testHierarchy();

    cout << "\n-----------------------------------" << endl;
    cout << "Passed: " << passed << "   Failed: " << failed << endl;
    cout << (failed == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED") << endl;
    return failed == 0 ? 0 : 1;
}
