// =============================================================================
// custom_ds.h : Core data structures for the Smart Campus Assistant
//
// Everything here is written from scratch. No STL containers or algorithms.
// Only <iostream> is used (for printing).
//
// Contents
//   1. SinglyNode / LinkedList<T>       (singly linked list, head + tail pointers)
//   2. DoublyNode / DoublyLinkedList<T> (doubly linked list, head + tail pointers)
//   3. DynamicArray<T>                  (auto-resizing array)
//   4. Stack<T>                         (backed by LinkedList)
//   5. Queue<T>                         (backed by LinkedList)
//
// Error handling
//   An operation whose precondition is violated does not crash. It prints
//   "Error: ..." (if dsVerbose is true), returns T() for operations that return
//   an item, leaves the structure unchanged, and sets a flag. Call hadError()
//   right after the operation to find out whether it failed.
//
// Requirements on T
//   T must be default-constructible and copy-assignable.
//   search() needs operator== on T. display() needs operator<< on T.
// =============================================================================
#ifndef CUSTOM_DS_H
#define CUSTOM_DS_H

#include <iostream>

using namespace std;

// Set to false to silence error messages (the test harness does this).
inline bool dsVerbose = true;

inline void dsError(const char* msg) {
    if (dsVerbose) cout << "Error: " << msg << endl;
}

// =============================================================================
// 1. SINGLY LINKED LIST
//
// Operation            Precondition        Postcondition                          Time
// -------------------  ------------------  -------------------------------------  ----
// insertFront(item)    none                item at head, size++                   O(1)
// insertEnd(item)      none                item at tail, size++                   O(1)  (tail pointer)
// insertAt(i, item)    0 <= i <= size      item at position i, size++             O(n)
// deleteFront()        size > 0            head removed, size--, returns item     O(1)
// deleteEnd()          size > 0            tail removed, size--, returns item     O(n)
// deleteAt(i)          0 <= i < size       item i removed, size--, returns item   O(n)
// get(i)               0 <= i < size       returns copy of item i                 O(n)
// getPtr(i)            0 <= i < size       returns pointer to item i (or null)    O(n)
// search(item)         none                index of first match, or -1            O(n)
// isEmpty()            none                true if size == 0                      O(1)
// getSize()            none                number of items                        O(1)
// display()            none                prints [a, b, c]                       O(n)
// clear()              none                all nodes freed, size == 0             O(n)
// =============================================================================
template <typename T>
struct SinglyNode {
    T data;
    SinglyNode* next;
    explicit SinglyNode(const T& d) : data(d), next(nullptr) {}
};

template <typename T>
class LinkedList {
private:
    SinglyNode<T>* head;
    SinglyNode<T>* tail;
    int size;
    mutable bool error;

    void fail(const char* msg) const {
        error = true;
        dsError(msg);
    }

    // Caller guarantees 0 <= index < size.
    SinglyNode<T>* nodeAt(int index) const {
        SinglyNode<T>* cur = head;
        for (int i = 0; i < index; i++) cur = cur->next;
        return cur;
    }

    void copyFrom(const LinkedList& other) {
        for (SinglyNode<T>* n = other.head; n != nullptr; n = n->next) insertEnd(n->data);
    }

public:
    LinkedList() : head(nullptr), tail(nullptr), size(0), error(false) {}
    LinkedList(const LinkedList& other) : head(nullptr), tail(nullptr), size(0), error(false) {
        copyFrom(other);
    }
    LinkedList& operator=(const LinkedList& other) {
        if (this != &other) {
            clear();
            copyFrom(other);
        }
        return *this;
    }
    ~LinkedList() { clear(); }

    bool hadError() const { return error; }

    void insertFront(const T& item) {
        error = false;
        SinglyNode<T>* n = new SinglyNode<T>(item);
        n->next = head;
        head = n;
        if (tail == nullptr) tail = n;
        size++;
    }

    void insertEnd(const T& item) {
        error = false;
        SinglyNode<T>* n = new SinglyNode<T>(item);
        if (tail == nullptr) {
            head = tail = n;
        } else {
            tail->next = n;
            tail = n;
        }
        size++;
    }

    void insertAt(int index, const T& item) {
        error = false;
        if (index < 0 || index > size) {
            fail("index out of range");
            return;
        }
        if (index == 0) { insertFront(item); return; }
        if (index == size) { insertEnd(item); return; }
        SinglyNode<T>* prev = nodeAt(index - 1);
        SinglyNode<T>* n = new SinglyNode<T>(item);
        n->next = prev->next;
        prev->next = n;
        size++;
    }

    T deleteFront() {
        error = false;
        if (head == nullptr) {
            fail("list is empty");
            return T();
        }
        SinglyNode<T>* old = head;
        T item = old->data;
        head = head->next;
        if (head == nullptr) tail = nullptr;
        delete old;
        size--;
        return item;
    }

    T deleteEnd() {
        error = false;
        if (head == nullptr) {
            fail("list is empty");
            return T();
        }
        if (size == 1) return deleteFront();
        SinglyNode<T>* prev = nodeAt(size - 2);   // node just before the tail
        T item = tail->data;
        delete tail;
        tail = prev;
        tail->next = nullptr;
        size--;
        return item;
    }

    T deleteAt(int index) {
        error = false;
        if (index < 0 || index >= size) {
            fail("index out of range");
            return T();
        }
        if (index == 0) return deleteFront();
        if (index == size - 1) return deleteEnd();
        SinglyNode<T>* prev = nodeAt(index - 1);
        SinglyNode<T>* victim = prev->next;
        T item = victim->data;
        prev->next = victim->next;
        delete victim;
        size--;
        return item;
    }

    T get(int index) const {
        error = false;
        if (index < 0 || index >= size) {
            fail("index out of range");
            return T();
        }
        return nodeAt(index)->data;
    }

    T* getPtr(int index) const {
        error = false;
        if (index < 0 || index >= size) {
            fail("index out of range");
            return nullptr;
        }
        return &(nodeAt(index)->data);
    }

    int search(const T& item) const {
        error = false;
        int i = 0;
        for (SinglyNode<T>* n = head; n != nullptr; n = n->next, i++) {
            if (n->data == item) return i;
        }
        return -1;
    }

    bool isEmpty() const { return size == 0; }
    int getSize() const { return size; }

    // Gives callers a way to walk the list in O(n) (instead of calling get(i) in a loop).
    SinglyNode<T>* getHead() const { return head; }

    void display() const {
        cout << "[";
        for (SinglyNode<T>* n = head; n != nullptr; n = n->next) {
            cout << n->data;
            if (n->next != nullptr) cout << ", ";
        }
        cout << "]" << endl;
    }

    void clear() {
        while (head != nullptr) {
            SinglyNode<T>* old = head;
            head = head->next;
            delete old;
        }
        tail = nullptr;
        size = 0;
        error = false;
    }
};

// =============================================================================
// 2. DOUBLY LINKED LIST
//
// Operation            Precondition        Postcondition                          Time
// -------------------  ------------------  -------------------------------------  ----
// insertFront(item)    none                item at head (prev = null), size++     O(1)
// insertEnd(item)      none                item at tail, size++                   O(1)
// deleteFront()        size > 0            head removed, size--, returns item     O(1)
// deleteEnd()          size > 0            tail removed, size--, returns item     O(1)
// deleteNode(node*)    node is in the list node unlinked, size--, returns item     O(1)
// get(i)               0 <= i < size       returns copy of item i                 O(n)
// search(item)         none                index of first match, or -1            O(n)
// traverseForward()    none                prints head -> tail                    O(n)
// traverseBackward()   none                prints tail -> head                    O(n)
// isEmpty(), getSize() none                as expected                            O(1)
// clear()              none                all nodes freed, size == 0             O(n)
// =============================================================================
template <typename T>
struct DoublyNode {
    T data;
    DoublyNode* prev;
    DoublyNode* next;
    explicit DoublyNode(const T& d) : data(d), prev(nullptr), next(nullptr) {}
};

template <typename T>
class DoublyLinkedList {
private:
    DoublyNode<T>* head;
    DoublyNode<T>* tail;
    int size;
    mutable bool error;

    void fail(const char* msg) const {
        error = true;
        dsError(msg);
    }

    void copyFrom(const DoublyLinkedList& other) {
        for (DoublyNode<T>* n = other.head; n != nullptr; n = n->next) insertEnd(n->data);
    }

public:
    DoublyLinkedList() : head(nullptr), tail(nullptr), size(0), error(false) {}
    DoublyLinkedList(const DoublyLinkedList& other) : head(nullptr), tail(nullptr), size(0), error(false) {
        copyFrom(other);
    }
    DoublyLinkedList& operator=(const DoublyLinkedList& other) {
        if (this != &other) {
            clear();
            copyFrom(other);
        }
        return *this;
    }
    ~DoublyLinkedList() { clear(); }

    bool hadError() const { return error; }

    void insertFront(const T& item) {
        error = false;
        DoublyNode<T>* n = new DoublyNode<T>(item);
        n->next = head;
        if (head != nullptr) head->prev = n;
        head = n;
        if (tail == nullptr) tail = n;
        size++;
    }

    void insertEnd(const T& item) {
        error = false;
        DoublyNode<T>* n = new DoublyNode<T>(item);
        n->prev = tail;
        if (tail != nullptr) tail->next = n;
        tail = n;
        if (head == nullptr) head = n;
        size++;
    }

    // Unlinks one node. The caller must pass a node that belongs to this list.
    T deleteNode(DoublyNode<T>* node) {
        error = false;
        if (node == nullptr) {
            fail("node is null");
            return T();
        }
        T item = node->data;
        if (node->prev != nullptr) node->prev->next = node->next;
        else head = node->next;
        if (node->next != nullptr) node->next->prev = node->prev;
        else tail = node->prev;
        delete node;
        size--;
        return item;
    }

    T deleteFront() {
        error = false;
        if (head == nullptr) {
            fail("list is empty");
            return T();
        }
        return deleteNode(head);
    }

    T deleteEnd() {
        error = false;
        if (tail == nullptr) {
            fail("list is empty");
            return T();
        }
        return deleteNode(tail);
    }

    // Walks from whichever end is closer.
    T get(int index) const {
        error = false;
        if (index < 0 || index >= size) {
            fail("index out of range");
            return T();
        }
        DoublyNode<T>* cur;
        if (index < size / 2) {
            cur = head;
            for (int i = 0; i < index; i++) cur = cur->next;
        } else {
            cur = tail;
            for (int i = size - 1; i > index; i--) cur = cur->prev;
        }
        return cur->data;
    }

    int search(const T& item) const {
        error = false;
        int i = 0;
        for (DoublyNode<T>* n = head; n != nullptr; n = n->next, i++) {
            if (n->data == item) return i;
        }
        return -1;
    }

    bool isEmpty() const { return size == 0; }
    int getSize() const { return size; }
    DoublyNode<T>* getHead() const { return head; }
    DoublyNode<T>* getTail() const { return tail; }

    void traverseForward() const {
        cout << "[";
        for (DoublyNode<T>* n = head; n != nullptr; n = n->next) {
            cout << n->data;
            if (n->next != nullptr) cout << ", ";
        }
        cout << "]" << endl;
    }

    void traverseBackward() const {
        cout << "[";
        for (DoublyNode<T>* n = tail; n != nullptr; n = n->prev) {
            cout << n->data;
            if (n->prev != nullptr) cout << ", ";
        }
        cout << "]" << endl;
    }

    void clear() {
        while (head != nullptr) {
            DoublyNode<T>* old = head;
            head = head->next;
            delete old;
        }
        tail = nullptr;
        size = 0;
        error = false;
    }
};

// =============================================================================
// 3. DYNAMIC ARRAY
//
// Operation            Precondition        Postcondition                          Time
// -------------------  ------------------  -------------------------------------  ----
// push(item)           none                item appended, size++; capacity        amortized O(1)
//                                          doubles first if the array is full
// pop()                size > 0            last item removed, returns it          O(1)
// get(i)               0 <= i < size       returns copy of item i                 O(1)
// set(i, item)         0 <= i < size       item i replaced                        O(1)
// swap(i, j)           0 <= i,j < size     items i and j exchanged                O(1)
// operator[](i)        0 <= i < size       reference to item i, NOT bounds-       O(1)
//                                          checked (used inside sorting loops)
// getSize(), isEmpty() none                as expected                            O(1)
// clear()              none                size == 0 (capacity kept)              O(1)
// =============================================================================
template <typename T>
class DynamicArray {
private:
    T* data;
    int size;
    int capacity;
    mutable bool error;

    void fail(const char* msg) const {
        error = true;
        dsError(msg);
    }

    void growTo(int newCapacity) {
        T* bigger = new T[newCapacity];
        for (int i = 0; i < size; i++) bigger[i] = data[i];
        delete[] data;
        data = bigger;
        capacity = newCapacity;
    }

    void copyFrom(const DynamicArray& other) {
        capacity = other.capacity;
        size = other.size;
        data = new T[capacity];
        for (int i = 0; i < size; i++) data[i] = other.data[i];
    }

public:
    explicit DynamicArray(int initialCapacity = 8)
        : data(nullptr), size(0), capacity(initialCapacity > 0 ? initialCapacity : 8), error(false) {
        data = new T[capacity];
    }
    DynamicArray(const DynamicArray& other) : data(nullptr), size(0), capacity(0), error(false) {
        copyFrom(other);
    }
    DynamicArray& operator=(const DynamicArray& other) {
        if (this != &other) {
            delete[] data;
            copyFrom(other);
        }
        return *this;
    }
    ~DynamicArray() { delete[] data; }

    bool hadError() const { return error; }

    void push(const T& item) {
        error = false;
        if (size == capacity) growTo(capacity * 2);
        data[size++] = item;
    }

    T pop() {
        error = false;
        if (size == 0) {
            fail("array is empty");
            return T();
        }
        return data[--size];
    }

    T get(int index) const {
        error = false;
        if (index < 0 || index >= size) {
            fail("index out of range");
            return T();
        }
        return data[index];
    }

    void set(int index, const T& item) {
        error = false;
        if (index < 0 || index >= size) {
            fail("index out of range");
            return;
        }
        data[index] = item;
    }

    void swap(int i, int j) {
        error = false;
        if (i < 0 || i >= size || j < 0 || j >= size) {
            fail("index out of range");
            return;
        }
        T tmp = data[i];
        data[i] = data[j];
        data[j] = tmp;
    }

    T& operator[](int index) { return data[index]; }
    const T& operator[](int index) const { return data[index]; }

    int getSize() const { return size; }
    int getCapacity() const { return capacity; }
    bool isEmpty() const { return size == 0; }
    void clear() { size = 0; error = false; }
};

// =============================================================================
// 4. STACK (LIFO), backed by a singly linked list. Top of stack = list head.
//
// Operation            Precondition        Postcondition                          Time
// -------------------  ------------------  -------------------------------------  ----
// push(item)           none                item on top, size++                    O(1)
// pop()                stack not empty     top removed, size--, returns item      O(1)
// top()                stack not empty     returns top item (not removed)         O(1)
// isEmpty()            none                true if size == 0                      O(1)
// getSize()            none                number of items                        O(1)
// clear()              none                stack emptied                          O(n)
// =============================================================================
template <typename T>
class Stack {
private:
    LinkedList<T> list;
    mutable bool error;

    void fail(const char* msg) const {
        error = true;
        dsError(msg);
    }

public:
    Stack() : error(false) {}

    bool hadError() const { return error; }

    void push(const T& item) {
        error = false;
        list.insertFront(item);
    }

    T pop() {
        error = false;
        if (list.isEmpty()) {
            fail("stack is empty");
            return T();
        }
        return list.deleteFront();
    }

    T top() const {
        error = false;
        if (list.isEmpty()) {
            fail("stack is empty");
            return T();
        }
        return list.get(0);
    }

    bool isEmpty() const { return list.isEmpty(); }
    int getSize() const { return list.getSize(); }
    void clear() { list.clear(); error = false; }
};

// =============================================================================
// 5. QUEUE (FIFO), backed by a singly linked list.
//    Front of queue = list head, rear of queue = list tail.
//
// Operation            Precondition        Postcondition                          Time
// -------------------  ------------------  -------------------------------------  ----
// enqueue(item)        none                item at rear, size++                   O(1)
// dequeue()            queue not empty     front removed, size--, returns item    O(1)
// front()              queue not empty     returns front item (not removed)       O(1)
// isEmpty()            none                true if size == 0                      O(1)
// getSize()            none                number of items                        O(1)
// clear()              none                queue emptied                          O(n)
// =============================================================================
template <typename T>
class Queue {
private:
    LinkedList<T> list;
    mutable bool error;

    void fail(const char* msg) const {
        error = true;
        dsError(msg);
    }

public:
    Queue() : error(false) {}

    bool hadError() const { return error; }

    void enqueue(const T& item) {
        error = false;
        list.insertEnd(item);
    }

    T dequeue() {
        error = false;
        if (list.isEmpty()) {
            fail("queue is empty");
            return T();
        }
        return list.deleteFront();
    }

    T front() const {
        error = false;
        if (list.isEmpty()) {
            fail("queue is empty");
            return T();
        }
        return list.get(0);
    }

    bool isEmpty() const { return list.isEmpty(); }
    int getSize() const { return list.getSize(); }
    void clear() { list.clear(); error = false; }

    // Lets the service desk list all pending requests front to rear without removing them.
    SinglyNode<T>* getFrontNode() const { return list.getHead(); }
};

#endif // CUSTOM_DS_H
