// =============================================================================
// main.cpp : Smart Campus Assistant, main menu
//
// Build:  g++ -std=c++17 -Wall -Wextra -o campus main.cpp
// Run:    ./campus
//
// The program starts with sample data already loaded (65 student records, the
// course catalog and the campus map), so every menu can be tried immediately.
//
//   1  Student Records           add, delete, modify, find, sort (Module 1)
//   2  Undo / Redo, Service Desk undo and redo of edits, request queue (Module 2)
//   3  Fast Lookup               linear/binary search, hash tables (Module 3)
//   4  Course Catalog            binary search tree, hierarchy (Module 4)
//   5  Campus Map                routes, reachability, spanning tree (Module 5)
//   6  Notice Compression        Huffman coding (Module 6)
//   7  Run all experiments       every comparison table needed for the report
//   0  Exit
// =============================================================================
#include <iostream>
#include <iomanip>
#include "custom_ds.h"
#include "student.h"
#include "utils.h"
#include "sorting.h"
#include "undo_redo.h"
#include "service_desk.h"
#include "search.h"
#include "hash_table.h"
#include "bst.h"
#include "graph.h"
#include "huffman.h"
#include "database.h"

using namespace std;

// One student database (list + hash index + undo history + service desk + file) shared by every module.
struct App {
    StudentDatabase db;
    CourseTree courses;
    CampusGraph campus;

    App() : db("students.db") {}
};

static void banner(const char* title) {
    cout << "\n==============================================" << endl;
    cout << " " << title << endl;
    cout << "==============================================" << endl;
}

// ---------------------------------------------------------------------------
// Module 1: Student Records
// ---------------------------------------------------------------------------
static void addStudentFlow(App& app) {
    int id;
    char name[NAME_LEN];
    float cgpa;
    if (!readInt("Student ID: ", id, 1, 999999999)) return;
    if (!readText("Name: ", name, NAME_LEN, true)) return;
    if (!readFloat("CGPA (0.0 - 4.0): ", cgpa, 0.0f, 4.0f)) return;
    if (app.db.insert(makeStudent(id, name, cgpa))) {
        cout << "Student added to the database (list, hash index and file)." << endl;
    } else {
        cout << "Not added: the ID is already used or the name is empty." << endl;
    }
}

static void deleteStudentFlow(App& app) {
    int id;
    if (!readInt("ID of the student to delete: ", id, 1, 999999999)) return;
    if (app.db.remove(id)) {
        cout << "Student deleted from the database (list, hash index and file); you can undo this." << endl;
        if (app.db.getDroppedRequests() > 0) {
            cout << app.db.getDroppedRequests() << " waiting service request(s) of this student were dropped." << endl;
        }
    } else {
        cout << "No student with that ID." << endl;
    }
}

static void modifyStudentFlow(App& app) {
    int id;
    if (!readInt("ID of the student to modify: ", id, 1, 999999999)) return;
    Student* s = app.db.records().findById(id);
    if (s == nullptr) {
        cout << "No student with that ID." << endl;
        return;
    }
    cout << "Current record: " << *s << endl;
    char name[NAME_LEN];
    float cgpa;
    if (!readText("New name: ", name, NAME_LEN, true)) return;
    if (!readFloat("New CGPA (0.0 - 4.0): ", cgpa, 0.0f, 4.0f)) return;
    if (app.db.modify(id, name, cgpa)) cout << "Record updated everywhere (you can undo this)." << endl;
    else cout << "Not updated: the name must not be empty." << endl;
}

static void findStudentFlow(App& app) {
    int id;
    if (!readInt("Student ID: ", id, 1, 999999999)) return;
    Student* s = app.db.records().findById(id);
    if (s == nullptr) cout << "No student with that ID." << endl;
    else cout << "Found: " << *s << "  (position " << app.db.records().indexOf(id) << " in the list)" << endl;
}

static void sortFlow(App& app) {
    if (app.db.records().isEmpty()) {
        cout << "There are no records to sort." << endl;
        return;
    }
    cout << "Sort by:  1 = ID   2 = Name   3 = CGPA" << endl;
    int k;
    if (!readInt("Choose: ", k, 1, 3)) return;
    cout << "Algorithm:" << endl;
    for (int a = 0; a < SORT_ALGO_COUNT; a++) cout << "  " << (a + 1) << " = " << sortAlgoName(a) << endl;
    int algo;
    if (!readInt("Choose: ", algo, 1, SORT_ALGO_COUNT)) return;

    DynamicArray<Student> sorted;
    SortKey key = (k == 1) ? SORT_BY_ID : (k == 2 ? SORT_BY_NAME : SORT_BY_CGPA);
    SortStats st = sortRecords(app.db.records(), key, algo - 1, sorted);
    cout << "\nSorted by " << sortKeyName(key) << " using " << sortAlgoName(algo - 1) << " sort:\n" << endl;
    displayStudentArray(sorted);
    cout << "\nComparisons: " << st.comparisons << "   Swaps: " << st.swaps << "   Moves: " << st.moves << endl;
    cout << "(The record list itself keeps its original order; the sort works on a copy.)" << endl;
}

static void menuRecords(App& app) {
    while (true) {
        banner("MODULE 1: STUDENT RECORDS");
        cout << " 1  Add a student\n 2  Delete a student\n 3  Modify a student\n 4  Find a student by ID\n"
                     " 5  Display all students\n 6  Sort and display\n 7  Sorting benchmark (7 algorithms x 4 cases x 3 sizes)\n"
                     " 8  Load the 65 sample records (skips IDs already present)\n"
                     " 9  Reset the database to the 65 sample records\n 10 Check that list, hash index and requests agree\n 0  Back" << endl;
        int c;
        if (!readInt("Choose: ", c, 0, 10)) return;
        cout << endl;
        switch (c) {
            case 0: return;
            case 1: addStudentFlow(app); break;
            case 2: deleteStudentFlow(app); break;
            case 3: modifyStudentFlow(app); break;
            case 4: findStudentFlow(app); break;
            case 5: app.db.records().displayAll(); break;
            case 6: sortFlow(app); break;
            case 7: runSortBenchmark(); break;
            case 8: cout << app.db.loadSample() << " record(s) added." << endl; break;
            case 9:
                cout << "Database reset: " << app.db.resetToSample() << " sample students, history and requests cleared." << endl;
                break;
            case 10:
                if (app.db.isConsistent()) cout << "OK: " << app.db.getCount() << " students in the list and in the hash index, all requests belong to existing students." << endl;
                else cout << "MISMATCH: the structures disagree." << endl;
                break;
        }
    }
}

// ---------------------------------------------------------------------------
// Module 2: Undo / Redo and Service Desk
// ---------------------------------------------------------------------------
static void submitRequestFlow(App& app) {
    int studentId, priority;
    char description[NAME_LEN];
    if (!readInt("Student ID: ", studentId, 1, 999999999)) return;
    if (app.db.records().findById(studentId) == nullptr) {
        cout << "No student with that ID, so no request was created." << endl;
        return;
    }
    if (!readText("Description: ", description, NAME_LEN)) return;
    if (!readInt("Priority (1 = low, 2 = normal, 3 = high): ", priority, 1, 3)) return;
    int id = app.db.submitRequest(studentId, description, priority);
    if (id < 0) cout << "Request refused: the description must not be empty." << endl;
    else cout << "Request #" << id << " submitted. It will be served in the order it arrived." << endl;
}

static void menuUndoDesk(App& app) {
    while (true) {
        banner("MODULE 2: UNDO / REDO AND SERVICE DESK");
        cout << " Edit history: " << app.db.undoManager().undoCount() << " can be undone, " << app.db.undoManager().redoCount()
                  << " can be redone.   Pending requests: " << app.db.desk().getPendingCount() << endl;
        cout << " 1  Undo the last edit\n 2  Redo\n 3  Show the next undo / redo action\n"
                     " 4  Submit a service request\n 5  Serve the next request\n 6  View the next request\n"
                     " 7  View all pending requests\n 0  Back" << endl;
        int c;
        if (!readInt("Choose: ", c, 0, 7)) return;
        cout << endl;
        Action a;
        ServiceRequest r;
        switch (c) {
            case 0: return;
            case 1:
                if (app.db.undo(&a)) {
                    cout << "Undone: " << a << endl;
                    if (app.db.getDroppedRequests() > 0) cout << app.db.getDroppedRequests() << " waiting request(s) of that student were dropped." << endl;
                }
                else cout << "Nothing to undo." << endl;
                break;
            case 2:
                if (app.db.redo(&a)) {
                    cout << "Redone: " << a << endl;
                    if (app.db.getDroppedRequests() > 0) cout << app.db.getDroppedRequests() << " waiting request(s) of that student were dropped." << endl;
                }
                else cout << "Nothing to redo." << endl;
                break;
            case 3:
                if (app.db.undoManager().peekUndo(a)) cout << "Next undo: " << a << endl;
                else cout << "Next undo: (none)" << endl;
                if (app.db.undoManager().peekRedo(a)) cout << "Next redo: " << a << endl;
                else cout << "Next redo: (none)" << endl;
                break;
            case 4: submitRequestFlow(app); break;
            case 5:
                if (app.db.desk().serveNext(&r)) {
                    cout << "Served request #" << r.requestId << " from student " << r.studentId
                              << " (" << priorityName(r.priority) << "): " << r.description << endl;
                } else {
                    cout << "No pending requests." << endl;
                }
                break;
            case 6:
                if (app.db.desk().peekNext(r)) {
                    cout << "Next in line: request #" << r.requestId << " from student " << r.studentId
                              << " (" << priorityName(r.priority) << "): " << r.description << endl;
                } else {
                    cout << "No pending requests." << endl;
                }
                break;
            case 7: app.db.desk().displayPending(); break;
        }
    }
}

// ---------------------------------------------------------------------------
// Module 3: Fast Lookup
// ---------------------------------------------------------------------------
static void searchFlow(App& app, int method) {
    if (app.db.records().isEmpty()) {
        cout << "There are no records to search." << endl;
        return;
    }
    int id;
    if (!readInt("Student ID to find: ", id, 1, 999999999)) return;

    SearchStats st;
    DynamicArray<Student> arr;
    int index;
    if (method == SEARCH_LINEAR_LIST) {
        index = linearSearchList(app.db.records(), id, st);
    } else if (method == SEARCH_LINEAR_ARRAY) {
        app.db.records().toArray(arr);
        index = linearSearchArray(arr, id, st);
    } else {
        sortRecords(app.db.records(), SORT_BY_ID, MERGE_SORT, arr);   // binary search needs the IDs in order
        index = (method == SEARCH_BINARY_ITERATIVE) ? binarySearchIterative(arr, id, st) : binarySearchRecursive(arr, id, st);
    }

    cout << searchMethodName(method) << ": ";
    if (index < 0) {
        cout << "ID " << id << " not found";
    } else {
        Student* s = app.db.records().findById(id);
        cout << "found at index " << index;
        if (s != nullptr) cout << " -> " << *s;
    }
    cout << "\nComparisons: " << st.comparisons << endl;
    if (method >= SEARCH_BINARY_ITERATIVE) cout << "(The IDs were sorted first; binary search only works on sorted data.)" << endl;
}

static void hashDemo(App& app) {
    // This is the database's own hash index (separate chaining), not a copy: inserting or
    // removing here changes the student list, the history and the file too.
    HashTable& table = app.db.index();
    cout << "This is the live ID index of the database: separate chaining, " << table.getCapacity()
              << " slots, " << table.getSize() << " students." << endl;
    cout << "Inserting or removing here changes the whole project (list, history and students.db)." << endl;

    while (true) {
        cout << "\n 1  Search an ID   2  Insert a student   3  Remove an ID   4  Display the table   5  Statistics   0  Back" << endl;
        int c;
        if (!readInt("Choose: ", c, 0, 5)) return;
        if (c == 0) return;
        if (c == 1) {
            int id;
            if (!readInt("ID: ", id, 1, 999999999)) return;
            Student found;
            bool ok = table.search(id, &found);
            if (ok) cout << "Found: " << found << endl;
            else cout << "ID " << id << " not found." << endl;
            cout << "Slots examined: " << table.getLastProbes() << endl;
        } else if (c == 2) {
            int id;
            char name[NAME_LEN];
            float cgpa;
            if (!readInt("ID: ", id, 1, 999999999)) return;
            if (!readText("Name: ", name, NAME_LEN, true)) return;
            if (!readFloat("CGPA (0.0 - 4.0): ", cgpa, 0.0f, 4.0f)) return;
            if (app.db.insert(makeStudent(id, name, cgpa))) {
                cout << "Inserted after " << table.getLastProbes() << " slot(s) examined; the student is now in the whole database." << endl;
            } else {
                cout << "Not inserted: the ID is already used or the name is empty." << endl;
            }
        } else if (c == 3) {
            int id;
            if (!readInt("ID: ", id, 1, 999999999)) return;
            if (app.db.remove(id)) {
                cout << "Removed from the hash index, the student list and the file." << endl;
                if (app.db.getDroppedRequests() > 0) cout << app.db.getDroppedRequests() << " waiting request(s) were dropped." << endl;
            } else {
                cout << "ID not found." << endl;
            }
        } else if (c == 4) {
            table.display();
        } else {
            const HashStats& hs = table.getStats();
            cout << "Entries: " << table.getSize() << " of " << table.getCapacity()
                      << "   Load factor: " << fixed << setprecision(2) << table.loadFactor() << endl;
            cout.unsetf(ios::fixed);
            cout << "Collisions: " << hs.collisions << "   Insert probes: " << hs.insertProbes
                      << "   Failed inserts: " << hs.failedInserts << "   Search probes: " << hs.searchProbes
                      << " over " << hs.searches << " search(es)" << endl;
            cout << "Longest chain: " << table.longestChain() << endl;
        }
    }
}

static void menuLookup(App& app) {
    while (true) {
        banner("MODULE 3: FAST LOOKUP");
        cout << " 1  Linear search (linked list)\n 2  Linear search (array)\n 3  Binary search (iterative)\n"
                     " 4  Binary search (recursive)\n 5  Compare the four search methods\n"
                     " 6  Hash table: build and use one\n 7  Compare the three collision techniques\n 0  Back" << endl;
        int c;
        if (!readInt("Choose: ", c, 0, 7)) return;
        cout << endl;
        switch (c) {
            case 0: return;
            case 1: searchFlow(app, SEARCH_LINEAR_LIST); break;
            case 2: searchFlow(app, SEARCH_LINEAR_ARRAY); break;
            case 3: searchFlow(app, SEARCH_BINARY_ITERATIVE); break;
            case 4: searchFlow(app, SEARCH_BINARY_RECURSIVE); break;
            case 5: runSearchComparison(app.db.records()); break;
            case 6: hashDemo(app); break;
            case 7: runHashComparison(); break;
        }
    }
}

// ---------------------------------------------------------------------------
// Module 4: Course Catalog
// ---------------------------------------------------------------------------
static void menuCourses(App& app) {
    while (true) {
        banner("MODULE 4: COURSE CATALOG (binary search tree)");
        cout << " Courses stored: " << app.courses.getCount() << "   Tree height: " << app.courses.height() << endl;
        cout << " 1  Insert a course\n 2  Search by course code\n 3  Delete a course\n"
                     " 4  Inorder traversal (sorted)\n 5  Preorder traversal\n 6  Postorder traversal\n"
                     " 7  Level-order traversal\n 8  Show the tree shape\n"
                     " 9  Department / program / course hierarchy\n 0  Back" << endl;
        int c;
        if (!readInt("Choose: ", c, 0, 9)) return;
        cout << endl;
        if (c == 0) return;
        if (c == 1) {
            char code[CODE_LEN], name[COURSE_NAME_LEN], dept[DEPT_LEN], prog[PROGRAM_LEN];
            int credits;
            if (!readCourseCode("Course code (e.g. CS201): ", code, CODE_LEN)) return;
            if (!readText("Course name: ", name, COURSE_NAME_LEN)) return;
            if (!readInt("Credit hours (1 - 6): ", credits, 1, 6)) return;
            if (!readText("Department: ", dept, DEPT_LEN)) return;
            if (!readText("Program (e.g. BSCS): ", prog, PROGRAM_LEN)) return;
            if (app.courses.insert(makeCourse(code, name, credits, dept, prog))) cout << "Course added." << endl;
            else cout << "Not added: the code already exists, or a field is empty." << endl;
        } else if (c == 2) {
            char code[CODE_LEN];
            if (!readCourseCode("Course code: ", code, CODE_LEN)) return;
            int comparisons = 0;
            Course* found = app.courses.find(code, &comparisons);
            if (found == nullptr) {
                cout << "Course not found (" << comparisons << " comparison(s))." << endl;
            } else {
                printCourseHeader();
                printCourseRow(*found);
                cout << "Found after " << comparisons << " comparison(s)." << endl;
            }
        } else if (c == 3) {
            char code[CODE_LEN];
            if (!readCourseCode("Course code to delete: ", code, CODE_LEN)) return;
            if (app.courses.remove(code)) cout << "Course deleted." << endl;
            else cout << "Course not found." << endl;
        } else if (c == 4) {
            app.courses.displayInorder();
        } else if (c == 5) {
            app.courses.displayPreorder();
        } else if (c == 6) {
            app.courses.displayPostorder();
        } else if (c == 7) {
            app.courses.displayLevelOrder();
        } else if (c == 8) {
            app.courses.displayShape();
        } else {
            CourseHierarchy hierarchy;
            hierarchy.build(app.courses);
            hierarchy.display();
            cout << "\n" << hierarchy.getDepartmentCount() << " department(s), " << hierarchy.getProgramCount()
                      << " program(s), " << hierarchy.getCourseCount() << " course(s)." << endl;
        }
    }
}

// ---------------------------------------------------------------------------
// Module 5: Campus Map
// ---------------------------------------------------------------------------
static void listBuildings(const CampusGraph& g) {
    for (int i = 0; i < g.getBuildingCount(); i++) {
        cout << "  " << setw(2) << i << "  " << g.getName(i) << endl;
    }
}

static bool pickTwoBuildings(const CampusGraph& g, int& from, int& to) {
    listBuildings(g);
    int last = g.getBuildingCount() - 1;
    if (!readInt("From building number: ", from, 0, last)) return false;
    if (!readInt("To building number: ", to, 0, last)) return false;
    return true;
}

static void menuMap(App& app) {
    while (true) {
        banner("MODULE 5: CAMPUS MAP");
        cout << " " << app.campus.getBuildingCount() << " buildings, " << app.campus.getWalkwayCount() << " walkways" << endl;
        cout << " 1  List the buildings\n 2  Show the map (adjacency list)\n 3  Route with the fewest walkways (BFS)\n"
                     " 4  Shortest route by distance (Dijkstra)\n 5  Compare BFS and Dijkstra for one pair\n"
                     " 6  Which buildings can be reached? (DFS)\n 7  Cheapest connecting walkways (Prim and Kruskal)\n"
                     " 8  Compare adjacency list and adjacency matrix\n 0  Back" << endl;
        int c;
        if (!readInt("Choose: ", c, 0, 8)) return;
        cout << endl;
        int from = 0, to = 0;
        switch (c) {
            case 0: return;
            case 1: listBuildings(app.campus); break;
            case 2: app.campus.displayAdjacency(); break;
            case 3:
                if (!pickTwoBuildings(app.campus, from, to)) return;
                app.campus.displayPath(app.campus.bfsShortestPath(from, to));
                break;
            case 4:
                if (!pickTwoBuildings(app.campus, from, to)) return;
                app.campus.displayPath(app.campus.dijkstraShortestPath(from, to));
                break;
            case 5:
                if (!pickTwoBuildings(app.campus, from, to)) return;
                runRouteComparison(app.campus, from, to);
                break;
            case 6: {
                listBuildings(app.campus);
                if (!readInt("Start building number: ", from, 0, app.campus.getBuildingCount() - 1)) return;
                DynamicArray<int> order;
                int reached = app.campus.dfsOrder(from, order);
                cout << "DFS from " << app.campus.getName(from) << " reaches " << reached << " of "
                          << app.campus.getBuildingCount() << " buildings, in this order:" << endl;
                for (int i = 0; i < order.getSize(); i++) {
                    cout << "  " << (i + 1) << ". " << app.campus.getName(order[i]) << endl;
                }
                if (app.campus.isConnected()) {
                    cout << "Every building can be reached from every other building." << endl;
                } else {
                    DynamicArray<int> missing;
                    app.campus.unreachableFrom(from, missing);
                    cout << "Not reachable from here:" << endl;
                    for (int i = 0; i < missing.getSize(); i++) cout << "  " << app.campus.getName(missing[i]) << endl;
                }
                break;
            }
            case 7: runMstComparison(app.campus); break;
            case 8: runRepresentationComparison(app.campus); break;
        }
    }
}

// ---------------------------------------------------------------------------
// Module 6: Notice Compression
// ---------------------------------------------------------------------------
static void menuCompression(App&) {
    static char notice[8192];
    while (true) {
        banner("MODULE 6: NOTICE COMPRESSION (Huffman coding)");
        cout << " 1  Compress the sample notice (" << textLength(sampleNotice()) << " characters)\n"
                     " 2  Type or paste your own notice (at least " << MIN_NOTICE_LENGTH << " characters)\n"
                     " 3  Show the Huffman code table for the sample notice\n"
                     " 4  Show the Huffman tree for the sample notice\n 0  Back" << endl;
        int c;
        if (!readInt("Choose: ", c, 0, 4)) return;
        cout << endl;
        if (c == 0) return;
        if (c == 1) {
            runCompressionReport(sampleNotice());
        } else if (c == 2) {
            if (!readLine("Notice (one line): ", notice, 8192)) return;
            runCompressionReport(notice);
        } else {
            HuffmanCoder coder;
            coder.build(sampleNotice());
            if (c == 3) coder.displayCodeTable();
            else coder.displayTree();
        }
    }
}

// ---------------------------------------------------------------------------
// Option 7: every comparison table for the report
// ---------------------------------------------------------------------------
static void runAllExperiments(App& app) {
    banner("ALL EXPERIMENTS");
    cout << "These are the tables the report needs (Section 8 of the assignment). The data is generated\n"
                 "with fixed seeds, so you get the same numbers every time you run them." << endl;
    pauseScreen();

    runSortBenchmark();
    pauseScreen();
    runSearchComparison(app.db.records());
    pauseScreen();
    runHashComparison();
    pauseScreen();
    // Central Library to Girls Hostel: the fewest-walkways route is much longer than the shortest route,
    // so this pair shows why BFS and Dijkstra answer different questions.
    int routeFrom = app.campus.findBuilding("Central Library");
    int routeTo = app.campus.findBuilding("Girls Hostel");
    if (routeFrom < 0 || routeTo < 0) {   // the map was changed: fall back to the first and last building
        routeFrom = 0;
        routeTo = app.campus.getBuildingCount() - 1;
    }
    runRouteComparison(app.campus, routeFrom, routeTo);
    pauseScreen();
    runMstComparison(app.campus);
    pauseScreen();
    runRepresentationComparison(app.campus);
    pauseScreen();
    runCompressionReport(sampleNotice());
}

int main() {
    App app;
    bool fromFile = app.db.open();   // students.db if it exists, otherwise the 65 sample students
    int records = app.db.getCount();
    int courses = app.courses.loadSampleCourses();
    app.campus.loadCampusMap();

    cout << "\n##############################################" << endl;
    cout << "#          SMART CAMPUS ASSISTANT            #" << endl;
    cout << "##############################################" << endl;
    cout << (fromFile ? "Database file students.db read: " : "No students.db yet, sample data loaded and the file created: ")
              << records << " students, " << courses << " courses, "
              << app.campus.getBuildingCount() << " buildings and " << app.campus.getWalkwayCount() << " walkways." << endl;

    while (true) {
        banner("MAIN MENU");
        cout << " 1  Student Records\n 2  Undo / Redo and Service Desk\n 3  Fast Lookup (search and hashing)\n"
                     " 4  Course Catalog\n 5  Campus Map\n 6  Notice Compression\n"
                     " 7  Run all experiments (tables for the report)\n 0  Exit" << endl;
        int c;
        if (!readInt("Choose: ", c, 0, 7)) break;
        switch (c) {
            case 0: cout << "Goodbye." << endl; return 0;
            case 1: menuRecords(app); break;
            case 2: menuUndoDesk(app); break;
            case 3: menuLookup(app); break;
            case 4: menuCourses(app); break;
            case 5: menuMap(app); break;
            case 6: menuCompression(app); break;
            case 7: runAllExperiments(app); break;
        }
    }
    cout << "\nInput ended. Goodbye." << endl;
    return 0;
}
