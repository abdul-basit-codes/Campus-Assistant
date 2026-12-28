// =============================================================================
// database.h : One student database for the whole project
//
// Before this file, every module kept its own copy of the students. Now there is a
// single StudentDatabase and every module reads and changes students through it:
//
//   recordStore   the master list of students (linked list, Module 1)
//   idIndex       a hash table (separate chaining) that always holds the same students
//                 as the list, so lookups by ID are fast (Module 3)
//   history       undo and redo of edits (Module 2)
//   requests      the service desk queue (Module 2); a request belongs to a student
//   file          students.db, rewritten after every change, read again at start-up
//
// Rule: an insert, delete or edit is applied to ALL of these, or to none of them.
//
//   insert(s)           list + index + history + file
//   remove(id)          list + index + history + file, and the student's waiting
//                       service requests are dropped
//   modify(id, ...)     list + index + history + file
//   undo() / redo()     reverse or repeat the last edit in list + index + requests + file
//
// File format (plain text, one student per line):   id|cgpa|name
//
// Operation                Time
// -----------------------  ----------------------------------------------
// insert, modify, remove   O(n)   (the list is searched for the ID)
// undo, redo               O(n)
// save, open               O(n)
// isConsistent             O(n)
// =============================================================================
#ifndef DATABASE_H
#define DATABASE_H

#include <iostream>
#include <iomanip>
#include <fstream>
#include "custom_ds.h"
#include "student.h"
#include "undo_redo.h"
#include "service_desk.h"
#include "hash_table.h"

using namespace std;

const int INDEX_SLOTS = 101;   // size of the ID index (a prime number)

class StudentDatabase {
private:
    StudentRecords recordStore;
    HashTable idIndex;
    UndoRedoManager history;
    ServiceDesk requests;
    char filePath[NAME_LEN];       // empty = keep everything in memory only
    int droppedRequests;           // requests dropped by the most recent delete / undo / redo
    bool fileOk;                   // false if the last write to the file failed

    void rebuildIndex() {
        idIndex.clear();
        buildHashTable(idIndex, recordStore);
    }

    // Keeps the index and the service desk in step after undo (undoing = true) or redo.
    void applyToIndex(const Action& a, bool undoing) {
        droppedRequests = 0;
        if (a.type == ACTION_ADD) {
            if (undoing) {
                idIndex.remove(a.after.id);
                droppedRequests = requests.removeRequestsOf(a.after.id);
            } else {
                idIndex.insert(a.after);
            }
        } else if (a.type == ACTION_DELETE) {
            if (undoing) {
                idIndex.insert(a.before);
            } else {
                idIndex.remove(a.before.id);
                droppedRequests = requests.removeRequestsOf(a.before.id);
            }
        } else {
            const Student& now = undoing ? a.before : a.after;
            idIndex.remove(now.id);
            idIndex.insert(now);
        }
    }

    void save() {
        if (filePath[0] == '\0') return;
        ofstream out(filePath);
        if (!out) {
            fileOk = false;
            return;
        }
        for (SinglyNode<Student>* n = recordStore.getList().getHead(); n != nullptr; n = n->next) {
            out << n->data.id << '|' << fixed << setprecision(2) << n->data.cgpa << '|' << n->data.name << '\n';
        }
        fileOk = out.good();
    }

    // Reads the file into the list and the index. Returns how many students were read,
    // or -1 if the file does not exist.
    int loadFromFile() {
        ifstream in(filePath);
        if (!in) return -1;
        int loaded = 0;
        int id;
        float cgpa;
        char separator;
        char name[NAME_LEN];
        while (in >> id) {
            in.get(separator);
            if (!(in >> cgpa)) break;
            in.get(separator);
            in.getline(name, NAME_LEN);
            int len = 0;
            while (name[len] != '\0') len++;
            if (len > 0 && name[len - 1] == '\r') name[len - 1] = '\0';   // file saved on Windows
            Student s = makeStudent(id, name, cgpa);
            if (recordStore.addStudent(s)) {
                idIndex.insert(s);
                loaded++;
            }
            in.clear();
        }
        return loaded;
    }

public:
    explicit StudentDatabase(const char* path = "")
        : idIndex(HASH_CHAINING, INDEX_SLOTS), droppedRequests(0), fileOk(true) {
        copyName(filePath, path);
    }

    // ----- start-up -----------------------------------------------------------
    // Opens the database file. If there is none yet, the 65 sample students are loaded
    // and the file is created. Returns true if an existing file was read.
    bool open() {
        int loaded = loadFromFile();
        if (loaded >= 0) return true;
        loadSample();
        return false;
    }

    // Adds the 65 sample students that are not there yet. Returns how many were added.
    int loadSample() {
        int added = recordStore.loadSampleData();
        rebuildIndex();
        save();
        return added;
    }

    // Back to the 65 sample students: records, index, history and waiting requests.
    int resetToSample() {
        recordStore.clear();
        history.clearHistory();
        requests.clearPending();
        return loadSample();
    }

    // ----- edits (all structures change together) ------------------------------
    bool insert(const Student& s) {
        if (!history.addStudent(recordStore, s)) return false;
        idIndex.insert(s);
        save();
        return true;
    }

    bool remove(int id) {
        if (!history.deleteStudent(recordStore, id)) return false;
        idIndex.remove(id);
        droppedRequests = requests.removeRequestsOf(id);
        save();
        return true;
    }

    bool modify(int id, const char* newName, float newCgpa) {
        if (!history.modifyStudent(recordStore, id, newName, newCgpa)) return false;
        idIndex.remove(id);
        idIndex.insert(makeStudent(id, newName, newCgpa));
        save();
        return true;
    }

    bool undo(Action* undone = nullptr) {
        Action a;
        if (!history.undo(recordStore, &a)) return false;
        applyToIndex(a, true);
        save();
        if (undone != nullptr) *undone = a;
        return true;
    }

    bool redo(Action* redone = nullptr) {
        Action a;
        if (!history.redo(recordStore, &a)) return false;
        applyToIndex(a, false);
        save();
        if (redone != nullptr) *redone = a;
        return true;
    }

    // ----- service desk (a request must belong to a student who exists) --------
    // Returns the request number, -1 for invalid input, -2 if no such student.
    int submitRequest(int studentId, const char* description, int priority) {
        if (recordStore.findById(studentId) == nullptr) return -2;
        return requests.submitRequest(studentId, description, priority);
    }

    // ----- reading -------------------------------------------------------------
    const StudentRecords& records() const { return recordStore; }
    HashTable& index() { return idIndex; }
    ServiceDesk& desk() { return requests; }
    UndoRedoManager& undoManager() { return history; }
    int getCount() const { return recordStore.getCount(); }
    int getDroppedRequests() const { return droppedRequests; }
    bool fileWorks() const { return fileOk; }
    bool hasFile() const { return filePath[0] != '\0'; }
    const char* getFilePath() const { return filePath; }

    // True if the list and the index hold exactly the same students, and every
    // waiting request belongs to a student who still exists.
    bool isConsistent() {
        if (idIndex.getSize() != recordStore.getCount()) return false;
        for (SinglyNode<Student>* n = recordStore.getList().getHead(); n != nullptr; n = n->next) {
            Student found;
            if (!idIndex.search(n->data.id, &found)) return false;
            if (found.cgpa != n->data.cgpa || compareNames(found.name, n->data.name) != 0) return false;
        }
        for (SinglyNode<ServiceRequest>* r = requests.firstRequest(); r != nullptr; r = r->next) {
            if (recordStore.findById(r->data.studentId) == nullptr) return false;
        }
        return true;
    }
};

#endif // DATABASE_H
