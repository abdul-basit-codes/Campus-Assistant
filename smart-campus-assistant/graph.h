// =============================================================================
// graph.h : Campus map (Module 5)
//
//   CampusGraph        weighted undirected graph, adjacency LIST (one linked list per building)
//   CampusGraphMatrix  the same map as an adjacency MATRIX (for the comparison in Section 5.2)
//   UnionFind          disjoint sets, used by Kruskal's algorithm
//
// Buildings are numbered 0, 1, 2, ... in the order they are added. A walkway joins two
// buildings and has a length in metres (a positive whole number).
//
// Algorithms (V = buildings, E = walkways)
// ------------------------------------------------------------------------------------------
// bfsShortestPath      route with the FEWEST walkways (uses the custom Queue)     list O(V + E)   matrix O(V^2)
// bfsOrder             visits every building reachable from a start, level by level
// dfsOrder             visits every reachable building, going deep first (recursion)
// isConnected          true if every building can be reached from building 0     (uses DFS)
// dijkstraShortestPath route with the SHORTEST DISTANCE in metres                 list O(V^2)     matrix O(V^2)
//                      (array version: no priority queue; V is small)
// primMst              cheapest set of walkways connecting everything             O(V^2)
// kruskalMst           same goal, edges sorted by length + union-find              O(E log E)
//
// Why the adjacency list for the campus: 24 buildings and 40 walkways is a SPARSE graph.
// The list stores 2E = 80 entries, the matrix V*V = 576 cells, and a traversal reads each list
// entry once but every matrix cell. The matrix answers "is there a walkway between A and B?" in
// O(1) while the list needs O(degree). runRepresentationComparison prints the counts.
//
// Nothing from the standard library is used except <iostream> and <iomanip>.
// =============================================================================
#ifndef GRAPH_H
#define GRAPH_H

#include <iostream>
#include <iomanip>
#include "custom_ds.h"
#include "student.h"     // NAME_LEN, copyName, lowerChar
#include "sorting.h"     // generic mergeSort (Kruskal sorts its edges with it)

using namespace std;

const int GRAPH_INF = 2000000000;   // "no route yet"

struct Neighbor {
    int to;
    int weight;
    Neighbor() : to(0), weight(0) {}
};

struct Edge {
    int u;          // always u < v when produced by this module
    int v;
    int weight;
    Edge() : u(0), v(0), weight(0) {}
};

inline int compareEdgeByWeight(const Edge& a, const Edge& b) {
    return (a.weight < b.weight) ? -1 : (a.weight > b.weight ? 1 : 0);
}

// Operation counts, so the algorithms can be compared (Section 8)
struct GraphStats {
    long long edgeChecks;       // adjacency entries (list) or matrix cells (matrix) examined
    long long selectionScans;   // vertices looked at while picking the next closest one (Dijkstra, Prim)
    long long sortComparisons;  // comparisons made while sorting the edges (Kruskal)
    long long edgesExamined;    // sorted edges looked at before the tree was complete (Kruskal)

    GraphStats() : edgeChecks(0), selectionScans(0), sortComparisons(0), edgesExamined(0) {}
    void reset() { edgeChecks = 0; selectionScans = 0; sortComparisons = 0; edgesExamined = 0; }
};

struct PathResult {
    bool found;
    int hops;                   // number of walkways on the route
    int meters;                 // total length of the route
    DynamicArray<int> path;     // building numbers from start to destination

    PathResult() : found(false), hops(0), meters(0) {}
};

struct MstResult {
    DynamicArray<Edge> edges;   // chosen walkways, in the order they were chosen
    int totalMeters;
    bool complete;              // true if the walkways connect every building (V - 1 edges)

    MstResult() : totalMeters(0), complete(false) {}
};

// ---------------------------------------------------------------------------
// Union-find (disjoint sets) with path compression and union by rank
//
// find(x)      representative of x's set, -1 if x is not a valid number     almost O(1)
// unite(a, b)  merges the two sets; false if already together or invalid     almost O(1)
// connected    true if a and b are in the same set
// ---------------------------------------------------------------------------
class UnionFind {
private:
    int n;
    int* parent;
    int* rankOf;
    int sets;

    UnionFind(const UnionFind&) = delete;
    UnionFind& operator=(const UnionFind&) = delete;

public:
    explicit UnionFind(int size) : n(size < 0 ? 0 : size), parent(nullptr), rankOf(nullptr), sets(0) {
        sets = n;
        parent = new int[n > 0 ? n : 1];
        rankOf = new int[n > 0 ? n : 1];
        for (int i = 0; i < n; i++) {
            parent[i] = i;
            rankOf[i] = 0;
        }
    }
    ~UnionFind() {
        delete[] parent;
        delete[] rankOf;
    }

    int find(int x) {
        if (x < 0 || x >= n) return -1;
        int root = x;
        while (parent[root] != root) root = parent[root];
        while (parent[x] != root) {          // path compression: point everything on the way at the root
            int next = parent[x];
            parent[x] = root;
            x = next;
        }
        return root;
    }

    bool unite(int a, int b) {
        int ra = find(a);
        int rb = find(b);
        if (ra < 0 || rb < 0 || ra == rb) return false;
        if (rankOf[ra] < rankOf[rb]) {
            parent[ra] = rb;
        } else if (rankOf[ra] > rankOf[rb]) {
            parent[rb] = ra;
        } else {
            parent[rb] = ra;
            rankOf[ra]++;
        }
        sets--;
        return true;
    }

    bool connected(int a, int b) {
        int ra = find(a);
        int rb = find(b);
        return ra >= 0 && ra == rb;
    }

    int getSetCount() const { return sets; }
    int getSize() const { return n; }
};

// ---------------------------------------------------------------------------
// Helpers shared by both representations
// ---------------------------------------------------------------------------
inline bool sameNameIgnoreCase(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (lowerChar(a[i]) != lowerChar(b[i])) return false;
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}

// Rebuilds the route from the predecessor array (pred[v] = building before v on the route).
inline void buildPathFromPred(const int* pred, int from, int to, DynamicArray<int>& out) {
    DynamicArray<int> backwards;
    int cur = to;
    while (cur != -1) {
        backwards.push(cur);
        if (cur == from) break;
        cur = pred[cur];
    }
    out.clear();
    for (int i = backwards.getSize() - 1; i >= 0; i--) out.push(backwards[i]);
}

struct BuildingName {
    char text[NAME_LEN];
    BuildingName() { text[0] = '\0'; }
};

// ---------------------------------------------------------------------------
// CampusGraph : adjacency list
// ---------------------------------------------------------------------------
class CampusGraph {
private:
    DynamicArray<BuildingName> names;
    DynamicArray<LinkedList<Neighbor> > adj;
    int walkwayCount;

    CampusGraph(const CampusGraph&) = delete;
    CampusGraph& operator=(const CampusGraph&) = delete;

    bool validId(int id) const { return id >= 0 && id < names.getSize(); }

    void dfsVisit(int u, bool* seen, DynamicArray<int>& order) const {
        seen[u] = true;
        order.push(u);
        for (SinglyNode<Neighbor>* e = adj[u].getHead(); e != nullptr; e = e->next) {
            if (!seen[e->data.to]) dfsVisit(e->data.to, seen, order);
        }
    }

    // Fills dist (metres, GRAPH_INF if unreachable) and pred for every building.
    void dijkstraCore(int from, int* dist, int* pred, GraphStats* st) const {
        int n = getBuildingCount();
        bool* done = new bool[n];
        for (int i = 0; i < n; i++) {
            dist[i] = GRAPH_INF;
            pred[i] = -1;
            done[i] = false;
        }
        dist[from] = 0;
        for (int round = 0; round < n; round++) {
            int u = -1;
            for (int i = 0; i < n; i++) {
                if (st != nullptr) st->selectionScans++;
                if (!done[i] && dist[i] < GRAPH_INF && (u < 0 || dist[i] < dist[u])) u = i;
            }
            if (u < 0) break;                    // everything left is unreachable
            done[u] = true;
            for (SinglyNode<Neighbor>* e = adj[u].getHead(); e != nullptr; e = e->next) {
                if (st != nullptr) st->edgeChecks++;
                int v = e->data.to;
                if (!done[v] && dist[u] + e->data.weight < dist[v]) {
                    dist[v] = dist[u] + e->data.weight;
                    pred[v] = u;
                }
            }
        }
        delete[] done;
    }

    int routeLength(const DynamicArray<int>& path) const {
        int total = 0;
        for (int i = 1; i < path.getSize(); i++) total += getWeight(path[i - 1], path[i]);
        return total;
    }

public:
    CampusGraph() : walkwayCount(0) {}

    // ----- building the map -------------------------------------------------
    // Returns the new building's number, or -1 if the name is empty or already used (ignoring case).
    int addBuilding(const char* name) {
        if (name == nullptr || name[0] == '\0') return -1;
        if (findBuilding(name) >= 0) return -1;
        BuildingName b;
        copyName(b.text, name);
        names.push(b);
        adj.push(LinkedList<Neighbor>());
        return names.getSize() - 1;
    }

    // Adds a two-way walkway. Refused (false) if a building number is invalid, both ends are the
    // same building, the length is not positive, or the walkway already exists.
    bool addWalkway(int a, int b, int meters) {
        if (!validId(a) || !validId(b) || a == b || meters <= 0) return false;
        if (hasWalkway(a, b)) return false;
        Neighbor toB;
        toB.to = b;
        toB.weight = meters;
        Neighbor toA;
        toA.to = a;
        toA.weight = meters;
        adj[a].insertEnd(toB);
        adj[b].insertEnd(toA);
        walkwayCount++;
        return true;
    }

    // ----- information --------------------------------------------------------
    int getBuildingCount() const { return names.getSize(); }
    int getWalkwayCount() const { return walkwayCount; }

    const char* getName(int id) const { return validId(id) ? names[id].text : ""; }

    int findBuilding(const char* name) const {
        for (int i = 0; i < names.getSize(); i++) {
            if (sameNameIgnoreCase(names[i].text, name)) return i;
        }
        return -1;
    }

    // Length of the walkway between a and b, or 0 if there is none.
    int getWeight(int a, int b) const {
        if (!validId(a) || !validId(b)) return 0;
        for (SinglyNode<Neighbor>* e = adj[a].getHead(); e != nullptr; e = e->next) {
            if (e->data.to == b) return e->data.weight;
        }
        return 0;
    }

    bool hasWalkway(int a, int b) const { return getWeight(a, b) > 0; }

    int degree(int id) const { return validId(id) ? adj[id].getSize() : 0; }

    const LinkedList<Neighbor>& neighbors(int id) const { return adj[id]; }

    // Every walkway once (u < v), in building order.
    void getWalkways(DynamicArray<Edge>& out) const {
        out.clear();
        for (int u = 0; u < getBuildingCount(); u++) {
            for (SinglyNode<Neighbor>* e = adj[u].getHead(); e != nullptr; e = e->next) {
                if (e->data.to > u) {
                    Edge edge;
                    edge.u = u;
                    edge.v = e->data.to;
                    edge.weight = e->data.weight;
                    out.push(edge);
                }
            }
        }
    }

    int totalWalkwayLength() const {
        int total = 0;
        for (int u = 0; u < getBuildingCount(); u++) {
            for (SinglyNode<Neighbor>* e = adj[u].getHead(); e != nullptr; e = e->next) {
                if (e->data.to > u) total += e->data.weight;
            }
        }
        return total;
    }

    // ----- breadth-first search -----------------------------------------------
    // The route with the fewest walkways. Neighbours are tried in the order the walkways were added.
    PathResult bfsShortestPath(int from, int to, GraphStats* st = nullptr) const {
        PathResult r;
        int n = getBuildingCount();
        if (!validId(from) || !validId(to)) return r;
        int* pred = new int[n];
        bool* seen = new bool[n];
        for (int i = 0; i < n; i++) {
            pred[i] = -1;
            seen[i] = false;
        }
        Queue<int> pending;
        seen[from] = true;
        pending.enqueue(from);
        bool reached = (from == to);
        while (!pending.isEmpty() && !reached) {
            int u = pending.dequeue();
            for (SinglyNode<Neighbor>* e = adj[u].getHead(); e != nullptr; e = e->next) {
                if (st != nullptr) st->edgeChecks++;
                int v = e->data.to;
                if (!seen[v]) {
                    seen[v] = true;
                    pred[v] = u;
                    if (v == to) {
                        reached = true;
                        break;
                    }
                    pending.enqueue(v);
                }
            }
        }
        if (reached) {
            r.found = true;
            buildPathFromPred(pred, from, to, r.path);
            r.hops = r.path.getSize() - 1;
            r.meters = routeLength(r.path);
        }
        delete[] pred;
        delete[] seen;
        return r;
    }

    // Visits every building reachable from start, nearest (fewest walkways) first. Returns how many.
    int bfsOrder(int start, DynamicArray<int>& order, GraphStats* st = nullptr) const {
        order.clear();
        int n = getBuildingCount();
        if (!validId(start)) return 0;
        bool* seen = new bool[n];
        for (int i = 0; i < n; i++) seen[i] = false;
        Queue<int> pending;
        seen[start] = true;
        pending.enqueue(start);
        while (!pending.isEmpty()) {
            int u = pending.dequeue();
            order.push(u);
            for (SinglyNode<Neighbor>* e = adj[u].getHead(); e != nullptr; e = e->next) {
                if (st != nullptr) st->edgeChecks++;
                if (!seen[e->data.to]) {
                    seen[e->data.to] = true;
                    pending.enqueue(e->data.to);
                }
            }
        }
        delete[] seen;
        return order.getSize();
    }

    // ----- depth-first search -------------------------------------------------
    // Visits every building reachable from start, going as deep as possible first. Returns how many.
    int dfsOrder(int start, DynamicArray<int>& order) const {
        order.clear();
        if (!validId(start)) return 0;
        int n = getBuildingCount();
        bool* seen = new bool[n];
        for (int i = 0; i < n; i++) seen[i] = false;
        dfsVisit(start, seen, order);
        delete[] seen;
        return order.getSize();
    }

    // True if every building can be reached from building 0 (an empty map counts as connected).
    bool isConnected() const {
        if (getBuildingCount() == 0) return true;
        DynamicArray<int> order;
        return dfsOrder(0, order) == getBuildingCount();
    }

    // Buildings that cannot be reached from start.
    int unreachableFrom(int start, DynamicArray<int>& out) const {
        out.clear();
        if (!validId(start)) return 0;
        int n = getBuildingCount();
        DynamicArray<int> order;
        dfsOrder(start, order);
        bool* seen = new bool[n];
        for (int i = 0; i < n; i++) seen[i] = false;
        for (int i = 0; i < order.getSize(); i++) seen[order[i]] = true;
        for (int i = 0; i < n; i++) if (!seen[i]) out.push(i);
        delete[] seen;
        return out.getSize();
    }

    // ----- Dijkstra -------------------------------------------------------------
    PathResult dijkstraShortestPath(int from, int to, GraphStats* st = nullptr) const {
        PathResult r;
        if (!validId(from) || !validId(to)) return r;
        int n = getBuildingCount();
        int* dist = new int[n];
        int* pred = new int[n];
        dijkstraCore(from, dist, pred, st);
        if (dist[to] < GRAPH_INF) {
            r.found = true;
            buildPathFromPred(pred, from, to, r.path);
            r.hops = r.path.getSize() - 1;
            r.meters = dist[to];
        }
        delete[] dist;
        delete[] pred;
        return r;
    }

    // Distance in metres from `from` to every building (-1 if unreachable).
    bool shortestDistancesFrom(int from, DynamicArray<int>& out, GraphStats* st = nullptr) const {
        out.clear();
        if (!validId(from)) return false;
        int n = getBuildingCount();
        int* dist = new int[n];
        int* pred = new int[n];
        dijkstraCore(from, dist, pred, st);
        for (int i = 0; i < n; i++) out.push(dist[i] < GRAPH_INF ? dist[i] : -1);
        delete[] dist;
        delete[] pred;
        return true;
    }

    // ----- minimum spanning tree ------------------------------------------------
    // Prim: grow one tree from `start`, always adding the cheapest walkway that reaches a new building.
    // If the map is not connected, only start's part is spanned and complete is false.
    MstResult primMst(int start = 0, GraphStats* st = nullptr) const {
        MstResult r;
        int n = getBuildingCount();
        if (n == 0) {
            r.complete = true;
            return r;
        }
        if (!validId(start)) return r;
        int* key = new int[n];
        int* parent = new int[n];
        bool* inTree = new bool[n];
        for (int i = 0; i < n; i++) {
            key[i] = GRAPH_INF;
            parent[i] = -1;
            inTree[i] = false;
        }
        key[start] = 0;
        for (int round = 0; round < n; round++) {
            int u = -1;
            for (int i = 0; i < n; i++) {
                if (st != nullptr) st->selectionScans++;
                if (!inTree[i] && key[i] < GRAPH_INF && (u < 0 || key[i] < key[u])) u = i;
            }
            if (u < 0) break;
            inTree[u] = true;
            if (parent[u] >= 0) {
                Edge e;
                e.u = (parent[u] < u) ? parent[u] : u;
                e.v = (parent[u] < u) ? u : parent[u];
                e.weight = key[u];
                r.edges.push(e);
                r.totalMeters += key[u];
            }
            for (SinglyNode<Neighbor>* e = adj[u].getHead(); e != nullptr; e = e->next) {
                if (st != nullptr) st->edgeChecks++;
                int v = e->data.to;
                if (!inTree[v] && e->data.weight < key[v]) {
                    key[v] = e->data.weight;
                    parent[v] = u;
                }
            }
        }
        r.complete = (r.edges.getSize() == n - 1);
        delete[] key;
        delete[] parent;
        delete[] inTree;
        return r;
    }

    // Kruskal: sort all walkways by length, then keep each one that joins two separate groups.
    // If the map is not connected the result is a spanning forest and complete is false.
    MstResult kruskalMst(GraphStats* st = nullptr) const {
        MstResult r;
        int n = getBuildingCount();
        DynamicArray<Edge> edges;
        getWalkways(edges);
        SortStats sortStats;
        mergeSort(edges, compareEdgeByWeight, sortStats);     // the generic merge sort from sorting.h
        if (st != nullptr) st->sortComparisons += sortStats.comparisons;

        UnionFind groups(n);
        for (int i = 0; i < edges.getSize(); i++) {
            if (n > 0 && r.edges.getSize() == n - 1) break;   // tree complete: no need to look further
            if (st != nullptr) st->edgesExamined++;
            if (groups.unite(edges[i].u, edges[i].v)) {
                r.edges.push(edges[i]);
                r.totalMeters += edges[i].weight;
            }
        }
        r.complete = (n == 0) ? true : (r.edges.getSize() == n - 1);
        return r;
    }

    // ----- printing ---------------------------------------------------------------
    void displayAdjacency() const {
        cout << "CAMPUS MAP: " << getBuildingCount() << " buildings, " << getWalkwayCount()
                  << " walkways (adjacency list)" << endl;
        for (int u = 0; u < getBuildingCount(); u++) {
            cout << "[" << u << "] " << names[u].text << " ->";
            for (SinglyNode<Neighbor>* e = adj[u].getHead(); e != nullptr; e = e->next) {
                cout << " " << names[e->data.to].text << " (" << e->data.weight << " m)";
                if (e->next != nullptr) cout << ",";
            }
            cout << endl;
        }
    }

    void displayPath(const PathResult& r) const {
        if (!r.found) {
            cout << "No route." << endl;
            return;
        }
        for (int i = 0; i < r.path.getSize(); i++) {
            cout << getName(r.path[i]);
            if (i + 1 < r.path.getSize()) cout << " -> ";
        }
        cout << "  (" << r.hops << " walkway" << (r.hops == 1 ? "" : "s") << ", " << r.meters << " m)" << endl;
    }

    void displayMst(const MstResult& r) const {
        for (int i = 0; i < r.edges.getSize(); i++) {
            cout << "  " << left << setw(18) << getName(r.edges[i].u) << " - "
                      << setw(18) << getName(r.edges[i].v) << right << setw(5) << r.edges[i].weight << " m"
                      << endl;
        }
        cout << "  Walkways chosen: " << r.edges.getSize() << ", total length: " << r.totalMeters << " m"
                  << (r.complete ? "" : "  (the map is NOT fully connected)") << endl;
    }

    // The small map used by the tests: 15 buildings and 27 walkways with distinct lengths (80..300 m).
    // (The program and the web page use loadCampusMap below.) Returns the number of walkways added.
    int loadSampleMap() {
        const char* buildings[] = {
            "Main Gate", "Admin Block", "Library", "CS Department", "EE Department", "ME Department",
            "Cafeteria", "Auditorium", "Sports Complex", "Boys Hostel", "Girls Hostel", "Mosque",
            "Parking Lot", "Medical Center", "Faculty Block"
        };
        for (int i = 0; i < 15; i++) addBuilding(buildings[i]);
        const int walkways[27][3] = {
            {0, 1, 120}, {0, 12, 90},  {0, 11, 210}, {1, 2, 150},  {1, 14, 95},  {1, 7, 180},
            {1, 12, 140}, {2, 3, 85},  {2, 4, 160},  {2, 6, 110},  {2, 14, 130}, {3, 4, 105},
            {3, 14, 175}, {3, 6, 125}, {4, 5, 100},  {4, 7, 190},  {5, 8, 250},  {5, 9, 280},
            {6, 9, 135},  {6, 10, 145}, {6, 13, 230}, {7, 8, 165}, {8, 9, 155},  {9, 10, 115},
            {10, 13, 200}, {11, 13, 300}, {11, 12, 170}
        };
        int added = 0;
        for (int i = 0; i < 27; i++) {
            if (addWalkway(walkways[i][0], walkways[i][1], walkways[i][2])) added++;
        }
        return added;
    }

    // The campus map used by the program and the web page: 24 buildings and 40 walkways with
    // distinct lengths (60..255 m). (loadSampleMap above is the smaller map the tests use.)
    // Returns the number of walkways added.
    int loadCampusMap() {
        const char* buildings[] = {
            "CS Department", "EE Department", "ME Department", "Civil Engineering",
            "Research Lab", "Innovation Hub", "Central Library", "Faculty Block",
            "Admin Block", "Business School", "Auditorium", "Convocation Hall",
            "Cafeteria", "Student Center", "Bookshop", "Mosque",
            "Sports Complex", "Cricket Ground", "Main Gate", "Parking Lot",
            "Bank", "Medical Center", "Boys Hostel", "Girls Hostel"
        };
        for (int i = 0; i < 24; i++) addBuilding(buildings[i]);
        const int walkways[40][3] = {
            {8, 9, 60}, {5, 11, 65}, {10, 11, 70}, {8, 14, 75}, {18, 19, 80},
            {14, 15, 85}, {0, 1, 90}, {13, 14, 95}, {2, 3, 100}, {3, 4, 105},
            {15, 16, 110}, {12, 13, 115}, {21, 22, 120}, {22, 23, 125}, {19, 20, 130},
            {1, 7, 135}, {20, 21, 140}, {6, 12, 145}, {7, 8, 150}, {10, 16, 155},
            {13, 19, 160}, {16, 17, 165}, {2, 8, 170}, {3, 9, 175}, {15, 21, 180},
            {4, 5, 185}, {0, 6, 190}, {9, 10, 195}, {9, 15, 200}, {11, 17, 205},
            {16, 22, 210}, {7, 13, 215}, {6, 7, 220}, {12, 18, 225}, {14, 20, 230},
            {1, 2, 235}, {10, 17, 240}, {17, 23, 245}, {9, 14, 250}, {4, 10, 255}
        };
        int added = 0;
        for (int i = 0; i < 40; i++) {
            if (addWalkway(walkways[i][0], walkways[i][1], walkways[i][2])) added++;
        }
        return added;
    }
};

// ---------------------------------------------------------------------------
// CampusGraphMatrix : the same map as an adjacency matrix
//   cell(a, b) = length in metres, or 0 if there is no walkway
// ---------------------------------------------------------------------------
class CampusGraphMatrix {
private:
    int n;
    int walkwayCount;
    int* cells;                 // n * n entries, row by row
    DynamicArray<BuildingName> names;

    CampusGraphMatrix(const CampusGraphMatrix&) = delete;
    CampusGraphMatrix& operator=(const CampusGraphMatrix&) = delete;

    bool validId(int id) const { return id >= 0 && id < n; }

    int routeLength(const DynamicArray<int>& path) const {
        int total = 0;
        for (int i = 1; i < path.getSize(); i++) total += getWeight(path[i - 1], path[i]);
        return total;
    }

public:
    // Copies the buildings and walkways of a list-based map.
    explicit CampusGraphMatrix(const CampusGraph& g) : n(g.getBuildingCount()), walkwayCount(g.getWalkwayCount()), cells(nullptr) {
        cells = new int[n > 0 ? n * n : 1];
        for (int i = 0; i < n * n; i++) cells[i] = 0;
        for (int u = 0; u < n; u++) {
            BuildingName b;
            copyName(b.text, g.getName(u));
            names.push(b);
            for (SinglyNode<Neighbor>* e = g.neighbors(u).getHead(); e != nullptr; e = e->next) {
                cells[u * n + e->data.to] = e->data.weight;
            }
        }
    }
    ~CampusGraphMatrix() { delete[] cells; }

    int getBuildingCount() const { return n; }
    int getWalkwayCount() const { return walkwayCount; }
    int memoryCells() const { return n * n; }
    const char* getName(int id) const { return validId(id) ? names[id].text : ""; }

    int getWeight(int a, int b) const { return (validId(a) && validId(b)) ? cells[a * n + b] : 0; }
    bool hasWalkway(int a, int b) const { return getWeight(a, b) > 0; }

    PathResult bfsShortestPath(int from, int to, GraphStats* st = nullptr) const {
        PathResult r;
        if (!validId(from) || !validId(to)) return r;
        int* pred = new int[n];
        bool* seen = new bool[n];
        for (int i = 0; i < n; i++) {
            pred[i] = -1;
            seen[i] = false;
        }
        Queue<int> pending;
        seen[from] = true;
        pending.enqueue(from);
        bool reached = (from == to);
        while (!pending.isEmpty() && !reached) {
            int u = pending.dequeue();
            for (int v = 0; v < n; v++) {             // the whole row has to be read
                if (st != nullptr) st->edgeChecks++;
                if (cells[u * n + v] > 0 && !seen[v]) {
                    seen[v] = true;
                    pred[v] = u;
                    if (v == to) {
                        reached = true;
                        break;
                    }
                    pending.enqueue(v);
                }
            }
        }
        if (reached) {
            r.found = true;
            buildPathFromPred(pred, from, to, r.path);
            r.hops = r.path.getSize() - 1;
            r.meters = routeLength(r.path);
        }
        delete[] pred;
        delete[] seen;
        return r;
    }

    int bfsOrder(int start, DynamicArray<int>& order, GraphStats* st = nullptr) const {
        order.clear();
        if (!validId(start)) return 0;
        bool* seen = new bool[n];
        for (int i = 0; i < n; i++) seen[i] = false;
        Queue<int> pending;
        seen[start] = true;
        pending.enqueue(start);
        while (!pending.isEmpty()) {
            int u = pending.dequeue();
            order.push(u);
            for (int v = 0; v < n; v++) {
                if (st != nullptr) st->edgeChecks++;
                if (cells[u * n + v] > 0 && !seen[v]) {
                    seen[v] = true;
                    pending.enqueue(v);
                }
            }
        }
        delete[] seen;
        return order.getSize();
    }

    bool shortestDistancesFrom(int from, DynamicArray<int>& out, GraphStats* st = nullptr) const {
        out.clear();
        if (!validId(from)) return false;
        int* dist = new int[n];
        bool* done = new bool[n];
        for (int i = 0; i < n; i++) {
            dist[i] = GRAPH_INF;
            done[i] = false;
        }
        dist[from] = 0;
        for (int round = 0; round < n; round++) {
            int u = -1;
            for (int i = 0; i < n; i++) {
                if (st != nullptr) st->selectionScans++;
                if (!done[i] && dist[i] < GRAPH_INF && (u < 0 || dist[i] < dist[u])) u = i;
            }
            if (u < 0) break;
            done[u] = true;
            for (int v = 0; v < n; v++) {
                if (st != nullptr) st->edgeChecks++;
                int w = cells[u * n + v];
                if (w > 0 && !done[v] && dist[u] + w < dist[v]) dist[v] = dist[u] + w;
            }
        }
        for (int i = 0; i < n; i++) out.push(dist[i] < GRAPH_INF ? dist[i] : -1);
        delete[] dist;
        delete[] done;
        return true;
    }

    PathResult dijkstraShortestPath(int from, int to, GraphStats* st = nullptr) const {
        PathResult r;
        if (!validId(from) || !validId(to)) return r;
        int* dist = new int[n];
        int* pred = new int[n];
        bool* done = new bool[n];
        for (int i = 0; i < n; i++) {
            dist[i] = GRAPH_INF;
            pred[i] = -1;
            done[i] = false;
        }
        dist[from] = 0;
        for (int round = 0; round < n; round++) {
            int u = -1;
            for (int i = 0; i < n; i++) {
                if (st != nullptr) st->selectionScans++;
                if (!done[i] && dist[i] < GRAPH_INF && (u < 0 || dist[i] < dist[u])) u = i;
            }
            if (u < 0) break;
            done[u] = true;
            for (int v = 0; v < n; v++) {
                if (st != nullptr) st->edgeChecks++;
                int w = cells[u * n + v];
                if (w > 0 && !done[v] && dist[u] + w < dist[v]) {
                    dist[v] = dist[u] + w;
                    pred[v] = u;
                }
            }
        }
        if (dist[to] < GRAPH_INF) {
            r.found = true;
            buildPathFromPred(pred, from, to, r.path);
            r.hops = r.path.getSize() - 1;
            r.meters = dist[to];
        }
        delete[] dist;
        delete[] pred;
        delete[] done;
        return r;
    }

    void display() const {
        cout << "ADJACENCY MATRIX (metres, '.' = no walkway)" << endl;
        cout << setw(4) << " ";
        for (int j = 0; j < n; j++) cout << setw(5) << j;
        cout << endl;
        for (int i = 0; i < n; i++) {
            cout << setw(4) << i;
            for (int j = 0; j < n; j++) {
                if (cells[i * n + j] > 0) cout << setw(5) << cells[i * n + j];
                else cout << setw(5) << ".";
            }
            cout << endl;
        }
    }
};

// ---------------------------------------------------------------------------
// Reports for Section 8 (graph results) and Section 5.2 (map representation, spanning tree method)
// ---------------------------------------------------------------------------

// BFS route (fewest walkways) and Dijkstra route (shortest distance) for the same pair.
inline void runRouteComparison(const CampusGraph& g, int from, int to) {
    cout << "ROUTE COMPARISON: " << g.getName(from) << " to " << g.getName(to) << endl;
    PathResult bfs = g.bfsShortestPath(from, to);
    PathResult dij = g.dijkstraShortestPath(from, to);
    cout << "BFS (fewest walkways):  ";
    g.displayPath(bfs);
    cout << "Dijkstra (shortest):    ";
    g.displayPath(dij);
    if (bfs.found && dij.found) {
        if (bfs.meters == dij.meters && bfs.hops == dij.hops) {
            cout << "Both methods found a route of the same length here." << endl;
        } else {
            cout << "The fewest-walkways route is " << (bfs.meters - dij.meters) << " m longer than the shortest route; "
                      << "the shortest route uses " << (dij.hops - bfs.hops) << " more walkway(s)." << endl;
        }
    }
}

// Prim and Kruskal on the same map, against the total length of all walkways.
inline void runMstComparison(const CampusGraph& g) {
    MstResult prim = g.primMst(0);
    MstResult kruskal = g.kruskalMst();
    int total = g.totalWalkwayLength();
    ios::fmtflags oldFlags = cout.flags();
    streamsize oldPrecision = cout.precision();

    cout << "SPANNING TREE COMPARISON (" << g.getBuildingCount() << " buildings, " << g.getWalkwayCount() << " walkways)\n" << endl;
    cout << "Prim (grown from " << g.getName(0) << "):" << endl;
    g.displayMst(prim);
    cout << "\nKruskal (shortest walkways first, union-find):" << endl;
    g.displayMst(kruskal);
    cout << "\nTotal length of ALL walkways:   " << total << " m" << endl;
    cout << "Cheapest connecting set (Prim): " << prim.totalMeters << " m";
    if (total > 0) cout << "  = " << fixed << setprecision(1) << (100.0 * prim.totalMeters / total) << "% of all walkways";
    cout << endl;
    cout << "Same total from both methods:   " << (prim.totalMeters == kruskal.totalMeters ? "yes" : "NO") << endl;

    cout.flags(oldFlags);
    cout.precision(oldPrecision);
}

// Adjacency list against adjacency matrix: memory and the work done by a full BFS and by Dijkstra.
inline void runRepresentationComparison(const CampusGraph& g) {
    CampusGraphMatrix m(g);
    GraphStats listBfs, matrixBfs, listDij, matrixDij;
    DynamicArray<int> orderList, orderMatrix, distList, distMatrix;
    g.bfsOrder(0, orderList, &listBfs);
    m.bfsOrder(0, orderMatrix, &matrixBfs);
    g.shortestDistancesFrom(0, distList, &listDij);
    m.shortestDistancesFrom(0, distMatrix, &matrixDij);

    // The two BFS runs may list the buildings in a different ORDER (the list tries walkways in the
    // order they were added, the matrix tries buildings in numerical order), and both orders are
    // correct. What must agree is WHICH buildings are reached and the Dijkstra distances.
    bool sameBuildings = (orderList.getSize() == orderMatrix.getSize());
    if (sameBuildings) {
        bool* inList = new bool[g.getBuildingCount() > 0 ? g.getBuildingCount() : 1];
        for (int i = 0; i < g.getBuildingCount(); i++) inList[i] = false;
        for (int i = 0; i < orderList.getSize(); i++) inList[orderList[i]] = true;
        for (int i = 0; i < orderMatrix.getSize(); i++) if (!inList[orderMatrix[i]]) sameBuildings = false;
        delete[] inList;
    }
    bool sameDistances = (distList.getSize() == distMatrix.getSize());
    for (int i = 0; sameDistances && i < distList.getSize(); i++) if (distList[i] != distMatrix[i]) sameDistances = false;

    cout << "MAP REPRESENTATION COMPARISON (" << g.getBuildingCount() << " buildings, " << g.getWalkwayCount() << " walkways)\n" << endl;
    cout << left << setw(36) << "" << right << setw(16) << "Adjacency list" << setw(18) << "Adjacency matrix" << endl;
    cout << left << setw(36) << "Entries stored" << right << setw(16) << (2 * g.getWalkwayCount())
              << setw(18) << m.memoryCells() << endl;
    cout << left << setw(36) << "Full BFS: entries examined" << right << setw(16) << listBfs.edgeChecks
              << setw(18) << matrixBfs.edgeChecks << endl;
    cout << left << setw(36) << "Dijkstra: entries examined" << right << setw(16) << listDij.edgeChecks
              << setw(18) << matrixDij.edgeChecks << endl;
    cout << left << setw(36) << "Dijkstra: closest-vertex scans" << right << setw(16) << listDij.selectionScans
              << setw(18) << matrixDij.selectionScans << endl;
    cout << "\nBFS reaches the same buildings from both: " << (sameBuildings ? "yes" : "NO") << endl;
    cout << "Dijkstra distances are identical in both:  " << (sameDistances ? "yes" : "NO") << endl;
    cout << "The matrix wins only for 'is there a walkway between A and B?' (1 look instead of up to degree)." << endl;
}

#endif // GRAPH_H
