// =============================================================================
// test_undo_service.cpp : Test table for undo_redo.h and service_desk.h
//
// Build and run:
//   g++ -std=c++17 -Wall -Wextra -o test_us test_undo_service.cpp && ./test_us
//
// Each line prints PASS or FAIL; the exit code is 0 only if everything passed.
// (Test code may use <sstream> and <string>; the project modules do not.)
// =============================================================================
#include "undo_redo.h"
#include "test_data.h"
#include "service_desk.h"
#include "utils.h"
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

// Same records in the same order?
static bool sameRecords(const StudentRecords& a, const StudentRecords& b) {
    if (a.getCount() != b.getCount()) return false;
    for (int i = 0; i < a.getCount(); i++) {
        Student x = a.getList().get(i);
        Student y = b.getList().get(i);
        if (x.id != y.id || x.cgpa != y.cgpa || compareNames(x.name, y.name) != 0) return false;
    }
    return true;
}

// A store holding ids 1..n with simple names and CGPAs.
static void fillRecords(StudentRecords& r, int n) {
    for (int i = 1; i <= n; i++) {
        char digits[12];
        intToStr(i, digits);
        char name[14];
        name[0] = 'S';
        copyName(name + 1, digits);
        r.addStudent(makeStudent(i, name, 2.0f + (float)(i % 20) / 10.0f));
    }
}

// ---------------------------------------------------------------------------
// Undo / redo
// ---------------------------------------------------------------------------
static void testUndoRedoBasics() {
    section("Undo/redo: empty history and ADD");
    UndoRedoManager m;
    StudentRecords r;

    check("U1  a new manager has nothing to undo or redo",
          !m.canUndo() && !m.canRedo() && m.undoCount() == 0 && m.redoCount() == 0);
    check("U2  undo on an empty history returns false and changes nothing", !m.undo(r) && r.isEmpty());
    check("U3  redo on an empty history returns false and changes nothing", !m.redo(r) && r.isEmpty());
    Action peek;
    check("U4  peekUndo / peekRedo on empty history return false", !m.peekUndo(peek) && !m.peekRedo(peek));

    check("U5  addStudent through the manager succeeds and is recorded",
          m.addStudent(r, makeStudent(1001, "Ali", 3.0f)) && r.getCount() == 1 && m.undoCount() == 1 && !m.canRedo());
    check("U6  a duplicate ID is refused and nothing is recorded",
          !m.addStudent(r, makeStudent(1001, "Other", 2.0f)) && r.getCount() == 1 && m.undoCount() == 1);
    check("U7  an invalid record is refused and nothing is recorded",
          !m.addStudent(r, makeStudent(0, "Bad", 3.0f)) && !m.addStudent(r, makeStudent(5, "", 3.0f)) &&
          !m.addStudent(r, makeStudent(5, "Bad", 9.0f)) && m.undoCount() == 1 && r.getCount() == 1);

    Action undone;
    check("U8  undo of ADD removes the record and reports the action",
          m.undo(r, &undone) && r.isEmpty() && undone.type == ACTION_ADD && undone.after.id == 1001 &&
          m.undoCount() == 0 && m.redoCount() == 1);
    check("U9  redo of ADD brings the same record back",
          m.redo(r) && r.getCount() == 1 && r.findById(1001) != nullptr && r.findById(1001)->cgpa == 3.0f &&
          compareNames(r.findById(1001)->name, "Ali") == 0 && m.undoCount() == 1 && m.redoCount() == 0);
    check("U10 undo, redo, undo, redo repeatedly gives the same state",
          m.undo(r) && m.redo(r) && m.undo(r) && m.redo(r) && r.getCount() == 1 && r.indexOf(1001) == 0);
    check("U11 peekUndo shows the last action without removing it",
          m.peekUndo(peek) && peek.type == ACTION_ADD && peek.after.id == 1001 && m.undoCount() == 1);
}

static void testUndoRedoDelete() {
    section("Undo/redo: DELETE restores the record to its old position");
    UndoRedoManager m;
    StudentRecords r;
    fillRecords(r, 5);       // ids 1..5
    StudentRecords original = r;

    check("D1  deleting a missing id is refused and not recorded", !m.deleteStudent(r, 99) && m.undoCount() == 0 && r.getCount() == 5);

    check("D2  delete the middle record (id 3)", m.deleteStudent(r, 3) && r.getCount() == 4 && r.findById(3) == nullptr);
    check("D3  undo puts id 3 back at position 2", m.undo(r) && sameRecords(r, original) && r.indexOf(3) == 2);
    check("D4  redo deletes id 3 again", m.redo(r) && r.getCount() == 4 && r.findById(3) == nullptr);
    check("D5  undo again restores the full original list", m.undo(r) && sameRecords(r, original));

    check("D6  delete the first record (id 1), undo puts it back first",
          m.deleteStudent(r, 1) && r.indexOf(2) == 0 && m.undo(r) && sameRecords(r, original) && r.indexOf(1) == 0);
    check("D7  delete the last record (id 5), undo puts it back last",
          m.deleteStudent(r, 5) && r.getCount() == 4 && m.undo(r) && sameRecords(r, original) && r.indexOf(5) == 4);

    StudentRecords single;
    UndoRedoManager m2;
    single.addStudent(makeStudent(7, "Solo", 3.3f));
    check("D8  delete the only record, undo restores it, redo deletes it again",
          m2.deleteStudent(single, 7) && single.isEmpty() && m2.undo(single) && single.getCount() == 1 &&
          single.findById(7)->cgpa == 3.3f && m2.redo(single) && single.isEmpty());

    Action peek;
    m.deleteStudent(r, 4);
    check("D9  peekUndo shows DELETE with the removed record and its position",
          m.peekUndo(peek) && peek.type == ACTION_DELETE && peek.before.id == 4 && peek.index == 3);
}

static void testUndoRedoModify() {
    section("Undo/redo: MODIFY");
    UndoRedoManager m;
    StudentRecords r;
    r.addStudent(makeStudent(10, "Hina", 3.1f));
    r.addStudent(makeStudent(11, "Imran", 2.9f));

    check("M1  modifying a missing id is refused and not recorded", !m.modifyStudent(r, 99, "X", 3.0f) && m.undoCount() == 0);
    check("M2  an invalid new CGPA is refused, record unchanged, nothing recorded",
          !m.modifyStudent(r, 10, "Hina K", 4.5f) && compareNames(r.findById(10)->name, "Hina") == 0 &&
          r.findById(10)->cgpa == 3.1f && m.undoCount() == 0);
    check("M3  an empty new name is refused and nothing is recorded", !m.modifyStudent(r, 10, "", 3.0f) && m.undoCount() == 0);

    check("M4  modify changes name and CGPA and is recorded",
          m.modifyStudent(r, 10, "Hina Khan", 3.9f) && compareNames(r.findById(10)->name, "Hina Khan") == 0 &&
          r.findById(10)->cgpa == 3.9f && m.undoCount() == 1);
    Action undone;
    check("M5  undo restores the old name and CGPA",
          m.undo(r, &undone) && compareNames(r.findById(10)->name, "Hina") == 0 && r.findById(10)->cgpa == 3.1f &&
          undone.type == ACTION_MODIFY);
    check("M6  redo applies the new values again",
          m.redo(r) && compareNames(r.findById(10)->name, "Hina Khan") == 0 && r.findById(10)->cgpa == 3.9f);
    check("M7  the record keeps its position through modify, undo and redo", r.indexOf(10) == 0 && r.indexOf(11) == 1);

    Action peek;
    check("M8  peekUndo shows MODIFY with before and after",
          m.peekUndo(peek) && peek.type == ACTION_MODIFY && compareNames(peek.before.name, "Hina") == 0 &&
          compareNames(peek.after.name, "Hina Khan") == 0);

    check("M9  modify with the same values still works and can be undone",
          m.modifyStudent(r, 11, "Imran", 2.9f) && m.undo(r) && r.findById(11)->cgpa == 2.9f);
}

static void testRedoClearing() {
    section("Undo/redo: a new edit clears the redo history");
    UndoRedoManager m;
    StudentRecords r;
    m.addStudent(r, makeStudent(1, "A", 3.0f));
    m.addStudent(r, makeStudent(2, "B", 3.0f));
    m.undo(r);
    check("R1  after one undo there is one redo available", m.canRedo() && m.redoCount() == 1);
    m.addStudent(r, makeStudent(3, "C", 3.0f));
    check("R2  a new edit empties the redo stack", !m.canRedo() && m.redoCount() == 0);
    check("R3  redo now returns false and changes nothing", !m.redo(r) && r.getCount() == 2 && r.findById(2) == nullptr);

    m.undo(r);
    check("R4  a refused edit does NOT clear the redo stack", m.canRedo() && !m.addStudent(r, makeStudent(1, "Dup", 3.0f)) && m.canRedo());
    m.modifyStudent(r, 1, "A2", 3.5f);
    check("R5  a modify also clears the redo stack", !m.canRedo());
    m.undo(r);
    m.deleteStudent(r, 1);
    check("R6  a delete also clears the redo stack", !m.canRedo());

    m.clearHistory();
    check("R7  clearHistory empties both stacks", !m.canUndo() && !m.canRedo() && m.undoCount() == 0 && m.redoCount() == 0);
    check("R8  undo after clearHistory returns false", !m.undo(r));
}

static void testUndoRedoSequences() {
    section("Undo/redo: long mixed sequences");
    UndoRedoManager m;
    StudentRecords r;
    fillRecords(r, 5);
    r.deleteStudent(4);                 // gaps in the ids, as in real data
    StudentRecords initial = r;

    m.addStudent(r, makeStudent(21, "New21", 3.1f));
    m.deleteStudent(r, 2);
    m.modifyStudent(r, 3, "Three", 3.7f);
    m.addStudent(r, makeStudent(22, "New22", 2.2f));
    m.deleteStudent(r, 21);
    m.modifyStudent(r, 22, "New22b", 2.8f);
    m.deleteStudent(r, 5);
    m.addStudent(r, makeStudent(23, "New23", 3.3f));
    StudentRecords finalState = r;
    check("S1  eight edits are all recorded", m.undoCount() == 8 && m.redoCount() == 0);

    bool allUndone = true;
    for (int i = 0; i < 8; i++) if (!m.undo(r)) allUndone = false;
    check("S2  undoing all eight edits gives back the initial list exactly", allUndone && sameRecords(r, initial) && !m.canUndo() && m.redoCount() == 8);
    check("S3  one more undo returns false", !m.undo(r) && sameRecords(r, initial));

    bool allRedone = true;
    for (int i = 0; i < 8; i++) if (!m.redo(r)) allRedone = false;
    check("S4  redoing all eight edits gives the final list exactly", allRedone && sameRecords(r, finalState) && m.undoCount() == 8 && !m.canRedo());
    check("S5  one more redo returns false", !m.redo(r) && sameRecords(r, finalState));

    m.undo(r); m.undo(r); m.undo(r);
    m.redo(r); m.redo(r); m.redo(r);
    check("S6  undo 3 then redo 3 returns to the final list", sameRecords(r, finalState));

    // Undo three, then edit: the three undone edits are gone for good.
    m.undo(r); m.undo(r); m.undo(r);
    m.addStudent(r, makeStudent(99, "Branch", 3.0f));
    check("S7  editing after undoing discards the undone edits", !m.canRedo() && m.undoCount() == 6);
    while (m.undo(r)) {}
    check("S8  undoing everything after the branch gives the initial list again", sameRecords(r, initial));

    // Sample data integration
    StudentRecords sample;
    loadLegacyTestRecords(sample);
    StudentRecords sampleCopy = sample;
    UndoRedoManager sm;
    sm.deleteStudent(sample, 4821);            // first record
    sm.modifyStudent(sample, 1307, "Ayesha K", 3.99f);
    sm.addStudent(sample, makeStudent(5555, "Newcomer", 3.5f));
    sm.deleteStudent(sample, 1675);            // last original record
    sm.undo(sample); sm.undo(sample); sm.undo(sample); sm.undo(sample);
    check("S9  four edits on the 40 sample records are fully undone", sameRecords(sample, sampleCopy));

    // 1000 edits
    StudentRecords big;
    UndoRedoManager bm;
    bool ok = true;
    for (int i = 1; i <= 1000; i++) {
        if (!bm.addStudent(big, makeStudent(i, "Bulk", 3.0f))) ok = false;
    }
    check("S10 1000 adds are all recorded", ok && big.getCount() == 1000 && bm.undoCount() == 1000);
    int undoneCount = 0;
    while (bm.undo(big)) undoneCount++;
    check("S11 1000 undos empty the store", undoneCount == 1000 && big.isEmpty() && bm.redoCount() == 1000);
    int redoneCount = 0;
    while (bm.redo(big)) redoneCount++;
    check("S12 1000 redos restore every record in the original order",
          redoneCount == 1000 && big.getCount() == 1000 && big.indexOf(1) == 0 && big.indexOf(500) == 499 && big.indexOf(1000) == 999);
}

static void testUndoRedoOutOfSync() {
    section("Undo/redo: the list was changed behind the manager's back");
    UndoRedoManager m;
    StudentRecords r;
    m.addStudent(r, makeStudent(1, "A", 3.0f));
    r.deleteStudent(1);   // removed directly, not through the manager
    check("O1  undo of ADD fails cleanly when the record is already gone; the action stays on the stack",
          !m.undo(r) && m.undoCount() == 1 && m.redoCount() == 0 && r.isEmpty());

    UndoRedoManager m2;
    StudentRecords r2;
    r2.addStudent(makeStudent(5, "Five", 3.0f));
    m2.deleteStudent(r2, 5);
    r2.addStudent(makeStudent(5, "Imposter", 2.0f));   // same id added directly
    check("O2  undo of DELETE fails cleanly when the id is already in use; nothing is overwritten",
          !m2.undo(r2) && m2.undoCount() == 1 && compareNames(r2.findById(5)->name, "Imposter") == 0);

    UndoRedoManager m3;
    StudentRecords r3;
    m3.addStudent(r3, makeStudent(8, "Eight", 3.0f));
    m3.undo(r3);
    r3.addStudent(makeStudent(8, "Taken", 2.0f));
    check("O3  redo of ADD fails cleanly when the id was taken meanwhile; the action stays on the redo stack",
          !m3.redo(r3) && m3.redoCount() == 1 && compareNames(r3.findById(8)->name, "Taken") == 0);

    UndoRedoManager m4;
    StudentRecords r4;
    r4.addStudent(makeStudent(3, "Three", 3.0f));
    m4.modifyStudent(r4, 3, "Three B", 3.5f);
    r4.deleteStudent(3);
    check("O4  undo of MODIFY fails cleanly when the record is gone", !m4.undo(r4) && m4.undoCount() == 1);
}

static void testActionText() {
    section("Action text");
    UndoRedoManager m;
    StudentRecords r;
    Action a;
    m.addStudent(r, makeStudent(1001, "Ali", 3.0f));
    m.peekUndo(a);
    check("T1  ADD prints as 'ADD: id | name | cgpa'", capture([&]() { cout << a; }) == "ADD: 1001 | Ali | 3.00");
    m.modifyStudent(r, 1001, "Ali Khan", 3.5f);
    m.peekUndo(a);
    check("T2  MODIFY prints before and after",
          capture([&]() { cout << a; }) == "MODIFY: 1001 | Ali | 3.00 -> 1001 | Ali Khan | 3.50");
    m.deleteStudent(r, 1001);
    m.peekUndo(a);
    check("T3  DELETE prints the record and its position",
          capture([&]() { cout << a; }) == "DELETE: 1001 | Ali Khan | 3.50 (position 0)");
    check("T4  actionTypeName covers all three types",
          string(actionTypeName(ACTION_ADD)) == "ADD" && string(actionTypeName(ACTION_DELETE)) == "DELETE" &&
          string(actionTypeName(ACTION_MODIFY)) == "MODIFY");
}

// ---------------------------------------------------------------------------
// Service desk
// ---------------------------------------------------------------------------
static void testServiceDesk() {
    section("Service desk queue");
    ServiceDesk d;
    ServiceRequest req;

    check("Q1  a new desk is empty", d.isEmpty() && d.getPendingCount() == 0 && d.getServedCount() == 0);
    check("Q2  serveNext on an empty desk returns false", !d.serveNext(&req) && d.getServedCount() == 0);
    check("Q3  peekNext on an empty desk returns false", !d.peekNext(req));
    check("Q4  displayPending on an empty desk says so", contains(capture([&]() { d.displayPending(); }), "No pending requests."));

    check("Q5  the first request gets number 1", d.submitRequest(1001, "Transcript request", PRIORITY_NORMAL) == 1);
    check("Q6  the next requests get 2 and 3", d.submitRequest(1002, "Fee challan", PRIORITY_HIGH) == 2 &&
                                               d.submitRequest(1003, "ID card replacement", PRIORITY_LOW) == 3);
    check("Q7  three requests are pending", d.getPendingCount() == 3 && !d.isEmpty());

    check("Q8  peekNext shows request 1 without removing it", d.peekNext(req) && req.requestId == 1 && req.studentId == 1001 &&
                                                              d.getPendingCount() == 3);
    check("Q9  serveNext serves in submission order (FIFO), not by priority",
          d.serveNext(&req) && req.requestId == 1 && d.serveNext(&req) && req.requestId == 2 && req.priority == PRIORITY_HIGH &&
          d.getPendingCount() == 1);
    check("Q10 the served counter counts served requests", d.getServedCount() == 2);
    check("Q11 serving the last request empties the desk", d.serveNext(&req) && req.requestId == 3 && d.isEmpty() && d.getServedCount() == 3);
    check("Q12 serveNext on the emptied desk returns false", !d.serveNext());
    check("Q13 serveNext works without an output argument", d.submitRequest(1, "Anything") > 0 && d.serveNext());

    int before = d.getPendingCount();
    check("Q14 student id 0 is refused", d.submitRequest(0, "Text", 2) == -1);
    check("Q15 negative student id is refused", d.submitRequest(-4, "Text", 2) == -1);
    check("Q16 empty description is refused", d.submitRequest(5, "", 2) == -1);
    check("Q17 null description is refused", d.submitRequest(5, nullptr, 2) == -1);
    check("Q18 priority 0 and 4 are refused", d.submitRequest(5, "Text", 0) == -1 && d.submitRequest(5, "Text", 4) == -1);
    check("Q19 refused requests are not queued and use no request number",
          d.getPendingCount() == before && d.submitRequest(5, "Valid", 2) == 5);
    d.clearPending();

    // Priority must never change the order
    d.submitRequest(1, "low first", PRIORITY_LOW);
    d.submitRequest(2, "high second", PRIORITY_HIGH);
    d.submitRequest(3, "normal third", PRIORITY_NORMAL);
    ServiceRequest a, b, c;
    d.serveNext(&a); d.serveNext(&b); d.serveNext(&c);
    check("Q20 low, high, normal priority requests are still served in the order submitted",
          a.studentId == 1 && b.studentId == 2 && c.studentId == 3);

    // Listing
    d.clearPending();
    d.submitRequest(2001, "Course withdrawal", PRIORITY_HIGH);
    d.submitRequest(2002, "Hostel complaint", PRIORITY_LOW);
    string listing = capture([&]() { d.displayPending(); });
    check("Q21 displayPending shows headings, both requests in order, priorities and a total",
          contains(listing, "Req#") && contains(listing, "Student") && contains(listing, "Priority") &&
          contains(listing, "Course withdrawal") && contains(listing, "Hostel complaint") &&
          contains(listing, "High") && contains(listing, "Low") && contains(listing, "Pending: 2 request(s)") &&
          listing.find("Course withdrawal") < listing.find("Hostel complaint"));
    check("Q22 displayPending does not remove anything", d.getPendingCount() == 2);

    // Request numbers are never reused
    int lastBefore = d.submitRequest(2003, "Another", 2);
    d.clearPending();
    int afterClear = d.submitRequest(2004, "After clear", 2);
    check("Q23 request numbers keep increasing after clearPending (never reused)", afterClear == lastBefore + 1);
    check("Q24 clearPending empties the desk", (d.clearPending(), d.isEmpty()));

    // Truncation
    d.clearPending();
    string longText(250, 'q');
    d.submitRequest(1, longText.c_str(), 2);
    d.peekNext(req);
    int len = 0;
    while (req.description[len] != '\0') len++;
    check("Q25 a 250-character description is cut to 99 characters", len == 99);

    // Interleaved use and volume
    ServiceDesk e;
    e.submitRequest(1, "one"); e.submitRequest(2, "two");
    ServiceRequest s1, s2, s3;
    e.serveNext(&s1);
    e.submitRequest(3, "three");
    e.serveNext(&s2);
    e.serveNext(&s3);
    check("Q26 interleaved submit and serve keeps FIFO order", s1.studentId == 1 && s2.studentId == 2 && s3.studentId == 3 && e.isEmpty());

    ServiceDesk big;
    for (int i = 1; i <= 1000; i++) big.submitRequest(i, "bulk", 2);
    bool fifo = (big.getPendingCount() == 1000);
    for (int i = 1; i <= 1000 && fifo; i++) {
        ServiceRequest x;
        fifo = big.serveNext(&x) && x.requestId == i && x.studentId == i;
    }
    check("Q27 1000 requests come back in exactly the order submitted", fifo && big.isEmpty() && big.getServedCount() == 1000);

    check("Q28 priorityName gives Low, Normal, High",
          string(priorityName(PRIORITY_LOW)) == "Low" && string(priorityName(PRIORITY_NORMAL)) == "Normal" &&
          string(priorityName(PRIORITY_HIGH)) == "High");
}

int main() {
    dsVerbose = false;   // some tests trigger errors on purpose; keep the output clean

    cout << "Testing undo_redo.h and service_desk.h" << endl;
    testUndoRedoBasics();
    testUndoRedoDelete();
    testUndoRedoModify();
    testRedoClearing();
    testUndoRedoSequences();
    testUndoRedoOutOfSync();
    testActionText();
    testServiceDesk();

    cout << "\n-----------------------------------" << endl;
    cout << "Passed: " << passed << "   Failed: " << failed << endl;
    cout << (failed == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED") << endl;
    return failed == 0 ? 0 : 1;
}
