
# Smart Campus Assistant

A C++17 data-structures-and-algorithms project that demonstrates how core data structures and algorithms can support common campus operations. The project includes a console-based application, a standalone browser interface, and test programs for the major components.

## Features

### 1. Student Records
- Add, delete, modify, and find student records.
- Display and sort student records by supported fields.
- Load or reset to 65 sample student records.
- Save records locally in `students.db`.
- Check consistency between the student list, hash index, and service requests.

### 2. Undo / Redo and Service Desk
- Undo and redo student-record edits.
- Submit service requests for existing students.
- View, inspect, and serve pending requests.
- Requests are handled in **first-in, first-out (FIFO)** order. Priority is displayed as information and does not change the queue order.

### 3. Fast Lookup
- Linear search in a linked list.
- Linear search in an array.
- Iterative and recursive binary search.
- Hash-table demonstrations with separate chaining, linear probing, and double hashing.
- Search and hash-operation statistics, including comparisons and probes.

### 4. Course Catalog
- Insert, find, and remove courses using a binary search tree.
- View minimum and maximum course codes.
- Display tree traversals: inorder, preorder, postorder, and level order.
- Explore a department/program/course hierarchy.

### 5. Campus Map
- Represent campus buildings and walkways as a weighted graph.
- Explore breadth-first search (BFS) and depth-first search (DFS).
- Find a route with the fewest walkways using BFS.
- Find shortest-distance routes using Dijkstra's algorithm.
- Generate minimum spanning trees using Prim's and Kruskal's algorithms.
- Compare adjacency-list and adjacency-matrix representations.

### 6. Notice Compression
- Build Huffman codes from character frequencies.
- Encode and decode text.
- Pack and unpack bit sequences.
- Run compression experiments and verify decoded output.

### 7. Experiments and Tests
- Sorting benchmark covering seven sorting algorithms, multiple input cases, and data sizes.
- Dedicated test programs for custom data structures, sorting, undo/redo and service requests, searching and hashing, BST, graph, Huffman coding, and database behavior.

## Technologies

- **Language:** C++17
- **Build system:** CMake
- **Interface:** Console application (`main.cpp`)
- **Browser interface:** Standalone HTML/CSS/JavaScript page (`frontend.html`)
- **Testing:** CTest

The core data structures and algorithms are implemented in the project headers rather than relying on STL containers or sorting/searching algorithms for the demonstrations.

## Project Structure

```text
smart-campus-assistant/
├── main.cpp                    # Console application and menus
├── frontend.html               # Standalone browser interface
├── CMakeLists.txt              # CMake build and test configuration
├── custom_ds.h                 # Linked lists, dynamic array, stack, queue
├── student.h                   # Student record model and helpers
├── database.h                  # Student database and file persistence
├── undo_redo.h                 # Undo/redo manager
├── service_desk.h              # FIFO service-request queue
├── sorting.h                   # Seven sorting algorithms and benchmarks
├── search.h                    # Linear and binary search
├── hash_table.h                # Hash table collision strategies
├── bst.h                       # Course catalog binary search tree
├── graph.h                     # Campus graph and graph algorithms
├── huffman.h                   # Huffman coding and bit packing
├── utils.h                     # Shared utility functions
├── test_data.h                 # Shared test data
├── test_*.cpp                  # Component test programs
├── run_tests.sh                # Test runner for Unix-like systems
├── run_tests.ps1               # Test runner for PowerShell
├── sample_session.txt          # Sample application session
├── experiment_results.txt      # Recorded experiment output
├── report/                     # Project report and viva notes
└── .gitignore
```

## Requirements

- A C++17-compatible compiler:
  - GCC or Clang, or
  - Microsoft Visual C++ (Visual Studio)
- CMake 3.16 or newer

## Build and Run

### Option A: CMake (recommended)

Run these commands from the project directory:

```bash
cmake -S . -B build
cmake --build build
```

Run the application:

**Windows**
```powershell
.\build\Debug\campus.exe
```

Depending on your CMake generator and configuration, the executable may instead be located at:

```powershell
.\build\campus.exe
```

**Linux / macOS**
```bash
./build/campus
```

### Option B: Compile directly with g++

If `g++` is installed, compile the console application from the project directory:

```bash
g++ -std=c++17 -Wall -Wextra main.cpp -o campus
```

Run it:

**Windows**
```powershell
.\campus.exe
```

**Linux / macOS**
```bash
./campus
```

## Run the Tests

CMake builds the application and the eight test executables. After building, run:

```bash
ctest --test-dir build --output-on-failure
```

You can also use the included scripts:

**Linux / macOS**
```bash
chmod +x run_tests.sh
./run_tests.sh
```

**Windows PowerShell**
```powershell
.\run_tests.ps1
```

## Open the Browser Interface

Open `frontend.html` directly in a modern web browser. It is a standalone front-end page; the C++ console application and browser page are separate parts of this repository.

## Data Storage

The console application stores student records in `students.db` in the working directory. The database file is generated at runtime and is excluded from Git through `.gitignore`.

## Learning Outcomes

This project provides practical examples of:

- Implementing linked lists, dynamic arrays, stacks, and queues.
- Comparing sorting and searching algorithms.
- Handling hash collisions with different strategies.
- Managing records consistently across data structures.
- Implementing undo/redo behavior.
- Modeling hierarchical data with binary search trees.
- Applying graph traversal, shortest-path, and minimum-spanning-tree algorithms.
- Compressing text with Huffman coding.
- Writing and running component-level tests.

## Notes

- Binary search requires data sorted by student ID.
- The campus graph uses positive walkway distances.
- Service-desk requests follow FIFO order; priority does not reorder requests.
- The browser interface is opened separately and is not described as a live front end connected to the C++ application.

## License

No license file is currently included. Add a `LICENSE` file if you want to specify how others may use, modify, and distribute this project.
