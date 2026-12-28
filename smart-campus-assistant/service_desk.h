// =============================================================================
// service_desk.h : Service desk request queue (Module 2)
//
// Requests are served strictly first-in first-out, using the custom Queue<T>
// from custom_ds.h. Each request carries a priority label (Low / Normal / High)
// for information only: it is shown in the listing but does NOT change the
// serving order, because the assignment asks for a plain queue.
//
// Operation                       Result                                          Time
// ------------------------------  ----------------------------------------------  ----
// submitRequest(studentId, text,  request added at the rear, returns its unique   O(1)
//               priority)         request number; returns -1 and adds nothing if
//                                 studentId <= 0, text is empty or priority is not 1..3
// serveNext(&served)              front request removed (copied to served) -> true;  O(1)
//                                 false if no request is waiting
// peekNext(out)                   copy of the front request, not removed             O(1)
// getPendingCount(), isEmpty()    requests still waiting                             O(1)
// getServedCount()                requests served so far                             O(1)
// displayPending()                lists waiting requests front to rear               O(n)
// clearPending()                  all waiting requests dropped (numbers are not      O(n)
//                                 reused afterwards)
// =============================================================================
#ifndef SERVICE_DESK_H
#define SERVICE_DESK_H

#include <iostream>
#include <iomanip>
#include "custom_ds.h"
#include "student.h"   // for NAME_LEN and copyName

using namespace std;

const int PRIORITY_LOW = 1;
const int PRIORITY_NORMAL = 2;
const int PRIORITY_HIGH = 3;

inline const char* priorityName(int p) {
    if (p == PRIORITY_LOW) return "Low";
    if (p == PRIORITY_HIGH) return "High";
    return "Normal";
}

struct ServiceRequest {
    int requestId;
    int studentId;
    char description[NAME_LEN];
    int priority;

    ServiceRequest() : requestId(0), studentId(0), priority(PRIORITY_NORMAL) { description[0] = '\0'; }
};

class ServiceDesk {
private:
    Queue<ServiceRequest> pending;
    int nextRequestId;
    int servedTotal;

public:
    ServiceDesk() : nextRequestId(1), servedTotal(0) {}

    // Returns the new request number (1, 2, 3, ...) or -1 if the input is invalid.
    int submitRequest(int studentId, const char* description, int priority = PRIORITY_NORMAL) {
        if (studentId <= 0) return -1;
        if (description == nullptr || description[0] == '\0') return -1;
        if (priority < PRIORITY_LOW || priority > PRIORITY_HIGH) return -1;

        ServiceRequest r;
        r.requestId = nextRequestId++;
        r.studentId = studentId;
        copyName(r.description, description);   // same size and truncation rule as names
        r.priority = priority;
        pending.enqueue(r);
        return r.requestId;
    }

    bool serveNext(ServiceRequest* served = nullptr) {
        if (pending.isEmpty()) return false;
        ServiceRequest r = pending.dequeue();
        servedTotal++;
        if (served != nullptr) *served = r;
        return true;
    }

    bool peekNext(ServiceRequest& out) const {
        if (pending.isEmpty()) return false;
        out = pending.front();
        return true;
    }

    int getPendingCount() const { return pending.getSize(); }
    int getServedCount() const { return servedTotal; }
    bool isEmpty() const { return pending.isEmpty(); }

    void displayPending() const {
        if (pending.isEmpty()) {
            cout << "No pending requests." << endl;
            return;
        }
        cout << left << setw(6) << "Pos" << setw(8) << "Req#" << setw(10) << "Student"
                  << setw(10) << "Priority" << "Description" << endl;
        cout << "------------------------------------------------------------" << endl;
        int pos = 1;
        for (SinglyNode<ServiceRequest>* n = pending.getFrontNode(); n != nullptr; n = n->next, pos++) {
            cout << left << setw(6) << pos << setw(8) << n->data.requestId
                      << setw(10) << n->data.studentId << setw(10) << priorityName(n->data.priority)
                      << n->data.description << endl;
        }
        cout << "Pending: " << pending.getSize() << " request(s)" << endl;
    }

    void clearPending() { pending.clear(); }

    // Drops every waiting request of one student (used when that student is deleted).
    // The other requests keep their order. Returns how many were dropped.
    int removeRequestsOf(int studentId) {
        int dropped = 0;
        int waiting = pending.getSize();
        for (int i = 0; i < waiting; i++) {      // each request leaves the front once ...
            ServiceRequest r = pending.dequeue();
            if (r.studentId == studentId) dropped++;
            else pending.enqueue(r);             // ... and goes back to the rear unless it is dropped
        }
        return dropped;
    }

    // First waiting request (nullptr if none), for walking the queue without changing it.
    SinglyNode<ServiceRequest>* firstRequest() const { return pending.getFrontNode(); }
};

#endif // SERVICE_DESK_H
