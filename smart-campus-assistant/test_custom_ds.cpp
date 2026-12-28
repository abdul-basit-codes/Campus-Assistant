// =============================================================================
// test_custom_ds.cpp : Test table for custom_ds.h
//
// Build and run:   g++ -std=c++17 -Wall -Wextra -o test_ds test_custom_ds.cpp && ./test_ds
//
// Every operation of every ADT in custom_ds.h is tested, including empty and
// single-item cases. Each line prints PASS or FAIL; the exit code is 0 only if
// everything passed. (This file may use <sstream> because it is test code, not
// one of the project modules.)
// =============================================================================
#include "custom_ds.h"
#include <sstream>

using namespace std;

static int passed = 0;
static int failed = 0;

static void check(const char* name, bool condition) {
    if (condition) passed++;
    else failed++;
    cout << (condition ? "  PASS  " : "  FAIL  ") << name << endl;
}

static void section(const char* title) {
    cout << "\n=== " << title << " ===" << endl;
}

// Does the singly list hold exactly expected[0..n-1] (front to back), with a consistent size?
static bool listIs(const LinkedList<int>& l, const int* expected, int n) {
    if (l.getSize() != n) return false;
    SinglyNode<int>* cur = l.getHead();
    for (int i = 0; i < n; i++) {
        if (cur == nullptr || cur->data != expected[i]) return false;
        cur = cur->next;
    }
    return cur == nullptr;
}

// Same for the doubly list, checking forward links AND backward links.
static bool dlistIs(const DoublyLinkedList<int>& l, const int* expected, int n) {
    if (l.getSize() != n) return false;
    DoublyNode<int>* cur = l.getHead();
    for (int i = 0; i < n; i++) {
        if (cur == nullptr || cur->data != expected[i]) return false;
        cur = cur->next;
    }
    if (cur != nullptr) return false;
    cur = l.getTail();
    for (int i = n - 1; i >= 0; i--) {
        if (cur == nullptr || cur->data != expected[i]) return false;
        cur = cur->prev;
    }
    return cur == nullptr;
}

// Capture whatever a display function prints.
template <typename F>
static string capture(F fn) {
    ostringstream buffer;
    streambuf* old = cout.rdbuf(buffer.rdbuf());
    fn();
    cout.rdbuf(old);
    return buffer.str();
}

static void testLinkedList() {
    section("Singly Linked List");
    LinkedList<int> l;

    check("L1  isEmpty on new list is true", l.isEmpty() && l.getSize() == 0);
    l.insertFront(10);
    { int e[] = {10}; check("L2  insertFront(10) on empty -> [10], size 1", listIs(l, e, 1)); }
    l.insertFront(5);
    { int e[] = {5, 10}; check("L3  insertFront(5) -> [5, 10]", listIs(l, e, 2)); }
    l.insertEnd(20);
    { int e[] = {5, 10, 20}; check("L4  insertEnd(20) -> [5, 10, 20]", listIs(l, e, 3)); }
    check("L5  search(10) finds index 1", l.search(10) == 1);
    check("L6  search(99) returns -1", l.search(99) == -1);
    check("L7  get(0), get(1), get(2) return 5, 10, 20", l.get(0) == 5 && l.get(1) == 10 && l.get(2) == 20);

    l.insertAt(1, 7);
    { int e[] = {5, 7, 10, 20}; check("L8  insertAt(1, 7) in the middle", listIs(l, e, 4)); }
    l.insertAt(0, 1);
    { int e[] = {1, 5, 7, 10, 20}; check("L9  insertAt(0, 1) acts like insertFront", listIs(l, e, 5)); }
    l.insertAt(5, 30);
    { int e[] = {1, 5, 7, 10, 20, 30}; check("L10 insertAt(size, 30) acts like insertEnd", listIs(l, e, 6)); }
    l.insertAt(-1, 99);
    check("L11 insertAt(-1) is rejected and sets error", l.hadError() && l.getSize() == 6);
    l.insertAt(7, 99);
    check("L12 insertAt(size + 1) is rejected and sets error", l.hadError() && l.getSize() == 6);

    int removed = l.deleteAt(2);
    { int e[] = {1, 5, 10, 20, 30}; check("L13 deleteAt(2) removes 7 from the middle", removed == 7 && listIs(l, e, 5)); }
    removed = l.deleteAt(0);
    { int e[] = {5, 10, 20, 30}; check("L14 deleteAt(0) removes the first item", removed == 1 && listIs(l, e, 4)); }
    removed = l.deleteAt(3);
    { int e[] = {5, 10, 20}; check("L15 deleteAt(last) removes the last item", removed == 30 && listIs(l, e, 3)); }
    l.deleteAt(3);
    check("L16 deleteAt(size) is rejected and sets error", l.hadError() && l.getSize() == 3);
    l.deleteAt(-1);
    check("L17 deleteAt(-1) is rejected and sets error", l.hadError() && l.getSize() == 3);
    l.get(3);
    check("L18 get(size) is rejected and sets error", l.hadError());
    check("L19 get(valid) clears the error flag", l.get(0) == 5 && !l.hadError());

    int* p = l.getPtr(1);
    check("L20 getPtr(1) points at the second item", p != nullptr && *p == 10);
    if (p != nullptr) *p = 11;
    check("L21 writing through getPtr changes the list", l.get(1) == 11);
    check("L22 getPtr(out of range) returns null", l.getPtr(9) == nullptr && l.hadError());

    removed = l.deleteFront();
    { int e[] = {11, 20}; check("L23 deleteFront returns 5 -> [11, 20]", removed == 5 && listIs(l, e, 2)); }
    removed = l.deleteEnd();
    { int e[] = {11}; check("L24 deleteEnd returns 20 -> [11]", removed == 20 && listIs(l, e, 1)); }
    removed = l.deleteEnd();
    check("L25 deleteEnd on a single item empties the list", removed == 11 && l.isEmpty());

    // The tail pointer must be reset when the list empties, or this insert would corrupt it.
    l.insertEnd(42);
    { int e[] = {42}; check("L26 insertEnd after emptying works (tail was reset)", listIs(l, e, 1)); }
    l.deleteFront();
    check("L27 deleteFront on a single item empties the list", l.isEmpty());
    l.insertEnd(43);
    l.insertEnd(44);
    { int e[] = {43, 44}; check("L28 insertEnd after deleteFront-to-empty works", listIs(l, e, 2)); }
    l.clear();

    l.deleteFront();
    check("L29 deleteFront on empty list sets error", l.hadError());
    l.deleteEnd();
    check("L30 deleteEnd on empty list sets error", l.hadError());
    l.deleteAt(0);
    check("L31 deleteAt(0) on empty list sets error", l.hadError());
    check("L32 search on empty list returns -1", l.search(1) == -1);
    check("L33 deleteFront on empty returns default value 0", l.deleteFront() == 0);

    l.insertEnd(1); l.insertEnd(2); l.insertEnd(3);
    check("L34 display prints [1, 2, 3]", capture([&]() { l.display(); }) == "[1, 2, 3]\n");
    l.clear();
    check("L35 display of empty list prints []", capture([&]() { l.display(); }) == "[]\n");

    // Copy constructor and assignment must make independent copies.
    l.insertEnd(1); l.insertEnd(2);
    LinkedList<int> copy(l);
    l.insertEnd(3);
    { int e[] = {1, 2}; check("L36 copy constructor is independent of the original", listIs(copy, e, 2)); }
    LinkedList<int> assigned;
    assigned.insertEnd(99);
    assigned = l;
    l.deleteFront();
    { int e[] = {1, 2, 3}; check("L37 assignment is independent of the original", listIs(assigned, e, 3)); }
    assigned = assigned;   // self-assignment must be harmless
    { int e[] = {1, 2, 3}; check("L38 self-assignment leaves the list unchanged", listIs(assigned, e, 3)); }

    // Many items, to catch pointer mistakes that small tests miss.
    LinkedList<int> big;
    for (int i = 0; i < 5000; i++) big.insertEnd(i);
    bool ordered = (big.getSize() == 5000);
    SinglyNode<int>* cur = big.getHead();
    for (int i = 0; i < 5000 && ordered; i++, cur = cur->next) ordered = (cur->data == i);
    check("L39 5000 insertEnd calls keep order", ordered);
    int sum = 0;
    while (!big.isEmpty()) sum += big.deleteFront();
    check("L40 5000 deleteFront calls drain the list (sum = 12497500)", sum == 12497500);
}

static void testDoublyLinkedList() {
    section("Doubly Linked List");
    DoublyLinkedList<int> d;

    check("D1  new list is empty", d.isEmpty() && d.getSize() == 0);
    d.insertFront(2);
    { int e[] = {2}; check("D2  insertFront on empty -> [2]", dlistIs(d, e, 1)); }
    d.insertFront(1);
    { int e[] = {1, 2}; check("D3  insertFront(1) -> [1, 2]", dlistIs(d, e, 2)); }
    d.insertEnd(3);
    { int e[] = {1, 2, 3}; check("D4  insertEnd(3) -> [1, 2, 3]", dlistIs(d, e, 3)); }
    d.insertEnd(4);
    { int e[] = {1, 2, 3, 4}; check("D5  insertEnd(4) -> [1, 2, 3, 4], links agree both ways", dlistIs(d, e, 4)); }

    check("D6  get(0)..get(3) return 1, 2, 3, 4",
          d.get(0) == 1 && d.get(1) == 2 && d.get(2) == 3 && d.get(3) == 4);
    d.get(4);
    check("D7  get(size) sets error", d.hadError());
    d.get(-1);
    check("D8  get(-1) sets error", d.hadError());
    check("D9  search(3) finds index 2", d.search(3) == 2);
    check("D10 search(99) returns -1", d.search(99) == -1);

    check("D11 traverseForward prints [1, 2, 3, 4]", capture([&]() { d.traverseForward(); }) == "[1, 2, 3, 4]\n");
    check("D12 traverseBackward prints [4, 3, 2, 1]", capture([&]() { d.traverseBackward(); }) == "[4, 3, 2, 1]\n");

    int removed = d.deleteNode(d.getHead()->next);   // node holding 2
    { int e[] = {1, 3, 4}; check("D13 deleteNode(middle) removes 2", removed == 2 && dlistIs(d, e, 3)); }
    removed = d.deleteNode(d.getHead());
    { int e[] = {3, 4}; check("D14 deleteNode(head) removes 1", removed == 1 && dlistIs(d, e, 2)); }
    removed = d.deleteNode(d.getTail());
    { int e[] = {3}; check("D15 deleteNode(tail) removes 4", removed == 4 && dlistIs(d, e, 1)); }
    d.deleteNode(nullptr);
    check("D16 deleteNode(null) sets error and changes nothing", d.hadError() && d.getSize() == 1);

    removed = d.deleteFront();
    check("D17 deleteFront on a single item empties the list", removed == 3 && d.isEmpty() &&
                                                               d.getHead() == nullptr && d.getTail() == nullptr);
    d.deleteFront();
    check("D18 deleteFront on empty sets error", d.hadError());
    d.deleteEnd();
    check("D19 deleteEnd on empty sets error", d.hadError());

    d.insertEnd(1); d.insertEnd(2); d.insertEnd(3);
    removed = d.deleteEnd();
    { int e[] = {1, 2}; check("D20 deleteEnd removes 3 -> [1, 2]", removed == 3 && dlistIs(d, e, 2)); }
    removed = d.deleteFront();
    { int e[] = {2}; check("D21 deleteFront removes 1 -> [2]", removed == 1 && dlistIs(d, e, 1)); }
    removed = d.deleteEnd();
    check("D22 deleteEnd on a single item empties the list", removed == 2 && d.isEmpty());

    d.insertEnd(7);
    { int e[] = {7}; check("D23 insert after emptying works (head and tail were reset)", dlistIs(d, e, 1)); }
    d.clear();
    check("D24 clear empties the list", d.isEmpty() && d.getHead() == nullptr && d.getTail() == nullptr);
    check("D25 traverseForward on empty prints []", capture([&]() { d.traverseForward(); }) == "[]\n");
    check("D26 traverseBackward on empty prints []", capture([&]() { d.traverseBackward(); }) == "[]\n");

    // get() walks from the nearer end, so check it on a longer list.
    for (int i = 0; i < 101; i++) d.insertEnd(i);
    bool allOk = true;
    for (int i = 0; i < 101; i++) if (d.get(i) != i) allOk = false;
    check("D27 get(i) correct for every index of a 101-item list", allOk);

    DoublyLinkedList<int> copy(d);
    d.deleteFront();
    check("D28 copy constructor is independent of the original", copy.getSize() == 101 && d.getSize() == 100);
    DoublyLinkedList<int> assigned;
    assigned = copy;
    copy.clear();
    check("D29 assignment is independent of the original", assigned.getSize() == 101 && assigned.get(100) == 100);
}

static void testDynamicArray() {
    section("Dynamic Array");
    DynamicArray<int> a;

    check("A1  new array is empty with capacity 8", a.isEmpty() && a.getSize() == 0 && a.getCapacity() == 8);
    a.push(10);
    check("A2  push(10) on empty -> size 1, get(0) = 10", a.getSize() == 1 && a.get(0) == 10);
    for (int i = 1; i < 8; i++) a.push(10 + i);
    check("A3  8 pushes fit in the initial capacity", a.getSize() == 8 && a.getCapacity() == 8);
    a.push(18);
    check("A4  the 9th push doubles the capacity to 16", a.getSize() == 9 && a.getCapacity() == 16);
    bool intact = true;
    for (int i = 0; i < 9; i++) if (a.get(i) != 10 + i) intact = false;
    check("A5  old items survive the resize", intact);

    a.set(0, 99);
    check("A6  set(0, 99) replaces the first item", a.get(0) == 99);
    a.set(9, 1);
    check("A7  set(size) is rejected and sets error", a.hadError() && a.getSize() == 9);
    a.set(-1, 1);
    check("A8  set(-1) is rejected and sets error", a.hadError());
    a.get(9);
    check("A9  get(size) sets error", a.hadError());
    a.get(-1);
    check("A10 get(-1) sets error", a.hadError());

    a.swap(0, 8);
    check("A11 swap(0, 8) exchanges the first and last items", a.get(0) == 18 && a.get(8) == 99);
    a.swap(3, 3);
    check("A12 swap(i, i) changes nothing", a.get(3) == 13);
    a.swap(0, 9);
    check("A13 swap with an out-of-range index sets error and changes nothing", a.hadError() && a.get(0) == 18);
    a.swap(-1, 0);
    check("A14 swap(-1, 0) sets error", a.hadError());

    a[2] = 55;
    check("A15 operator[] reads and writes in place", a[2] == 55 && a.get(2) == 55);

    int last = a.pop();
    check("A16 pop returns the last item (99) and shrinks the array", last == 99 && a.getSize() == 8);

    DynamicArray<int> copy(a);
    a.set(0, -1);
    check("A17 copy constructor is independent of the original", copy.get(0) == 18 && copy.getSize() == 8);
    DynamicArray<int> assigned;
    assigned = a;
    a.set(0, -2);
    check("A18 assignment is independent of the original", assigned.get(0) == -1 && assigned.getSize() == 8);

    a.clear();
    check("A19 clear gives size 0", a.isEmpty());
    a.pop();
    check("A20 pop on empty sets error", a.hadError());
    check("A21 pop on empty returns default value 0", a.pop() == 0);

    a.push(5);
    check("A22 single item: push then pop returns it and leaves the array empty", a.pop() == 5 && a.isEmpty());

    DynamicArray<int> big(1);
    for (int i = 0; i < 20000; i++) big.push(i);
    bool fine = (big.getSize() == 20000);
    for (int i = 0; i < 20000 && fine; i++) fine = (big[i] == i);
    check("A23 20000 pushes from capacity 1 keep every value", fine);
    DynamicArray<int> zero(0);
    check("A24 a capacity of 0 falls back to 8", zero.getCapacity() == 8);
}

static void testStack() {
    section("Stack");
    Stack<int> s;

    check("S1  new stack is empty", s.isEmpty() && s.getSize() == 0);
    s.push(1);
    check("S2  push(1) -> top = 1, size 1", s.top() == 1 && s.getSize() == 1);
    s.push(2);
    check("S3  push(2) -> top = 2, size 2", s.top() == 2 && s.getSize() == 2);
    check("S4  top() does not remove the item", s.top() == 2 && s.getSize() == 2);
    int popped = s.pop();
    check("S5  pop returns 2 and top becomes 1", popped == 2 && s.top() == 1);
    popped = s.pop();
    check("S6  pop returns 1 and the stack is empty", popped == 1 && s.isEmpty());
    s.pop();
    check("S7  pop on empty sets error", s.hadError());
    s.top();
    check("S8  top on empty sets error", s.hadError());
    check("S9  pop on empty returns default value 0", s.pop() == 0);
    check("S10 isEmpty on empty is true", s.isEmpty());

    for (int i = 0; i < 1000; i++) s.push(i);
    bool lifo = (s.getSize() == 1000);
    for (int i = 999; i >= 0 && lifo; i--) lifo = (s.pop() == i);
    check("S11 1000 pushes come back out in reverse (LIFO) order", lifo && s.isEmpty());

    s.push(1); s.push(2); s.push(3);
    s.clear();
    check("S12 clear empties the stack", s.isEmpty() && s.getSize() == 0);
    s.push(9);
    check("S13 stack works normally after clear", s.top() == 9);
}

static void testQueue() {
    section("Queue");
    Queue<int> q;

    check("Q1  new queue is empty", q.isEmpty() && q.getSize() == 0);
    q.enqueue(1);
    check("Q2  enqueue(1) -> front = 1, size 1", q.front() == 1 && q.getSize() == 1);
    q.enqueue(2);
    check("Q3  enqueue(2) -> front still 1, size 2", q.front() == 1 && q.getSize() == 2);
    check("Q4  front() does not remove the item", q.front() == 1 && q.getSize() == 2);
    int out = q.dequeue();
    check("Q5  dequeue returns 1 and front becomes 2", out == 1 && q.front() == 2);
    out = q.dequeue();
    check("Q6  dequeue returns 2 and the queue is empty", out == 2 && q.isEmpty());
    q.dequeue();
    check("Q7  dequeue on empty sets error", q.hadError());
    q.front();
    check("Q8  front on empty sets error", q.hadError());
    check("Q9  dequeue on empty returns default value 0", q.dequeue() == 0);

    // Enqueue after the queue has been emptied (the rear pointer must have been reset).
    q.enqueue(7);
    q.enqueue(8);
    check("Q10 enqueue after emptying works", q.dequeue() == 7 && q.dequeue() == 8 && q.isEmpty());

    for (int i = 0; i < 1000; i++) q.enqueue(i);
    bool fifo = (q.getSize() == 1000);
    for (int i = 0; i < 1000 && fifo; i++) fifo = (q.dequeue() == i);
    check("Q11 1000 enqueues come back out in the same (FIFO) order", fifo && q.isEmpty());

    // Interleaved use, like a real service desk.
    q.enqueue(1); q.enqueue(2);
    int a = q.dequeue();
    q.enqueue(3);
    int b = q.dequeue();
    int c = q.dequeue();
    check("Q12 interleaved enqueue/dequeue keeps FIFO order", a == 1 && b == 2 && c == 3 && q.isEmpty());

    q.enqueue(10); q.enqueue(20); q.enqueue(30);
    int seen = 0;
    int total = 0;
    for (SinglyNode<int>* n = q.getFrontNode(); n != nullptr; n = n->next) { seen++; total += n->data; }
    check("Q13 getFrontNode walks all pending items without removing them", seen == 3 && total == 60 && q.getSize() == 3);

    q.clear();
    check("Q14 clear empties the queue", q.isEmpty() && q.getFrontNode() == nullptr);
    q.enqueue(5);
    check("Q15 queue works normally after clear", q.front() == 5);
}

int main() {
    dsVerbose = false;   // the tests trigger errors on purpose; keep the output clean

    cout << "Testing custom_ds.h" << endl;
    testLinkedList();
    testDoublyLinkedList();
    testDynamicArray();
    testStack();
    testQueue();

    cout << "\n-----------------------------------" << endl;
    cout << "Passed: " << passed << "   Failed: " << failed << endl;
    cout << (failed == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED") << endl;
    return failed == 0 ? 0 : 1;
}
