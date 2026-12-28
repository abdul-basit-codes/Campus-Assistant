// =============================================================================
// test_data.h : Fixed test fixture (used only by the test programs)
//
// The original 40-student set. The tests assert exact values on it (first and last
// record, the four students sharing CGPA 3.50, and so on), so it must never change.
// The program itself uses the 65-student set in student.h (loadSampleData).
// =============================================================================
#ifndef TEST_DATA_H
#define TEST_DATA_H

#include "student.h"

using namespace std;

// Adds the 40 fixture records; returns how many were added.
inline int loadLegacyTestRecords(StudentRecords& records) {
    struct Row { int id; const char* name; float cgpa; };
    static const Row rows[] = {
            {4821, "Ahmed Raza", 3.45f}, {1307, "Ayesha Khan", 3.80f},
            {7742, "Bilal Hussain", 2.95f}, {2956, "Fatima Noor", 3.50f},
            {8103, "Hassan Ali", 3.10f}, {3568, "Zainab Malik", 3.92f},
            {5491, "Usman Tariq", 2.60f}, {9027, "Maryam Aslam", 3.50f},
            {1844, "Omar Farooq", 3.25f}, {6310, "Sana Iqbal", 3.70f},
            {2279, "Hamza Sheikh", 3.10f}, {7385, "Khadija Butt", 3.88f},
            {4106, "Ali Haider", 2.85f}, {8654, "Noor Fatima", 3.50f},
            {3092, "Saad Mehmood", 3.35f}, {5728, "Hira Javed", 3.65f},
            {1561, "Daniyal Ahmed", 3.00f}, {9340, "Iqra Shahid", 3.78f},
            {2683, "Faisal Rehman", 2.45f}, {6097, "Amna Siddiqui", 3.20f},
            {7219, "Talha Nasir", 3.20f}, {3845, "Rabia Anwar", 3.95f},
            {4472, "Imran Qureshi", 2.75f}, {8936, "Laiba Zahid", 3.55f},
            {1198, "Waqas Ahmad", 3.00f}, {5063, "Mehwish Riaz", 3.42f},
            {2410, "Shahzaib Khan", 3.15f}, {9785, "Anum Yousaf", 3.85f},
            {6824, "Kashif Mirza", 2.90f}, {3357, "Bushra Latif", 3.60f},
            {7561, "Adeel Abbasi", 3.30f}, {4639, "Tehreem Ali", 3.75f},
            {1923, "Rizwan Cheema", 2.70f}, {8248, "Sidra Aman", 3.50f},
            {2764, "Junaid Akhtar", 3.05f}, {5316, "Nimra Saleem", 3.90f},
            {9471, "Haris Mughal", 3.25f}, {3180, "Komal Rauf", 3.68f},
            {6502, "Fahad Gill", 2.55f}, {1675, "Sumaira Bashir", 3.40f}
    };
    int added = 0;
    int total = (int)(sizeof(rows) / sizeof(rows[0]));
    for (int i = 0; i < total; i++) {
        if (records.addStudent(makeStudent(rows[i].id, rows[i].name, rows[i].cgpa))) added++;
    }
    return added;
}

#endif // TEST_DATA_H
