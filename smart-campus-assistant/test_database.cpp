// =============================================================================
// test_database.cpp : Test table for database.h (one database for the whole project)
//
// Build and run:
//   g++ -std=c++17 -Wall -Wextra -o test_db test_database.cpp && ./test_db
//
// Each line prints PASS or FAIL; the exit code is 0 only if everything passed.
// The file tests write a small file called test_students.db and delete it again.
// =============================================================================
#include "database.h"
#include "test_data.h"
#include "utils.h"
#include <cstdio>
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

static const char* TEST_FILE = "test_students.db";

// Is the ID in the list AND in the hash index?
static bool inList(StudentDatabase& db, int id) { return db.records().findById(id) != nullptr; }
static bool inIndex(StudentDatabase& db, int id) { return db.index().search(id); }

static void testSampleAndIndex() {
    section("Start-up and the ID index");
    StudentDatabase db;                 // no file: memory only
    check("D01 a new database has no file and is empty", !db.hasFile() && db.getCount() == 0 && db.isConsistent());
    check("D02 open() without a file loads the 65 sample students", !db.open() && db.getCount() == 65);
    check("D03 the hash index holds all 65 students", db.index().getSize() == 65);
    check("D04 list and index agree after loading", db.isConsistent());
    check("D05 a sample student is in the list and in the index", inList(db, 6737) && inIndex(db, 6737));
    Student s;
    db.index().search(6737, &s);
    check("D06 the index returns the same record as the list", s.id == 6737 && s.cgpa == 2.25f && compareNames(s.name, "Taimoor Kakar") == 0);
    check("D07 loadSample() again adds nothing (IDs already present)", db.loadSample() == 0 && db.getCount() == 65 && db.isConsistent());
}

static void testInsert() {
    section("Insert reaches every structure");
    StudentDatabase db;
    db.open();
    check("D08 insert a new student", db.insert(makeStudent(1111, "Test One", 3.0f)));
    check("D09 the student is in the list", inList(db, 1111));
    check("D10 the student is in the hash index", inIndex(db, 1111));
    check("D11 counts are 66 in both", db.getCount() == 66 && db.index().getSize() == 66);
    check("D12 the insert can be undone (history)", db.undoManager().undoCount() == 1);
    check("D13 a duplicate ID is refused and changes nothing", !db.insert(makeStudent(1111, "Other", 2.0f)) && db.getCount() == 66 && db.index().getSize() == 66);
    check("D14 an empty name is refused and changes nothing", !db.insert(makeStudent(2222, "", 2.0f)) && db.getCount() == 66 && !inIndex(db, 2222));
    check("D15 an invalid CGPA is refused and changes nothing", !db.insert(makeStudent(2222, "Bad", 4.5f)) && db.getCount() == 66);
    check("D16 everything still agrees", db.isConsistent());
}

static void testRemove() {
    section("Delete reaches every structure");
    StudentDatabase db;
    db.open();
    db.desk().submitRequest(6737, "Transcript", 2);
    check("D17 a request for the student is waiting", db.desk().getPendingCount() == 1);
    check("D18 delete a sample student", db.remove(6737));
    check("D19 gone from the list", !inList(db, 6737));
    check("D20 gone from the hash index", !inIndex(db, 6737));
    check("D21 counts are 64 in both", db.getCount() == 64 && db.index().getSize() == 64);
    check("D22 the student's waiting request was dropped", db.desk().getPendingCount() == 0 && db.getDroppedRequests() == 1);
    check("D23 deleting a missing ID returns false and changes nothing", !db.remove(6737) && db.getCount() == 64);
    check("D24 everything still agrees", db.isConsistent());
}

static void testRequestsOfOthers() {
    section("Service desk: only the deleted student's requests go");
    StudentDatabase db;
    db.open();
    db.submitRequest(6737, "A", 2);
    db.submitRequest(3962, "B", 2);
    db.submitRequest(6737, "C", 1);
    db.submitRequest(5416, "D", 3);
    db.remove(6737);
    ServiceRequest r;
    check("D25 two requests dropped, two left", db.getDroppedRequests() == 2 && db.desk().getPendingCount() == 2);
    check("D26 the others keep their order (B first)", db.desk().peekNext(r) && r.description[0] == 'B');
    db.desk().serveNext(&r);
    db.desk().serveNext(&r);
    check("D27 then D is served", r.description[0] == 'D');
    check("D28 a request for a student who does not exist is refused", db.submitRequest(99999, "X", 2) == -2);
    check("D29 invalid request text is refused", db.submitRequest(3962, "", 2) == -1);
}

static void testModify() {
    section("Edit reaches every structure");
    StudentDatabase db;
    db.open();
    check("D30 modify a student", db.modify(3962, "Ramsha A. Afridi", 3.99f));
    Student a = *db.records().findById(3962);
    Student b;
    db.index().search(3962, &b);
    check("D31 the list has the new name and CGPA", compareNames(a.name, "Ramsha A. Afridi") == 0 && a.cgpa == 3.99f);
    check("D32 the index has the same new record", compareNames(b.name, "Ramsha A. Afridi") == 0 && b.cgpa == 3.99f);
    check("D33 the student count did not change", db.getCount() == 65 && db.index().getSize() == 65);
    check("D34 modify with an empty name is refused", !db.modify(3962, "", 3.0f));
    check("D35 modify of a missing ID is refused", !db.modify(424242, "X", 3.0f));
    check("D36 everything still agrees", db.isConsistent());
}

static void testUndoRedo() {
    section("Undo and redo keep every structure in step");
    StudentDatabase db;
    db.open();
    db.insert(makeStudent(1111, "Test One", 3.0f));
    db.remove(6737);
    db.modify(3962, "Changed", 1.0f);
    check("D37 three edits recorded", db.undoManager().undoCount() == 3);

    check("D38 undo the edit: old values are back in the index", db.undo());
    Student s;
    db.index().search(3962, &s);
    check("D39 index has the old name and CGPA again", compareNames(s.name, "Ramsha Afridi") == 0 && s.cgpa == 3.15f);

    check("D40 undo the delete: student is back in the list and in the index", db.undo() && inList(db, 6737) && inIndex(db, 6737));
    check("D41 undo the insert: student is gone from the list and the index", db.undo() && !inList(db, 1111) && !inIndex(db, 1111));
    check("D42 back to the 65 sample students, all agree", db.getCount() == 65 && db.index().getSize() == 65 && db.isConsistent());
    check("D43 nothing left to undo", !db.undo());

    check("D44 redo the insert", db.redo() && inList(db, 1111) && inIndex(db, 1111));
    check("D45 redo the delete", db.redo() && !inList(db, 6737) && !inIndex(db, 6737));
    check("D46 redo the edit", db.redo());
    db.index().search(3962, &s);
    check("D47 index has the new values again", compareNames(s.name, "Changed") == 0 && s.cgpa == 1.0f);
    check("D48 nothing left to redo, all agree", !db.redo() && db.isConsistent());

    // undoing an insert also drops that student's requests
    StudentDatabase d2;
    d2.open();
    d2.insert(makeStudent(1111, "Test One", 3.0f));
    d2.submitRequest(1111, "Help", 2);
    d2.undo();
    check("D49 undoing an insert drops that student's request", d2.desk().getPendingCount() == 0 && d2.getDroppedRequests() == 1 && d2.isConsistent());
}

static void testFile() {
    section("The database file");
    remove(TEST_FILE);
    {
        StudentDatabase db(TEST_FILE);
        check("D50 no file yet: open() creates it from the samples", !db.open() && db.getCount() == 65 && db.fileWorks());
    }
    {
        StudentDatabase db(TEST_FILE);
        check("D51 second start reads the file", db.open() && db.getCount() == 65 && db.isConsistent());
        db.insert(makeStudent(1111, "Test | One", 3.5f));
        db.remove(6737);
        db.modify(3962, "Ramsha Afridi", 2.5f);
    }
    {
        StudentDatabase db(TEST_FILE);
        db.open();
        check("D52 the insert was saved (a name with | too)", inList(db, 1111) && compareNames(db.records().findById(1111)->name, "Test | One") == 0);
        check("D53 the delete was saved", !inList(db, 6737) && !inIndex(db, 6737));
        check("D54 the edit was saved", db.records().findById(3962)->cgpa == 2.5f);
        check("D55 count is 65 (65 + 1 - 1) and everything agrees", db.getCount() == 65 && db.isConsistent());
        check("D56 a new session starts with no history (history is not saved)", !db.undo() && db.undoManager().undoCount() == 0);
    }
    {
        StudentDatabase db(TEST_FILE);
        db.open();
        check("D57 the edit is still there in a third session", db.records().findById(3962)->cgpa == 2.5f);
        db.resetToSample();
    }
    {
        StudentDatabase db(TEST_FILE);
        db.open();
        check("D58 reset to sample was saved: 65 sample students again", db.getCount() == 65 && inList(db, 6737) && !inList(db, 1111) && db.isConsistent());
    }
    remove(TEST_FILE);

    // a file that does not look like a database
    {
        ofstream out(TEST_FILE);
        out << "10|3.50|Alpha Beta\r\n20|2.00|Gamma\r\n10|1.00|Duplicate\r\nabc\n";
    }
    {
        StudentDatabase db(TEST_FILE);
        check("D59 a hand-made file is read (Windows line ends, duplicate ID skipped)", db.open() && db.getCount() == 2);
        check("D60 the carriage return is not part of the name", compareNames(db.records().findById(10)->name, "Alpha Beta") == 0);
        check("D61 the duplicate ID kept the first record", db.records().findById(10)->cgpa == 3.5f);
        check("D62 the index matches", db.isConsistent() && inIndex(db, 20));
    }
    remove(TEST_FILE);
    {
        ofstream out(TEST_FILE);   // an empty file: a database with no students
    }
    {
        StudentDatabase db(TEST_FILE);
        check("D63 an empty file means an empty database (not the samples)", db.open() && db.getCount() == 0);
        db.insert(makeStudent(5, "Only One", 2.0f));
    }
    {
        StudentDatabase db(TEST_FILE);
        db.open();
        check("D64 a student added to an empty database is saved", db.getCount() == 1 && inList(db, 5));
    }
    remove(TEST_FILE);

    StudentDatabase bad("no_such_folder_xyz/students.db");
    bad.open();
    bad.insert(makeStudent(1, "X", 1.0f));
    check("D65 a file that cannot be written is reported, memory keeps working", !bad.fileWorks() && inList(bad, 1) && bad.isConsistent());
}

static void testManyEdits() {
    section("A long mixed sequence");
    StudentDatabase db;
    db.open();
    bool ok = true;
    for (int i = 0; i < 300; i++) ok = db.insert(makeStudent(20000 + i, "Bulk", 2.0f + (i % 20) * 0.1f)) && ok;
    check("D66 300 inserts all accepted", ok && db.getCount() == 365 && db.index().getSize() == 365);
    for (int i = 0; i < 300; i += 2) ok = db.remove(20000 + i) && ok;
    check("D67 150 deletes all accepted", ok && db.getCount() == 215 && db.index().getSize() == 215);
    check("D68 list and index still agree", db.isConsistent());
    int undone = 0;
    while (db.undo()) undone++;
    check("D69 undoing all 450 edits gets back to the 65 samples", undone == 450 && db.getCount() == 65 && db.isConsistent());
    int redone = 0;
    while (db.redo()) redone++;
    check("D70 redoing all of them gets back to 215", redone == 450 && db.getCount() == 215 && db.isConsistent());
    check("D71 reset: 65 students, no history, no requests", db.resetToSample() == 65 && db.getCount() == 65 &&
          !db.undoManager().canUndo() && db.desk().isEmpty() && db.isConsistent());
}

static void testIndexClear() {
    section("HashTable::clear (new in this version)");
    HashTable chain(HASH_CHAINING, 11);
    HashTable linear(HASH_LINEAR_PROBING, 11);
    HashTable dbl(HASH_DOUBLE_HASHING, 11);
    for (int i = 1; i <= 5; i++) {
        chain.insert(makeStudent(i * 7, "A", 1.0f));
        linear.insert(makeStudent(i * 7, "A", 1.0f));
        dbl.insert(makeStudent(i * 7, "A", 1.0f));
    }
    chain.clear();
    linear.clear();
    dbl.clear();
    check("D72 clear empties all three techniques", chain.isEmpty() && linear.isEmpty() && dbl.isEmpty());
    check("D73 nothing is found after clear", !chain.search(7) && !linear.search(7) && !dbl.search(7));
    check("D74 the tables can be filled again after clear",
          chain.insert(makeStudent(7, "B", 1.0f)) == HASH_INSERTED && linear.insert(makeStudent(7, "B", 1.0f)) == HASH_INSERTED &&
          dbl.insert(makeStudent(7, "B", 1.0f)) == HASH_INSERTED && chain.search(7) && linear.search(7) && dbl.search(7));
    HashTable busy(HASH_CHAINING, 11);
    busy.insert(makeStudent(1, "A", 1.0f));
    busy.insert(makeStudent(12, "B", 1.0f));   // 1 and 12 share slot 1
    bool hadCollision = busy.getStats().collisions == 1;
    busy.clear();
    check("D75 clear resets the statistics (a collision was counted before)", hadCollision && busy.getStats().collisions == 0);
    check("D76 insert probes are zero after clear", busy.getStats().insertProbes == 0 && busy.getStats().searches == 0);
}

static void testRemoveRequestsOf() {
    section("ServiceDesk::removeRequestsOf (new in this version)");
    ServiceDesk d;
    check("D77 on an empty desk it removes nothing", d.removeRequestsOf(1) == 0);
    for (int i = 1; i <= 6; i++) d.submitRequest(i % 2 == 0 ? 10 : 20, "x", 2);
    check("D78 removes exactly that student's three requests", d.removeRequestsOf(10) == 3 && d.getPendingCount() == 3);
    ServiceRequest r;
    d.serveNext(&r);
    check("D79 the rest are in the original order (request numbers 1, 3, 5)", r.requestId == 1);
    d.serveNext(&r);
    check("D80 second is request 3", r.requestId == 3);
    check("D81 a student with no requests: nothing removed", d.removeRequestsOf(77) == 0 && d.getPendingCount() == 1);
    int next = d.submitRequest(20, "y", 2);
    check("D82 request numbers keep counting up after a removal", next == 7);
}

int main() {
    dsVerbose = false;   // some tests trigger errors on purpose; keep the output clean

    cout << "Testing database.h (one database for the whole project)" << endl;
    testSampleAndIndex();
    testInsert();
    testRemove();
    testRequestsOfOthers();
    testModify();
    testUndoRedo();
    testFile();
    testManyEdits();
    testIndexClear();
    testRemoveRequestsOf();

    cout << "\n-----------------------------------" << endl;
    cout << "Passed: " << passed << "   Failed: " << failed << endl;
    cout << (failed == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED") << endl;
    return failed == 0 ? 0 : 1;
}
