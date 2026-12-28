// =============================================================================
// undo_redo.h : Undo and redo for record edits (Module 2)
//
// Two custom stacks (Stack<Action> from custom_ds.h) hold the history:
//
//   undoStack   actions that can be undone, most recent on top
//   redoStack   actions that were undone and can be re-applied
//
// Every edit goes through UndoRedoManager. After a successful edit the manager
// pushes an Action on the undo stack and empties the redo stack (once you make
// a new edit, the old "future" no longer makes sense).
//
//   undo: pop an Action from undoStack, reverse it, push it on redoStack
//   redo: pop an Action from redoStack, re-apply it, push it on undoStack
//
// Because actions are undone strictly last-in first-out, the list is always in
// exactly the state the action expects. The position (index) of an added or
// deleted record is stored, so undoing a delete puts the record back where it was.
//
// Operation                          Result                                         Time
// ---------------------------------  ---------------------------------------------  ----
// addStudent / deleteStudent /       edit applied and recorded -> true;             O(n)  (list search)
// modifyStudent                      edit refused (invalid, duplicate, missing)
//                                    -> false and nothing is recorded
// undo(records) / redo(records)      true if an action was reversed / re-applied;   O(n)
//                                    false if there is nothing to do, or the list
//                                    was changed behind the manager's back (the
//                                    action then stays where it was)
// canUndo, canRedo, undoCount,       as expected                                    O(1)
// redoCount
// peekUndo / peekRedo                copy of the next action, without moving it     O(1)
// clearHistory                       both stacks emptied                            O(n)
// =============================================================================
#ifndef UNDO_REDO_H
#define UNDO_REDO_H

#include <iostream>
#include "custom_ds.h"
#include "student.h"

using namespace std;

enum ActionType { ACTION_ADD = 0, ACTION_DELETE = 1, ACTION_MODIFY = 2 };

inline const char* actionTypeName(ActionType t) {
    if (t == ACTION_DELETE) return "DELETE";
    if (t == ACTION_MODIFY) return "MODIFY";
    return "ADD";
}

// One recorded edit.
//   ADD     after = the new record,   index = where it was inserted
//   DELETE  before = the removed one, index = where it was
//   MODIFY  before = old record,      after = new record
struct Action {
    ActionType type;
    Student before;
    Student after;
    int index;

    Action() : type(ACTION_ADD), index(0) {}
};

inline ostream& operator<<(ostream& os, const Action& a) {
    if (a.type == ACTION_ADD) {
        os << "ADD: " << a.after;
    } else if (a.type == ACTION_DELETE) {
        os << "DELETE: " << a.before << " (position " << a.index << ")";
    } else {
        os << "MODIFY: " << a.before << " -> " << a.after;
    }
    return os;
}

class UndoRedoManager {
private:
    Stack<Action> undoStack;
    Stack<Action> redoStack;

    void record(const Action& a) {
        undoStack.push(a);
        redoStack.clear();   // a new edit ends the old redo history
    }

public:
    // ----- edits that can be undone -----------------------------------------
    bool addStudent(StudentRecords& records, const Student& s) {
        int index = records.getCount();          // addStudent appends at the end
        if (!records.addStudent(s)) return false;
        Action a;
        a.type = ACTION_ADD;
        a.after = s;
        a.index = index;
        record(a);
        return true;
    }

    bool deleteStudent(StudentRecords& records, int id) {
        int index = records.indexOf(id);
        Student removed;
        if (!records.deleteStudent(id, &removed)) return false;
        Action a;
        a.type = ACTION_DELETE;
        a.before = removed;
        a.index = index;
        record(a);
        return true;
    }

    bool modifyStudent(StudentRecords& records, int id, const char* newName, float newCgpa) {
        Student before;
        if (!records.modifyStudent(id, newName, newCgpa, &before)) return false;
        Action a;
        a.type = ACTION_MODIFY;
        a.before = before;
        a.after = makeStudent(id, newName, newCgpa);
        record(a);
        return true;
    }

    // ----- undo / redo ------------------------------------------------------
    bool undo(StudentRecords& records, Action* undone = nullptr) {
        if (undoStack.isEmpty()) return false;
        Action a = undoStack.pop();
        bool ok = false;
        switch (a.type) {
            case ACTION_ADD:    ok = records.deleteStudent(a.after.id); break;
            case ACTION_DELETE: ok = records.addStudentAt(a.index, a.before); break;
            case ACTION_MODIFY: ok = records.modifyStudent(a.before.id, a.before.name, a.before.cgpa); break;
            default: break;
        }
        if (!ok) {              // the list no longer matches this action: keep it, report failure
            undoStack.push(a);
            return false;
        }
        redoStack.push(a);
        if (undone != nullptr) *undone = a;
        return true;
    }

    bool redo(StudentRecords& records, Action* redone = nullptr) {
        if (redoStack.isEmpty()) return false;
        Action a = redoStack.pop();
        bool ok = false;
        switch (a.type) {
            case ACTION_ADD:    ok = records.addStudentAt(a.index, a.after); break;
            case ACTION_DELETE: ok = records.deleteStudent(a.before.id); break;
            case ACTION_MODIFY: ok = records.modifyStudent(a.after.id, a.after.name, a.after.cgpa); break;
            default: break;
        }
        if (!ok) {
            redoStack.push(a);
            return false;
        }
        undoStack.push(a);
        if (redone != nullptr) *redone = a;
        return true;
    }

    // ----- inspection -------------------------------------------------------
    bool canUndo() const { return !undoStack.isEmpty(); }
    bool canRedo() const { return !redoStack.isEmpty(); }
    int undoCount() const { return undoStack.getSize(); }
    int redoCount() const { return redoStack.getSize(); }

    bool peekUndo(Action& out) const {
        if (undoStack.isEmpty()) return false;
        out = undoStack.top();
        return true;
    }

    bool peekRedo(Action& out) const {
        if (redoStack.isEmpty()) return false;
        out = redoStack.top();
        return true;
    }

    void clearHistory() {
        undoStack.clear();
        redoStack.clear();
    }
};

#endif // UNDO_REDO_H
