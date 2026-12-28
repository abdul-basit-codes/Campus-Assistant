# Smart Campus Assistant

A console program for the Data Structures and Algorithms semester project (Complex Computing Problem).
It joins six modules in one menu. **Every data structure and algorithm is written from scratch**: no
STL containers, no library sort. The project code includes only `<iostream>` and `<iomanip>`.

## Two ways to run the project

1. **`frontend.html`** (front end): double-click it. One file, no install, no server. When it opens, a short "STUDENT CAMPUS" intro zooms out
   and then shows the project (click or press a key to skip; add `?nointro` to the address to turn it off). Tabs:
   - **Students:** a student directory with search, sort (name, enrollment or CGPA, ascending or descending), enroll, **edit** (name and CGPA), remove, and undo / redo.
   - **Support:** a first-in, first-out support desk with a waiting list, a "recently resolved" list and a new-ticket form.
   - **Campus:** a zoomable map with building pins and icons, roads, a "Find the path" button, walking time and step-by-step directions. Click any building to walk there.
   - **Fast lookup:** a hash table (separate chaining). **Courses:** a course catalogue by department or A to Z, with the binary search tree behind it. **Notice compression:** Huffman coding.
2. **The C++ program** (backend, the graded code): `main.cpp` and the headers, described below.

When it opens, a short "STUDENT CAMPUS" intro zooms out and then shows the project (click or press a key to skip; add `?nointro` to the address to turn it off).
The web page uses one method per job: merge sort for sorting, Dijkstra for the path, and separate chaining for the hash table.
It repeats the same algorithms in JavaScript for the demo; its results match the C++ program (same routes, collision counts,
tree order and compression sizes).

## Visual Studio

**Option A: the solution file (recommended).** Double-click `SmartCampusAssistant.sln` (Visual Studio 2019 or 2022, "Desktop development with C++").
Set the configuration to **x64**. `campus` is the startup project: press **Ctrl+F5** to run the menu program (Ctrl+F5 keeps the console open).
The eight `test_*` projects each build one test program: right-click one > Set as Startup Project > Ctrl+F5.
To use the sample input: Project > Properties > Debugging > Command Arguments = `< sample_session.txt`, Working Directory = `$(SolutionDir)`.

**Option B: open the folder.** File > Open > Folder, pick this folder. Visual Studio reads `CMakeLists.txt`; choose `campus.exe` as the startup item and press F5.

## Visual Studio Code

Install the "C/C++" extension (Microsoft) and a compiler (g++ from MinGW / MSYS2 on Windows, or g++ / clang on Mac and Linux). Open this folder, then:
- **Ctrl+Shift+B** builds `campus`; **F5** builds and debugs it (Debug campus). The program runs in the terminal panel.
- *Terminal > Run Task* has: Run campus, Run all tests, Build current file (open a `test_*.cpp` and use it, then F5 on "Debug current test file").
- Using Visual Studio's compiler inside VS Code: start VS Code from the "Developer Command Prompt", then pick "Debug campus (MSVC)".
- Or use the CMake Tools extension: Configure, Build, Run CTest.

## Build and run (command line)

Needs a C++17 compiler (g++ or clang++).

```
g++ -std=c++17 -Wall -Wextra -o campus main.cpp
./campus            (on Windows: campus.exe)
```

The program starts with sample data loaded (65 students, the course catalog, a 24-building campus map),
so every menu works immediately.

## One database for the whole project

All student data lives in one `StudentDatabase` (`database.h`). Nothing keeps a private copy any more:

| You do this | It changes all of these |
|---|---|
| Add a student (Records menu, or Insert in the hash menu) | student list, hash index, undo history, `students.db` |
| Delete a student (Records menu, or Remove in the hash menu) | student list, hash index, undo history, `students.db`, and the student's waiting service requests are dropped |
| Edit a student | student list, hash index, undo history, `students.db` |
| Undo or redo | the same structures are reversed or repeated |

`students.db` is a plain text file (`id|cgpa|name`, one student per line) in the folder where you start the program.
The first run creates it from the 65 sample students; later runs read it, so your changes are still there next time.
Records menu, option 9 resets it to the 65 samples, and option 10 checks that the list, the hash index and the requests agree.
Undo history and the service-desk queue are not saved between runs. The web page saves its data in the browser instead
(Students, support tickets and courses), with a **Reset data** button.

**Warning:** `sample_session.txt` resets the database at the start and at the end, so running it overwrites `students.db`.
Run it in a folder where you do not mind that.

## Dry test without typing

`sample_session.txt` holds a ready-made list of menu choices that visits every module (add, undo, redo, service desk,
all searches, hash table, course catalog, map routes, compression and all experiments). Run it with:

```
./campus < sample_session.txt
```

The output should end with `Goodbye.` and contain no "Please enter" messages. Add `> output.txt` to save it and read it afterwards.

On Windows use MinGW or MSYS2 g++ (the compile command is the same, and the program is `campus.exe`). `run_tests.sh` needs Git Bash or WSL;
without them, compile and run the eight `test_*.cpp` files one by one as shown below.

## Run the tests

```
sh run_tests.sh
```

This builds and runs all eight test programs (1,110 checks in total) and prints one line for each.
A single program can also be run by hand, for example:

```
g++ -std=c++17 -Wall -Wextra -o test_ds test_custom_ds.cpp && ./test_ds
```

Every check prints PASS or FAIL, and the exit code is 0 only if all pass. The tests cover every operation
of every structure, including empty and single-item cases, invalid input, and exact counter values worked out by hand.

| Test program | Covers | Checks |
|---|---|---|
| `test_custom_ds.cpp` | linked lists, dynamic array, stack, queue | 121 |
| `test_student_sorting.cpp` | student records, 7 sorts, benchmark data | 232 |
| `test_undo_service.cpp` | undo/redo (two stacks), service desk (queue) | 85 |
| `test_search_hash.cpp` | linear and binary search, hash table with 3 collision techniques | 218 |
| `test_bst.cpp` | course BST (all traversals, delete), hierarchy tree | 109 |
| `test_graph.cpp` | graph (list and matrix), BFS, DFS, Dijkstra, Prim, Kruskal, union-find | 157 |
| `test_huffman.cpp` | min-heap, Huffman coding | 106 |
| `test_database.cpp` | the shared database: insert, delete, edit, undo and redo reach list, hash index and service desk; the students.db file | 82 |

## The menu

| Option | Module | What it does |
|---|---|---|
| 1 | M1 Student Records | add, delete, modify, find, display, sort by ID / name / CGPA with any of the 7 algorithms, sorting benchmark |
| 2 | M2 Undo/Redo and Service Desk | undo and redo of record edits (two stacks); service requests served first in, first out (queue) |
| 3 | M3 Fast Lookup | linear search (list and array), binary search (iterative and recursive), hash table (separate chaining), comparison tables for all four search methods and all three collision techniques |
| 4 | M4 Course Catalog | BST insert, search, delete; inorder, preorder, postorder and level-order; department / program / course hierarchy |
| 5 | M5 Campus Map | fewest-walkways route (BFS), shortest route (Dijkstra), reachability (DFS), cheapest connecting walkways (Prim and Kruskal), list vs matrix comparison |
| 6 | M6 Notice Compression | Huffman compression and decompression of a notice of at least 500 characters, with size, ratio and a lossless check |
| 7 | All experiments | prints every comparison table needed for the report (fixed random seeds, so the numbers repeat) |

## Files

| File | Contents |
|---|---|
| `custom_ds.h` | singly and doubly linked lists, dynamic array, stack, queue (with ADT spec tables in the comments) |
| `student.h` | `Student` record and `StudentRecords` (linked-list store), comparators, 65 sample records |
| `sorting.h` | bubble, insertion, selection, shell, merge, quick and heap sort with comparison / swap counters, and the benchmark |
| `undo_redo.h` | undo and redo of add, delete and modify using two stacks |
| `service_desk.h` | service request queue |
| `search.h` | linear and binary search with comparison counters, search comparison |
| `hash_table.h` | hash table with three collision techniques, probe counters, hashing comparison |
| `database.h` | the one student database for the whole project (list + hash index + undo history + service desk + students.db file) |
| `bst.h` | course binary search tree and the hierarchy tree |
| `graph.h` | campus graph (adjacency list and adjacency matrix), BFS, DFS, Dijkstra, Prim, Kruskal, union-find |
| `huffman.h` | min-heap, Huffman tree, encode / decode, compression report |
| `utils.h` | random generator, test-data generators, console input helpers |
| `main.cpp` | the menu program |
| `test_data.h` | the original 40-student set, kept only as a fixed fixture for the tests |
| `experiment_results.txt` | the full output of menu option 7 (all benchmark and comparison tables) |
| `frontend.html` | optional soft-colored web front end: double-click to open in any browser (records, undo and service desk, campus map, compression). It repeats the same algorithms in JavaScript for the demo; the graded program is the C++ code. |
| `SmartCampusAssistant.sln`, `*.vcxproj` | Visual Studio solution: the program plus one project per test program |
| `CMakeLists.txt` | CMake build, used by Visual Studio (Open Folder) and VS Code |
| `.vscode/` | VS Code build, run and debug settings |
| `run_tests.ps1` | the same as `run_tests.sh` for Windows PowerShell (needs g++) |
| `run_tests.sh` | builds and runs all eight test programs |
| `sample_session.txt` | scripted menu choices for a dry run |

## Where each report table comes from

Run option 7 in the program, or the menu item named below.

| Section 8 of the assignment | Menu |
|---|---|
| Correctness (test table) | `sh run_tests.sh` and the PASS lines of each test program |
| Sorting (comparisons and swaps, 4 input cases, 3 sizes) | 1, then 7 |
| Searching (comparisons, worst case) | 3, then 5 |
| Hashing (collisions and probes, two table sizes) | 3, then 7 |
| Graph results: BFS vs Dijkstra route | 5, then 5 (try Central Library to Girls Hostel, where the two routes differ) |
| Graph results: spanning tree vs all walkways | 5, then 7 |
| List vs matrix for the map | 5, then 8 |
| Compression (sizes, ratio, lossless) | 6, then 1 |

## Design notes

- **Sorting** works on a `DynamicArray` copy of the linked list, because the sorts need index access. The list keeps its order.
  The sorts are templates with a comparator, so Kruskal reuses the same merge sort for the walkway list.
- **Swaps and moves:** a swap is one exchange of two elements. Merge sort copies instead of swapping, so it reports moves.
  The benchmark sorts by ID, except the "many duplicates" case, which sorts by CGPA (IDs are unique, so duplicates only exist in CGPA).
- **Quick sort** uses the last element as pivot, so sorted input is its worst case (n(n-1)/2 comparisons). That is deliberate: it shows the O(n^2) behaviour in the benchmark.
- **Hash experiments** use random spread-out IDs. Consecutive IDs would map to consecutive slots and never collide.
- **Errors:** an operation that breaks its precondition (for example popping an empty stack) prints "Error: ..." and sets a flag. It does not crash.

## Sample data

- **Students:** 65 records (new names, CGPAs from 2.25 to 3.95, many repeated values). `loadSampleData()` in `student.h`.
- **Campus map:** 24 buildings and 40 walkways, all different lengths (60 to 255 m). `loadCampusMap()` in `graph.h`. The smaller 15-building map (`loadSampleMap()`) is kept for the tests.
- **Hash table in the menu** is the database's live ID index (separate chaining, 101 slots): inserting or removing there changes the whole project. The three-technique comparison (menu 3, then 7) is still there because the assignment asks for it.
- Every file uses `using namespace std;`.
