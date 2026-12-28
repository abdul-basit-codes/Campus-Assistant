// =============================================================================
// test_graph.cpp : Test table for graph.h (campus map, BFS, DFS, Dijkstra, Prim, Kruskal)
//
// Build and run:
//   g++ -std=c++17 -Wall -Wextra -o test_graph test_graph.cpp && ./test_graph
//
// Each line prints PASS or FAIL; the exit code is 0 only if everything passed.
// Besides hand-worked answers, the tests check the algorithms against independent
// "oracles": Floyd-Warshall for distances, and brute force over all edge subsets for the
// spanning tree. (Test code may use <sstream> and <string>; the project modules do not.)
// =============================================================================
#include "graph.h"
#include "utils.h"
#include <sstream>
#include <string>

using namespace std;

static int passed = 0;
static int failed = 0;

static void check(const string& name, bool condition) {
    if (condition) passed++;
    else failed++;
    cout << (condition ? "  PASS  " : "  FAIL  ") << name << endl;
}

static void section(const char* title) {
    cout << "\n=== " << title << " ===" << endl;
}

template <typename F>
static string capture(F fn) {
    ostringstream buffer;
    streambuf* old = cout.rdbuf(buffer.rdbuf());
    fn();
    cout.rdbuf(old);
    return buffer.str();
}

static bool contains(const string& text, const char* part) {
    return text.find(part) != string::npos;
}

// "0 1 12 11 ..." for an array of building numbers
static string listOf(const DynamicArray<int>& a) {
    string s;
    for (int i = 0; i < a.getSize(); i++) {
        if (i > 0) s += " ";
        s += to_string(a[i]);
    }
    return s;
}

// ---------------------------------------------------------------------------
// Test helpers (oracles and checkers)
// ---------------------------------------------------------------------------
static void makeNamedBuildings(CampusGraph& g, int n) {
    for (int i = 0; i < n; i++) {
        char digits[12];
        intToStr(i, digits);
        char name[16] = "B";
        int len = 1;
        for (int k = 0; digits[k] != '\0'; k++) name[len++] = digits[k];
        name[len] = '\0';
        g.addBuilding(name);
    }
}

// All-pairs shortest distances (metres or hops) by Floyd-Warshall. -1 = unreachable. n*n ints.
static void floyd(const CampusGraph& g, int* d, bool hops) {
    int n = g.getBuildingCount();
    const long long INF = 1000000000LL;
    long long* t = new long long[n * n > 0 ? n * n : 1];
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            if (i == j) t[i * n + j] = 0;
            else if (g.hasWalkway(i, j)) t[i * n + j] = hops ? 1 : g.getWeight(i, j);
            else t[i * n + j] = INF;
        }
    for (int k = 0; k < n; k++)
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
                if (t[i * n + k] + t[k * n + j] < t[i * n + j]) t[i * n + j] = t[i * n + k] + t[k * n + j];
    for (int i = 0; i < n * n; i++) d[i] = (t[i] >= INF) ? -1 : (int)t[i];
    delete[] t;
}

// Is this a real route from `from` to `to` whose hops and metres are what the result says?
static bool routeIsValid(const CampusGraph& g, const PathResult& r, int from, int to) {
    if (!r.found) return false;
    if (r.path.getSize() < 1 || r.path[0] != from || r.path[r.path.getSize() - 1] != to) return false;
    if (r.hops != r.path.getSize() - 1) return false;
    int meters = 0;
    for (int i = 1; i < r.path.getSize(); i++) {
        int w = g.getWeight(r.path[i - 1], r.path[i]);
        if (w <= 0) return false;
        meters += w;
    }
    for (int i = 0; i < r.path.getSize(); i++)
        for (int j = i + 1; j < r.path.getSize(); j++)
            if (r.path[i] == r.path[j]) return false;           // no building twice
    return meters == r.meters;
}

static bool routeIsValidMatrix(const CampusGraphMatrix& m, const PathResult& r, int from, int to) {
    if (!r.found || r.path.getSize() < 1 || r.path[0] != from || r.path[r.path.getSize() - 1] != to) return false;
    int meters = 0;
    for (int i = 1; i < r.path.getSize(); i++) {
        int w = m.getWeight(r.path[i - 1], r.path[i]);
        if (w <= 0) return false;
        meters += w;
    }
    return r.hops == r.path.getSize() - 1 && meters == r.meters;
}

static bool sameEdgeSet(const MstResult& a, const MstResult& b) {
    if (a.edges.getSize() != b.edges.getSize()) return false;
    for (int i = 0; i < a.edges.getSize(); i++) {
        bool found = false;
        for (int j = 0; j < b.edges.getSize(); j++) {
            if (a.edges[i].u == b.edges[j].u && a.edges[i].v == b.edges[j].v && a.edges[i].weight == b.edges[j].weight) found = true;
        }
        if (!found) return false;
    }
    return true;
}

static int componentCount(const CampusGraph& g) {
    UnionFind uf(g.getBuildingCount());
    DynamicArray<Edge> edges;
    g.getWalkways(edges);
    for (int i = 0; i < edges.getSize(); i++) uf.unite(edges[i].u, edges[i].v);
    return uf.getSetCount();
}

// Cheapest set of exactly `want` walkways that contains no cycle, found by trying every subset.
// (A spanning tree when want = V - 1; a spanning forest when want = V - components.) -1 if none.
static int bruteForceMinForest(const CampusGraph& g, int want) {
    DynamicArray<Edge> edges;
    g.getWalkways(edges);
    int e = edges.getSize();
    int best = -1;
    for (long long mask = 0; mask < (1LL << e); mask++) {
        int bits = 0;
        for (int i = 0; i < e; i++) if (mask & (1LL << i)) bits++;
        if (bits != want) continue;
        UnionFind uf(g.getBuildingCount());
        bool acyclic = true;
        int total = 0;
        for (int i = 0; i < e && acyclic; i++) {
            if (mask & (1LL << i)) {
                if (!uf.unite(edges[i].u, edges[i].v)) acyclic = false;
                total += edges[i].weight;
            }
        }
        if (acyclic && (best < 0 || total < best)) best = total;
    }
    return best;
}

// Random map: a random spanning tree (so it is connected) plus `extra` random extra walkways.
static void buildRandomConnected(CampusGraph& g, int n, int extra, int maxWeight, Random& rng) {
    makeNamedBuildings(g, n);
    for (int i = 1; i < n; i++) g.addWalkway(i, rng.nextInt(0, i - 1), rng.nextInt(1, maxWeight));
    for (int k = 0; k < extra; k++) g.addWalkway(rng.nextInt(0, n - 1), rng.nextInt(0, n - 1), rng.nextInt(1, maxWeight));
}

// ---------------------------------------------------------------------------
static void testUnionFind() {
    section("UnionFind");
    UnionFind uf(5);
    check("UF1  new set of 5: 5 groups, size 5", uf.getSetCount() == 5 && uf.getSize() == 5);
    bool alone = true;
    for (int i = 0; i < 5; i++) {
        if (uf.find(i) != i) alone = false;
        for (int j = 0; j < 5; j++) if (uf.connected(i, j) != (i == j)) alone = false;
    }
    check("UF2  everyone starts alone: find(i) = i, only connected to itself", alone);
    check("UF3  unite(0, 1) merges two groups", uf.unite(0, 1) && uf.getSetCount() == 4 && uf.connected(0, 1) && uf.find(0) == uf.find(1));
    check("UF4  uniting two that are already together returns false", !uf.unite(0, 1) && !uf.unite(1, 0) && uf.getSetCount() == 4);
    check("UF5  unite(2, 3) and unite(3, 4) build a second group",
          uf.unite(2, 3) && uf.unite(3, 4) && uf.getSetCount() == 2 && uf.connected(2, 4) && !uf.connected(0, 4));
    check("UF6  uniting the two groups leaves one", uf.unite(1, 4) && uf.getSetCount() == 1 && uf.connected(0, 3) && uf.connected(2, 1));
    check("UF7  a cycle-closing unite is refused", !uf.unite(0, 4) && uf.getSetCount() == 1);
    check("UF8  invalid numbers: find gives -1, unite and connected give false, nothing changes",
          uf.find(-1) == -1 && uf.find(5) == -1 && !uf.unite(0, 9) && !uf.unite(-3, 1) && !uf.connected(-1, 0) && !uf.connected(0, 7) && uf.getSetCount() == 1);

    UnionFind none(0), neg(-4), one(1);
    check("UF9  size 0 and negative sizes give an empty structure", none.getSize() == 0 && none.getSetCount() == 0 && none.find(0) == -1 && neg.getSize() == 0);
    check("UF10 size 1: find(0) = 0, unite(0, 0) is refused", one.find(0) == 0 && !one.unite(0, 0) && one.getSetCount() == 1);

    // 20000 random unions checked against a slow, obviously correct labelling method
    Random rng(1234u);
    const int N = 2000;
    UnionFind big(N);
    int* label = new int[N];
    for (int i = 0; i < N; i++) label[i] = i;
    int groups = N;
    bool agree = true;
    for (int step = 0; step < 20000; step++) {
        int a = rng.nextInt(0, N - 1), b = rng.nextInt(0, N - 1);
        bool merged = big.unite(a, b);
        bool shouldMerge = (label[a] != label[b]);
        if (merged != shouldMerge) agree = false;
        if (shouldMerge) {
            int from = label[b], to = label[a];
            for (int i = 0; i < N; i++) if (label[i] == from) label[i] = to;
            groups--;
        }
    }
    for (int k = 0; k < 3000; k++) {
        int a = rng.nextInt(0, N - 1), b = rng.nextInt(0, N - 1);
        if (big.connected(a, b) != (label[a] == label[b])) agree = false;
    }
    check("UF11 20000 random unions agree with the simple labelling method (same answers, same group count)", agree && big.getSetCount() == groups);
    delete[] label;

    // A long chain of unions must still answer quickly and correctly (path compression)
    UnionFind chain(100000);
    for (int i = 1; i < 100000; i++) chain.unite(i - 1, i);
    check("UF12 a chain of 100000 unions ends as one group where both ends are connected",
          chain.getSetCount() == 1 && chain.connected(0, 99999) && chain.find(0) == chain.find(99999));
}

// ---------------------------------------------------------------------------
static void testBuildingTheMap() {
    section("Building a map and the empty map");

    CampusGraph e;
    check("GB1  an empty map has 0 buildings and 0 walkways", e.getBuildingCount() == 0 && e.getWalkwayCount() == 0);
    check("GB2  an empty map counts as connected and has total length 0", e.isConnected() && e.totalWalkwayLength() == 0);
    check("GB3  getName of an invalid number is an empty string; findBuilding finds nothing",
          string(e.getName(0)) == "" && string(e.getName(-1)) == "" && e.findBuilding("x") == -1);
    DynamicArray<int> order;
    check("GB4  searches on an empty map find nothing", !e.bfsShortestPath(0, 0).found && !e.dijkstraShortestPath(0, 0).found &&
                                                       e.bfsOrder(0, order) == 0 && e.dfsOrder(0, order) == 0);
    MstResult p = e.primMst(0), k = e.kruskalMst();
    check("GB5  an empty map has an empty, complete spanning tree (Prim and Kruskal)",
          p.edges.getSize() == 0 && p.complete && k.edges.getSize() == 0 && k.complete && p.totalMeters == 0 && k.totalMeters == 0);

    CampusGraph g;
    check("GB6  addBuilding returns 0, 1, 2 ...", g.addBuilding("Library") == 0 && g.addBuilding("Cafeteria") == 1 && g.addBuilding("Gate") == 2);
    check("GB7  a name already used (any case) is refused", g.addBuilding("Library") == -1 && g.addBuilding("library") == -1 &&
                                                          g.addBuilding("CAFETERIA") == -1 && g.getBuildingCount() == 3);
    check("GB8  empty and null names are refused", g.addBuilding("") == -1 && g.addBuilding(nullptr) == -1 && g.getBuildingCount() == 3);
    check("GB9  findBuilding ignores case and getName returns the stored name",
          g.findBuilding("gate") == 2 && g.findBuilding("LIBRARY") == 0 && string(g.getName(1)) == "Cafeteria" && g.findBuilding("Mosque") == -1);

    string longName(150, 'q');
    int id = g.addBuilding(longName.c_str());
    check("GB10 an over-long name is cut to 99 characters", id == 3 && string(g.getName(3)).size() == 99);

    check("GB11 addWalkway joins two buildings in both directions",
          g.addWalkway(0, 1, 100) && g.getWalkwayCount() == 1 && g.getWeight(0, 1) == 100 && g.getWeight(1, 0) == 100 &&
          g.hasWalkway(0, 1) && g.hasWalkway(1, 0));
    check("GB12 a repeated walkway is refused, in either direction, and the length is unchanged",
          !g.addWalkway(0, 1, 50) && !g.addWalkway(1, 0, 50) && g.getWalkwayCount() == 1 && g.getWeight(0, 1) == 100);
    check("GB13 a walkway from a building to itself is refused", !g.addWalkway(2, 2, 10) && g.getWalkwayCount() == 1);
    check("GB14 lengths of 0 or less are refused", !g.addWalkway(0, 2, 0) && !g.addWalkway(0, 2, -5) && g.getWalkwayCount() == 1);
    check("GB15 invalid building numbers are refused", !g.addWalkway(0, 9, 10) && !g.addWalkway(-1, 0, 10) && !g.addWalkway(9, 8, 10) && g.getWalkwayCount() == 1);
    check("GB16 getWeight is 0 where there is no walkway or the number is invalid",
          g.getWeight(0, 2) == 0 && g.getWeight(0, 99) == 0 && g.getWeight(-1, 0) == 0 && !g.hasWalkway(0, 2));
    g.addWalkway(1, 2, 70);
    check("GB17 degree counts the walkways at a building", g.degree(0) == 1 && g.degree(1) == 2 && g.degree(2) == 1 && g.degree(3) == 0 && g.degree(99) == 0);
    check("GB18 totalWalkwayLength counts each walkway once", g.totalWalkwayLength() == 170);
    DynamicArray<Edge> edges;
    g.getWalkways(edges);
    check("GB19 getWalkways lists each walkway once with u < v",
          edges.getSize() == 2 && edges[0].u == 0 && edges[0].v == 1 && edges[0].weight == 100 && edges[1].u == 1 && edges[1].v == 2 && edges[1].weight == 70);
    check("GB20 building 3 has no walkway, so the map is not connected", !g.isConnected());

    CampusGraph one;
    one.addBuilding("Only");
    PathResult self = one.bfsShortestPath(0, 0);
    PathResult selfD = one.dijkstraShortestPath(0, 0);
    check("GB21 a single building: connected, route to itself has 0 walkways and 0 m (BFS and Dijkstra)",
          one.isConnected() && self.found && self.hops == 0 && self.meters == 0 && self.path.getSize() == 1 && self.path[0] == 0 &&
          selfD.found && selfD.hops == 0 && selfD.meters == 0 && selfD.path.getSize() == 1);
    check("GB22 a single building has a complete spanning tree with no walkways",
          one.primMst(0).complete && one.primMst(0).edges.getSize() == 0 && one.kruskalMst().complete && one.kruskalMst().edges.getSize() == 0);
}

// ---------------------------------------------------------------------------
static void testSampleMap() {
    section("The sample campus map");
    CampusGraph g;
    check("SM1  loadSampleMap adds 27 walkways", g.loadSampleMap() == 27);
    check("SM2  15 buildings and 27 walkways (the assignment asks for at least 15 and 25)",
          g.getBuildingCount() == 15 && g.getWalkwayCount() == 27 && g.getBuildingCount() >= 15 && g.getWalkwayCount() >= 25);
    check("SM3  loading again adds nothing (names and walkways already exist)", g.loadSampleMap() == 0 && g.getBuildingCount() == 15 && g.getWalkwayCount() == 27);
    check("SM4  building names", string(g.getName(0)) == "Main Gate" && string(g.getName(2)) == "Library" &&
                                 string(g.getName(10)) == "Girls Hostel" && string(g.getName(13)) == "Medical Center" &&
                                 g.findBuilding("library") == 2 && g.findBuilding("Mosque") == 11);

    DynamicArray<Edge> edges;
    g.getWalkways(edges);
    bool distinct = true, inRange = true;
    for (int i = 0; i < edges.getSize(); i++) {
        if (edges[i].weight < 80 || edges[i].weight > 300) inRange = false;
        for (int j = i + 1; j < edges.getSize(); j++) if (edges[i].weight == edges[j].weight) distinct = false;
    }
    check("SM5  every walkway length is between 80 and 300 m", inRange && edges.getSize() == 27);
    check("SM6  all 27 lengths are different, so the cheapest spanning tree is unique", distinct);
    check("SM7  the map is connected", g.isConnected());
    check("SM8  total length of all walkways is 4310 m", g.totalWalkwayLength() == 4310);

    int degrees[15] = {3, 5, 5, 4, 4, 3, 5, 3, 3, 4, 3, 3, 3, 3, 3};
    bool degreesOk = true;
    int sum = 0;
    for (int i = 0; i < 15; i++) {
        if (g.degree(i) != degrees[i]) degreesOk = false;
        sum += g.degree(i);
    }
    check("SM9  degrees match the table and add up to 2 x 27 = 54", degreesOk && sum == 54);
    check("SM10 sample lengths: Gate-Admin 120 both ways, Library-CS 85, Mosque-Medical 300, Gate-ME none",
          g.getWeight(0, 1) == 120 && g.getWeight(1, 0) == 120 && g.getWeight(2, 3) == 85 && g.getWeight(11, 13) == 300 && g.getWeight(0, 5) == 0);

    string text = capture([&]() { g.displayAdjacency(); });
    check("SM11 displayAdjacency prints the heading and each building with its walkways",
          contains(text, "CAMPUS MAP: 15 buildings, 27 walkways") &&
          contains(text, "[0] Main Gate -> Admin Block (120 m), Parking Lot (90 m), Mosque (210 m)") &&
          contains(text, "[14] Faculty Block -> Admin Block (95 m), Library (130 m), CS Department (175 m)"));
}

// ---------------------------------------------------------------------------
static void testBfs() {
    section("BFS: fewest walkways");
    CampusGraph g;
    g.loadSampleMap();
    const int n = 15;

    PathResult r = g.bfsShortestPath(0, 10);   // Main Gate -> Girls Hostel
    check("BF1  Main Gate to Girls Hostel: 3 walkways via Mosque and Medical Center, 710 m",
          r.found && r.hops == 3 && r.meters == 710 && listOf(r.path) == "0 11 13 10");
    check("BF2  that route is a real route", routeIsValid(g, r, 0, 10));
    PathResult back = g.bfsShortestPath(10, 0);
    check("BF3  the reverse trip also needs 3 walkways", back.found && back.hops == 3 && routeIsValid(g, back, 10, 0));

    PathResult same = g.bfsShortestPath(4, 4);
    check("BF4  from a building to itself: found, 0 walkways, 0 m, path of one building", same.found && same.hops == 0 && same.meters == 0 && listOf(same.path) == "4");
    check("BF5  invalid building numbers give no route",
          !g.bfsShortestPath(-1, 3).found && !g.bfsShortestPath(3, 15).found && !g.bfsShortestPath(99, 99).found);
    PathResult adjacent = g.bfsShortestPath(0, 1);
    check("BF6  a neighbouring building is 1 walkway away", adjacent.found && adjacent.hops == 1 && adjacent.meters == 120 && listOf(adjacent.path) == "0 1");

    GraphStats early;
    g.bfsShortestPath(0, 1, &early);
    check("BF7  BFS stops as soon as the destination is found (Gate -> Admin needs just 1 check)", early.edgeChecks == 1);

    int* hopsOracle = new int[n * n];
    floyd(g, hopsOracle, true);
    bool allPairs = true, allValid = true;
    for (int a = 0; a < n; a++) {
        for (int b = 0; b < n; b++) {
            PathResult x = g.bfsShortestPath(a, b);
            if (!x.found || x.hops != hopsOracle[a * n + b]) allPairs = false;
            if (!routeIsValid(g, x, a, b)) allValid = false;
        }
    }
    check("BF8  all 225 pairs: BFS hop count equals the Floyd-Warshall answer", allPairs);
    check("BF9  all 225 pairs: every BFS route is valid (adjacent steps, no repeats, correct metres)", allValid);
    delete[] hopsOracle;

    DynamicArray<int> order;
    GraphStats full;
    int visited = g.bfsOrder(0, order, &full);
    check("BF10 bfsOrder from Main Gate visits all 15 in level order: 0 1 12 11 2 14 7 13 3 4 6 8 10 5 9",
          visited == 15 && listOf(order) == "0 1 12 11 2 14 7 13 3 4 6 8 10 5 9");
    check("BF11 a full BFS on the adjacency list examines each entry once: 2 x 27 = 54", full.edgeChecks == 54);
    check("BF12 bfsOrder from an invalid building visits nothing", g.bfsOrder(-2, order) == 0 && g.bfsOrder(15, order) == 0 && order.getSize() == 0);

    // levels never go down along the visiting order
    int* hopsFromGate = new int[n * n];
    floyd(g, hopsFromGate, true);
    g.bfsOrder(7, order);
    bool levels = true;
    for (int i = 1; i < order.getSize(); i++) if (hopsFromGate[7 * n + order[i]] < hopsFromGate[7 * n + order[i - 1]]) levels = false;
    check("BF13 BFS from the Auditorium visits buildings in non-decreasing number of walkways", levels && order.getSize() == 15);
    delete[] hopsFromGate;

    // Disconnected map
    CampusGraph d;
    makeNamedBuildings(d, 6);
    d.addWalkway(0, 1, 5);
    d.addWalkway(1, 2, 5);
    d.addWalkway(3, 4, 7);               // building 5 is isolated
    check("BF14 BFS to a building in another part of the map finds no route", !d.bfsShortestPath(0, 3).found && !d.bfsShortestPath(0, 5).found && !d.bfsShortestPath(5, 0).found);
    check("BF15 BFS inside one part still works", d.bfsShortestPath(0, 2).found && d.bfsShortestPath(0, 2).hops == 2 && d.bfsShortestPath(3, 4).hops == 1);
    check("BF16 bfsOrder only visits the start's own part (3, 2 and 1 buildings)",
          d.bfsOrder(0, order) == 3 && d.bfsOrder(3, order) == 2 && d.bfsOrder(5, order) == 1);
}

// ---------------------------------------------------------------------------
static void testDfs() {
    section("DFS: which buildings can be reached");
    CampusGraph g;
    g.loadSampleMap();
    DynamicArray<int> order;

    check("DF1  DFS from Main Gate visits all 15 in the order 0 1 2 3 4 5 8 7 9 6 10 13 11 12 14",
          g.dfsOrder(0, order) == 15 && listOf(order) == "0 1 2 3 4 5 8 7 9 6 10 13 11 12 14");
    check("DF2  DFS from any building reaches all 15 (checked for every start)", [&]() {
        for (int s = 0; s < 15; s++) {
            if (g.dfsOrder(s, order) != 15 || order[0] != s) return false;
            bool seen[15] = {false};
            for (int i = 0; i < 15; i++) {
                if (seen[order[i]]) return false;      // no building visited twice
                seen[order[i]] = true;
            }
        }
        return true;
    }());
    check("DF3  DFS from an invalid building visits nothing", g.dfsOrder(-1, order) == 0 && g.dfsOrder(15, order) == 0 && order.getSize() == 0);
    check("DF4  the sample map is connected and nothing is unreachable", g.isConnected() && g.unreachableFrom(0, order) == 0 && order.getSize() == 0);

    CampusGraph d;
    makeNamedBuildings(d, 6);
    d.addWalkway(0, 1, 5);
    d.addWalkway(1, 2, 5);
    d.addWalkway(3, 4, 7);
    check("DF5  a map in three parts is not connected", !d.isConnected());
    check("DF6  DFS visits only the start's part: from 0 -> 3 buildings (0 1 2), from 3 -> 2, from 5 -> 1",
          d.dfsOrder(0, order) == 3 && listOf(order) == "0 1 2" && d.dfsOrder(3, order) == 2 && d.dfsOrder(5, order) == 1);
    check("DF7  unreachableFrom lists the buildings that cannot be reached: from 0 -> 3 4 5",
          d.unreachableFrom(0, order) == 3 && listOf(order) == "3 4 5");
    check("DF8  unreachableFrom from 5 lists everything else", d.unreachableFrom(5, order) == 5 && listOf(order) == "0 1 2 3 4");
    check("DF9  unreachableFrom with an invalid start returns 0", d.unreachableFrom(-1, order) == 0 && d.unreachableFrom(6, order) == 0);

    // A very long path: DFS goes 5000 levels deep
    CampusGraph chain;
    makeNamedBuildings(chain, 5000);
    for (int i = 1; i < 5000; i++) chain.addWalkway(i - 1, i, 1);
    bool inOrder = (chain.dfsOrder(0, order) == 5000);
    for (int i = 0; i < order.getSize() && inOrder; i++) if (order[i] != i) inOrder = false;
    check("DF10 a path of 5000 buildings: DFS (recursion 5000 deep) visits all of them in order", inOrder && chain.isConnected());
    check("DF11 BFS and Dijkstra also handle that long path (4999 walkways, 4999 m)",
          chain.bfsShortestPath(0, 4999).hops == 4999 && chain.dijkstraShortestPath(0, 4999).meters == 4999);
}

// ---------------------------------------------------------------------------
static void testDijkstra() {
    section("Dijkstra: shortest distance");
    CampusGraph g;
    g.loadSampleMap();
    const int n = 15;

    PathResult r = g.dijkstraShortestPath(0, 10);
    check("DJ1  Main Gate to Girls Hostel: 4 walkways via Admin Block, Library, Cafeteria, 525 m",
          r.found && r.hops == 4 && r.meters == 525 && listOf(r.path) == "0 1 2 6 10");
    check("DJ2  that route is a real route", routeIsValid(g, r, 0, 10));

    PathResult bfs = g.bfsShortestPath(0, 10);
    check("DJ3  for the same pair BFS has fewer walkways (3 vs 4) but a longer distance (710 vs 525 m)",
          bfs.hops < r.hops && bfs.meters > r.meters && bfs.meters - r.meters == 185);

    DynamicArray<int> dist;
    check("DJ4  distances from Main Gate: Library 270, Cafeteria 380, Medical Center 510, Sports Complex 465, itself 0",
          g.shortestDistancesFrom(0, dist) && dist.getSize() == 15 && dist[2] == 270 && dist[6] == 380 && dist[13] == 510 && dist[8] == 465 && dist[0] == 0);

    int* oracle = new int[n * n];
    floyd(g, oracle, false);
    bool allDistances = true, allRoutes = true, allBeatBfs = true;
    for (int a = 0; a < n; a++) {
        g.shortestDistancesFrom(a, dist);
        for (int b = 0; b < n; b++) {
            if (dist[b] != oracle[a * n + b]) allDistances = false;
            PathResult x = g.dijkstraShortestPath(a, b);
            if (!x.found || x.meters != oracle[a * n + b] || !routeIsValid(g, x, a, b)) allRoutes = false;
            PathResult y = g.bfsShortestPath(a, b);
            if (x.meters > y.meters || y.hops > x.hops) allBeatBfs = false;
        }
    }
    check("DJ5  all 225 distances from shortestDistancesFrom equal the Floyd-Warshall answer", allDistances);
    check("DJ6  all 225 Dijkstra routes are valid and have exactly the Floyd-Warshall length", allRoutes);
    check("DJ7  for every pair: Dijkstra never longer in metres than BFS, BFS never longer in walkways than Dijkstra", allBeatBfs);
    delete[] oracle;

    check("DJ8  route from a building to itself: found, 0 walkways, 0 m", g.dijkstraShortestPath(5, 5).found && g.dijkstraShortestPath(5, 5).meters == 0 && g.dijkstraShortestPath(5, 5).hops == 0);
    check("DJ9  invalid building numbers give no route and no distances",
          !g.dijkstraShortestPath(-1, 2).found && !g.dijkstraShortestPath(2, 15).found && !g.shortestDistancesFrom(15, dist) && dist.getSize() == 0);

    GraphStats st;
    g.dijkstraShortestPath(0, 10, &st);
    check("DJ10 on the adjacency list Dijkstra examines each entry once (54) and does 15 scans of 15 vertices (225)", st.edgeChecks == 54 && st.selectionScans == 225);

    CampusGraph d;
    makeNamedBuildings(d, 6);
    d.addWalkway(0, 1, 5);
    d.addWalkway(1, 2, 5);
    d.addWalkway(3, 4, 7);
    check("DJ11 unreachable buildings: no route", !d.dijkstraShortestPath(0, 3).found && !d.dijkstraShortestPath(0, 5).found);
    check("DJ12 shortestDistancesFrom marks unreachable buildings with -1: 0 5 10 -1 -1 -1",
          d.shortestDistancesFrom(0, dist) && listOf(dist) == "0 5 10 -1 -1 -1");

    // A graph where the direct walkway is not the shortest way
    CampusGraph t;
    makeNamedBuildings(t, 3);
    t.addWalkway(0, 2, 100);
    t.addWalkway(0, 1, 30);
    t.addWalkway(1, 2, 40);
    PathResult detour = t.dijkstraShortestPath(0, 2);
    check("DJ13 a detour beats a long direct walkway: 0 -> 1 -> 2 is 70 m, not 100 m", detour.meters == 70 && listOf(detour.path) == "0 1 2");
    check("DJ14 BFS prefers the direct walkway (1 walkway, 100 m)", t.bfsShortestPath(0, 2).hops == 1 && t.bfsShortestPath(0, 2).meters == 100);
}

// ---------------------------------------------------------------------------
static void testSpanningTree() {
    section("Minimum spanning tree: Prim and Kruskal");
    CampusGraph g;
    g.loadSampleMap();

    MstResult prim = g.primMst(0);
    MstResult kruskal = g.kruskalMst();

    check("MS1  Prim: 14 walkways (V - 1), total 1775 m, complete", prim.edges.getSize() == 14 && prim.totalMeters == 1775 && prim.complete);
    check("MS2  Kruskal: 14 walkways, total 1775 m, complete", kruskal.edges.getSize() == 14 && kruskal.totalMeters == 1775 && kruskal.complete);
    check("MS3  both methods choose exactly the same walkways (the lengths are all different, so the cheapest tree is unique)", sameEdgeSet(prim, kruskal));

    // exact sequences
    const int primExpected[14][3] = {{0, 12, 90}, {0, 1, 120}, {1, 14, 95}, {2, 14, 130}, {2, 3, 85}, {3, 4, 105}, {4, 5, 100},
                                     {2, 6, 110}, {6, 9, 135}, {9, 10, 115}, {8, 9, 155}, {7, 8, 165}, {11, 12, 170}, {10, 13, 200}};
    bool primSeq = true;
    for (int i = 0; i < 14; i++)
        if (prim.edges[i].u != primExpected[i][0] || prim.edges[i].v != primExpected[i][1] || prim.edges[i].weight != primExpected[i][2]) primSeq = false;
    check("MS4  Prim adds walkways in this order: Gate-Parking 90, Gate-Admin 120, Admin-Faculty 95, Library-Faculty 130 ...", primSeq);

    const int kruskalExpected[14][3] = {{2, 3, 85}, {0, 12, 90}, {1, 14, 95}, {4, 5, 100}, {3, 4, 105}, {2, 6, 110}, {9, 10, 115},
                                        {0, 1, 120}, {2, 14, 130}, {6, 9, 135}, {8, 9, 155}, {7, 8, 165}, {11, 12, 170}, {10, 13, 200}};
    bool kruskalSeq = true;
    for (int i = 0; i < 14; i++)
        if (kruskal.edges[i].u != kruskalExpected[i][0] || kruskal.edges[i].v != kruskalExpected[i][1] || kruskal.edges[i].weight != kruskalExpected[i][2]) kruskalSeq = false;
    check("MS5  Kruskal adds walkways shortest first: 85, 90, 95, 100, 105, 110, 115, 120, 130, 135, 155, 165, 170, 200", kruskalSeq);
    bool ascending = true;
    for (int i = 1; i < 14; i++) if (kruskal.edges[i].weight < kruskal.edges[i - 1].weight) ascending = false;
    check("MS6  Kruskal's chosen walkways are in ascending length", ascending);

    // the result really is a spanning tree
    UnionFind check1(15);
    bool acyclicSpanning = true;
    for (int i = 0; i < prim.edges.getSize(); i++) if (!check1.unite(prim.edges[i].u, prim.edges[i].v)) acyclicSpanning = false;
    check("MS7  Prim's walkways contain no cycle and connect all 15 buildings", acyclicSpanning && check1.getSetCount() == 1);
    int allWalkways = g.totalWalkwayLength();
    check("MS8  the spanning tree is 1775 of 4310 m (41%): the other 2535 m of walkways are not needed to connect everything",
          allWalkways == 4310 && prim.totalMeters * 100 / allWalkways == 41 && allWalkways - prim.totalMeters == 2535);

    bool anyStart = true;
    for (int s = 0; s < 15; s++) {
        MstResult x = g.primMst(s);
        if (x.totalMeters != 1775 || !x.complete || !sameEdgeSet(x, kruskal)) anyStart = false;
    }
    check("MS9  Prim gives the same tree whichever building it starts from (all 15 starts)", anyStart);

    GraphStats pst, kst;
    g.primMst(0, &pst);
    g.kruskalMst(&kst);
    check("MS10 Prim (array version): 54 entries examined, 225 closest-vertex scans", pst.edgeChecks == 54 && pst.selectionScans == 225);
    check("MS11 Kruskal looks at 22 of the 27 sorted walkways before the tree is complete", kst.edgesExamined == 22);
    check("MS12 Kruskal's sort of 27 walkways uses between 1 and 135 comparisons", kst.sortComparisons >= 1 && kst.sortComparisons <= 135);

    check("MS13 primMst with an invalid start returns an empty, incomplete result",
          !g.primMst(-1).complete && g.primMst(-1).edges.getSize() == 0 && !g.primMst(15).complete && g.primMst(15).edges.getSize() == 0);

    // Equal lengths: the totals must still agree
    CampusGraph tie;
    makeNamedBuildings(tie, 3);
    tie.addWalkway(0, 1, 5);
    tie.addWalkway(1, 2, 5);
    tie.addWalkway(0, 2, 5);
    check("MS14 a triangle with three equal walkways: both methods give 2 walkways and 10 m",
          tie.primMst(0).edges.getSize() == 2 && tie.primMst(0).totalMeters == 10 && tie.kruskalMst().edges.getSize() == 2 && tie.kruskalMst().totalMeters == 10);
    CampusGraph square;
    makeNamedBuildings(square, 4);
    square.addWalkway(0, 1, 4);
    square.addWalkway(1, 2, 4);
    square.addWalkway(2, 3, 4);
    square.addWalkway(3, 0, 4);
    square.addWalkway(0, 2, 7);
    check("MS15 a square with equal sides and a longer diagonal: total 12 m from both methods, diagonal never used",
          square.primMst(0).totalMeters == 12 && square.kruskalMst().totalMeters == 12 && square.kruskalMst().edges.getSize() == 3);

    // Disconnected maps give a forest and say it is not complete
    CampusGraph d;
    makeNamedBuildings(d, 6);
    d.addWalkway(0, 1, 5);
    d.addWalkway(1, 2, 3);
    d.addWalkway(0, 2, 9);
    d.addWalkway(3, 4, 7);               // building 5 is alone
    MstResult kf = d.kruskalMst();
    check("MS16 disconnected map: Kruskal returns a forest of 3 walkways (V - 3 parts) totalling 15 m, marked incomplete",
          kf.edges.getSize() == 3 && kf.totalMeters == 15 && !kf.complete);
    MstResult pf = d.primMst(0);
    check("MS17 disconnected map: Prim from 0 spans only its own part (2 walkways, 8 m), marked incomplete",
          pf.edges.getSize() == 2 && pf.totalMeters == 8 && !pf.complete);
    MstResult pf2 = d.primMst(3);
    check("MS18 Prim from building 3 spans only buildings 3 and 4 (1 walkway, 7 m)", pf2.edges.getSize() == 1 && pf2.totalMeters == 7 && !pf2.complete);
    MstResult pf3 = d.primMst(5);
    check("MS19 Prim from the isolated building 5 finds nothing", pf3.edges.getSize() == 0 && pf3.totalMeters == 0 && !pf3.complete);

    string mstText = capture([&]() { d.displayMst(pf); });
    check("MS20 displayMst warns when the map is not fully connected", contains(mstText, "NOT fully connected") && contains(mstText, "Walkways chosen: 2, total length: 8 m"));
    string okText = capture([&]() { g.displayMst(prim); });
    check("MS21 displayMst prints the walkways with names and the total",
          contains(okText, "Main Gate") && contains(okText, "Parking Lot") && contains(okText, "total length: 1775 m") && !contains(okText, "NOT fully"));
}

// ---------------------------------------------------------------------------
static void testMatrix() {
    section("Adjacency matrix version");
    CampusGraph g;
    g.loadSampleMap();
    CampusGraphMatrix m(g);
    const int n = 15;

    check("MX1  the matrix copies 15 buildings and 27 walkways and has 225 cells", m.getBuildingCount() == 15 && m.getWalkwayCount() == 27 && m.memoryCells() == 225);
    bool weightsMatch = true, namesMatch = true;
    for (int a = 0; a < n; a++) {
        if (string(m.getName(a)) != string(g.getName(a))) namesMatch = false;
        for (int b = 0; b < n; b++) {
            if (m.getWeight(a, b) != g.getWeight(a, b) || m.hasWalkway(a, b) != g.hasWalkway(a, b)) weightsMatch = false;
        }
    }
    check("MX2  all 225 cells equal the list's walkway lengths (0 = no walkway)", weightsMatch);
    check("MX3  building names are copied", namesMatch);
    check("MX4  the matrix is symmetric", [&]() {
        for (int a = 0; a < n; a++) for (int b = 0; b < n; b++) if (m.getWeight(a, b) != m.getWeight(b, a)) return false;
        return true;
    }());
    check("MX5  invalid building numbers give weight 0 and an empty name", m.getWeight(-1, 0) == 0 && m.getWeight(0, 15) == 0 && string(m.getName(20)) == "");

    int* hopsOracle = new int[n * n];
    int* metersOracle = new int[n * n];
    floyd(g, hopsOracle, true);
    floyd(g, metersOracle, false);
    bool hopsOk = true, metersOk = true, routesOk = true, distOk = true;
    DynamicArray<int> dist;
    for (int a = 0; a < n; a++) {
        m.shortestDistancesFrom(a, dist);
        for (int b = 0; b < n; b++) {
            PathResult bfs = m.bfsShortestPath(a, b);
            PathResult dij = m.dijkstraShortestPath(a, b);
            if (!bfs.found || bfs.hops != hopsOracle[a * n + b]) hopsOk = false;
            if (!dij.found || dij.meters != metersOracle[a * n + b]) metersOk = false;
            if (!routeIsValidMatrix(m, bfs, a, b) || !routeIsValidMatrix(m, dij, a, b)) routesOk = false;
            if (dist[b] != metersOracle[a * n + b]) distOk = false;
        }
    }
    check("MX6  all 225 pairs: matrix BFS hop counts equal the oracle", hopsOk);
    check("MX7  all 225 pairs: matrix Dijkstra metres equal the oracle", metersOk);
    check("MX8  all matrix routes are valid", routesOk);
    check("MX9  matrix shortestDistancesFrom equals the oracle for every start", distOk);
    delete[] hopsOracle;
    delete[] metersOracle;

    PathResult mr = m.dijkstraShortestPath(0, 10);
    check("MX10 matrix Dijkstra finds the same Main Gate to Girls Hostel route as the list (4 walkways, 525 m)", mr.meters == 525 && listOf(mr.path) == "0 1 2 6 10");

    DynamicArray<int> orderList, orderMatrix;
    GraphStats ls, ms, ld, md;
    g.bfsOrder(0, orderList, &ls);
    m.bfsOrder(0, orderMatrix, &ms);
    check("MX11 a full BFS reads 54 entries on the list but 225 cells on the matrix", ls.edgeChecks == 54 && ms.edgeChecks == 225);
    check("MX12 the matrix visits neighbours in building-number order: 0 1 11 12 2 7 14 13 3 4 6 8 10 5 9",
          listOf(orderMatrix) == "0 1 11 12 2 7 14 13 3 4 6 8 10 5 9");
    check("MX13 the list visits them in the order the walkways were added, so the two BFS orders differ - but reach the same 15 buildings",
          listOf(orderList) != listOf(orderMatrix) && orderList.getSize() == 15 && orderMatrix.getSize() == 15);
    g.dijkstraShortestPath(0, 10, &ld);
    m.dijkstraShortestPath(0, 10, &md);
    check("MX14 Dijkstra examines 54 entries on the list and 225 cells on the matrix; closest-vertex scans are 225 on both",
          ld.edgeChecks == 54 && md.edgeChecks == 225 && ld.selectionScans == 225 && md.selectionScans == 225);

    PathResult noRoute = m.bfsShortestPath(0, 99);
    check("MX15 invalid building numbers give no route; bfsOrder from an invalid start visits nothing",
          !noRoute.found && !m.dijkstraShortestPath(-1, 0).found && m.bfsOrder(-1, orderMatrix) == 0 && !m.shortestDistancesFrom(99, dist));

    CampusGraph d;
    makeNamedBuildings(d, 4);
    d.addWalkway(0, 1, 5);
    d.addWalkway(2, 3, 5);
    CampusGraphMatrix dm(d);
    check("MX16 disconnected map: matrix BFS and Dijkstra find no route between the parts",
          !dm.bfsShortestPath(0, 2).found && !dm.dijkstraShortestPath(0, 3).found && dm.bfsShortestPath(0, 1).hops == 1);
    check("MX17 disconnected map: matrix distances mark unreachable buildings with -1", dm.shortestDistancesFrom(0, dist) && listOf(dist) == "0 5 -1 -1");

    CampusGraph empty;
    CampusGraphMatrix em(empty);
    check("MX18 a matrix of an empty map has 0 buildings and 0 cells", em.getBuildingCount() == 0 && em.memoryCells() == 0 && !em.bfsShortestPath(0, 0).found);

    string shown = capture([&]() { m.display(); });
    check("MX19 display prints the matrix with lengths and '.' for missing walkways",
          contains(shown, "ADJACENCY MATRIX") && contains(shown, "120") && contains(shown, ".") && contains(shown, "300"));
}

// ---------------------------------------------------------------------------
static void testRandomMaps() {
    section("Random maps checked against independent oracles");
    Random rng(8675309u);

    bool distancesOk = true, hopsOk = true, routesOk = true, matrixOk = true, mstOk = true, spanningOk = true, dfsOk = true;
    int graphsTested = 0;
    for (int trial = 0; trial < 60; trial++) {
        int n = rng.nextInt(2, 9);
        int extra = rng.nextInt(0, 8);
        int maxWeight = (trial % 3 == 0) ? 3 : 20;        // small maximum = many equal lengths (ties)
        CampusGraph g;
        buildRandomConnected(g, n, extra, maxWeight, rng);
        CampusGraphMatrix m(g);
        graphsTested++;

        int* dOracle = new int[n * n];
        int* hOracle = new int[n * n];
        floyd(g, dOracle, false);
        floyd(g, hOracle, true);

        DynamicArray<int> dist, mdist, order;
        for (int a = 0; a < n; a++) {
            g.shortestDistancesFrom(a, dist);
            m.shortestDistancesFrom(a, mdist);
            for (int b = 0; b < n; b++) {
                if (dist[b] != dOracle[a * n + b] || mdist[b] != dOracle[a * n + b]) distancesOk = false;
                PathResult dij = g.dijkstraShortestPath(a, b);
                PathResult bfs = g.bfsShortestPath(a, b);
                if (!routeIsValid(g, dij, a, b) || dij.meters != dOracle[a * n + b]) routesOk = false;
                if (!routeIsValid(g, bfs, a, b) || bfs.hops != hOracle[a * n + b]) hopsOk = false;
                PathResult mdij = m.dijkstraShortestPath(a, b);
                PathResult mbfs = m.bfsShortestPath(a, b);
                if (mdij.meters != dij.meters || mbfs.hops != bfs.hops) matrixOk = false;
            }
            if (g.dfsOrder(a, order) != n) dfsOk = false;
        }

        MstResult kr = g.kruskalMst();
        int brute = bruteForceMinForest(g, n - 1);
        bool allStartsAgree = true;
        for (int s = 0; s < n; s++) {
            MstResult pr = g.primMst(s);
            if (!pr.complete || pr.totalMeters != brute || pr.edges.getSize() != n - 1) allStartsAgree = false;
        }
        if (!kr.complete || kr.totalMeters != brute || kr.edges.getSize() != n - 1 || !allStartsAgree) mstOk = false;
        UnionFind uf(n);
        for (int i = 0; i < kr.edges.getSize(); i++) if (!uf.unite(kr.edges[i].u, kr.edges[i].v)) spanningOk = false;
        if (uf.getSetCount() != 1) spanningOk = false;

        delete[] dOracle;
        delete[] hOracle;
    }
    check("RM1  60 random connected maps: every Dijkstra distance equals Floyd-Warshall (list and matrix)", distancesOk);
    check("RM2  60 random connected maps: every Dijkstra route is valid and has the Floyd-Warshall length", routesOk);
    check("RM3  60 random connected maps: every BFS route is valid and has the Floyd-Warshall hop count", hopsOk);
    check("RM4  60 random connected maps: the matrix gives the same hops and metres as the list", matrixOk);
    check("RM5  60 random connected maps: Prim (from every start) and Kruskal both equal the brute-force cheapest tree", mstOk);
    check("RM6  60 random connected maps: Kruskal's walkways form a tree (no cycle, one group)", spanningOk);
    check("RM7  60 random connected maps: DFS from every building reaches every building", dfsOk && graphsTested == 60);

    // Maps that may be disconnected
    bool reachOk = true, forestOk = true, connectedOk = true, bfsOk = true, dfsCountOk = true;
    for (int trial = 0; trial < 60; trial++) {
        int n = rng.nextInt(2, 9);
        int edgesToTry = rng.nextInt(0, n + 2);
        CampusGraph g;
        makeNamedBuildings(g, n);
        for (int k = 0; k < edgesToTry; k++) g.addWalkway(rng.nextInt(0, n - 1), rng.nextInt(0, n - 1), rng.nextInt(1, 6));

        int* dOracle = new int[n * n];
        int* hOracle = new int[n * n];
        floyd(g, dOracle, false);
        floyd(g, hOracle, true);
        int comps = componentCount(g);
        if (g.isConnected() != (comps == 1)) connectedOk = false;

        DynamicArray<int> order, unreach;
        for (int a = 0; a < n; a++) {
            int reachableCount = 0;
            for (int b = 0; b < n; b++) {
                bool oracleReach = dOracle[a * n + b] >= 0;
                if (oracleReach) reachableCount++;
                PathResult dij = g.dijkstraShortestPath(a, b);
                PathResult bfs = g.bfsShortestPath(a, b);
                if (dij.found != oracleReach || bfs.found != oracleReach) reachOk = false;
                if (oracleReach && (dij.meters != dOracle[a * n + b] || bfs.hops != hOracle[a * n + b])) bfsOk = false;
            }
            if (g.dfsOrder(a, order) != reachableCount || g.bfsOrder(a, order) != reachableCount) dfsCountOk = false;
            if (g.unreachableFrom(a, unreach) != n - reachableCount) dfsCountOk = false;
        }
        MstResult kr = g.kruskalMst();
        int brute = bruteForceMinForest(g, n - comps);
        if (kr.edges.getSize() != n - comps || kr.totalMeters != brute || kr.complete != (comps == 1)) forestOk = false;
        delete[] dOracle;
        delete[] hOracle;
    }
    check("RM8  60 random maps that may be disconnected: BFS and Dijkstra find a route exactly when Floyd-Warshall says one exists", reachOk && bfsOk);
    check("RM9  60 random maps: isConnected agrees with the union-find component count", connectedOk);
    check("RM10 60 random maps: DFS, BFS and unreachableFrom agree with the number of reachable buildings", dfsCountOk);
    check("RM11 60 random maps: Kruskal gives V - parts walkways at the brute-force cheapest total, 'complete' only if connected", forestOk);
}

// ---------------------------------------------------------------------------
static void testReports() {
    section("Printed reports");
    CampusGraph g;
    g.loadSampleMap();

    string route = capture([&]() { runRouteComparison(g, 0, 10); });
    check("RP1  route comparison names both buildings and prints the BFS and Dijkstra routes",
          contains(route, "ROUTE COMPARISON: Main Gate to Girls Hostel") &&
          contains(route, "Main Gate -> Mosque -> Medical Center -> Girls Hostel  (3 walkways, 710 m)") &&
          contains(route, "Main Gate -> Admin Block -> Library -> Cafeteria -> Girls Hostel  (4 walkways, 525 m)"));
    check("RP2  route comparison explains the difference (185 m longer, 1 more walkway)",
          contains(route, "185 m longer") && contains(route, "1 more walkway(s)"));

    string sameRoute = capture([&]() { runRouteComparison(g, 0, 2); });
    check("RP3  where both methods agree, the report says so (Main Gate to Library, 270 m)",
          contains(sameRoute, "(2 walkways, 270 m)") && contains(sameRoute, "same length"));
    string noRoute;
    {
        CampusGraph d;
        makeNamedBuildings(d, 2);
        noRoute = capture([&]() { runRouteComparison(d, 0, 1); });
    }
    check("RP4  with no route both lines say 'No route.'", contains(noRoute, "No route.") && !contains(noRoute, "same length"));

    string mst = capture([&]() { runMstComparison(g); });
    check("RP5  spanning tree report shows both methods, 4310 m total, 1775 m (41.2%) and 'yes'",
          contains(mst, "Prim") && contains(mst, "Kruskal") && contains(mst, "4310 m") && contains(mst, "1775 m") &&
          contains(mst, "41.2% of all walkways") && contains(mst, "Same total from both methods:   yes"));

    string rep = capture([&]() { runRepresentationComparison(g); });
    check("RP6  representation report shows 54 vs 225 entries, and that results agree",
          contains(rep, "Adjacency list") && contains(rep, "Adjacency matrix") && contains(rep, "54") && contains(rep, "225") &&
          contains(rep, "BFS reaches the same buildings from both: yes") && contains(rep, "Dijkstra distances are identical in both:  yes"));

    PathResult none;
    string nr = capture([&]() { g.displayPath(none); });
    check("RP7  displayPath of a missing route prints 'No route.'", contains(nr, "No route."));
    PathResult one = g.bfsShortestPath(0, 1);
    string pr = capture([&]() { g.displayPath(one); });
    check("RP8  displayPath says '1 walkway' (singular) for a one-step route", contains(pr, "Main Gate -> Admin Block  (1 walkway, 120 m)"));
}


static void testCampusMap() {
    cout << "\n=== New campus map: 24 buildings, 40 walkways (values worked out independently) ===" << endl;
    CampusGraph g;
    int added = g.loadCampusMap();
    check("M1  loadCampusMap adds 40 walkways between 24 buildings", added == 40 && g.getBuildingCount() == 24 && g.getWalkwayCount() == 40);
    check("M2  every building can be reached from every other", g.isConnected());
    check("M3  building names are found by name", g.findBuilding("Main Gate") == 18 && g.findBuilding("CS Department") == 0 && g.findBuilding("Girls Hostel") == 23);
    { PathResult d = g.dijkstraShortestPath(0, 23), f = g.bfsShortestPath(0, 23);
      check("M4  CS Department to Girls Hostel: shortest route is 960 m over 8 walkways", d.found && d.meters == 960 && d.hops == 8);
      check("M5  CS Department to Girls Hostel: fewest walkways is 7 (and it is a different, longer route)", f.found && f.hops == 7 && f.meters > d.meters); }
    { PathResult d = g.dijkstraShortestPath(18, 0), f = g.bfsShortestPath(18, 0); check("M6  Main Gate to CS Department: shortest 560 m, fewest walkways 3", d.found && d.meters == 560 && f.found && f.hops == 3); }
    { PathResult d = g.dijkstraShortestPath(18, 23), f = g.bfsShortestPath(18, 23); check("M7  Main Gate to Girls Hostel: shortest 595 m, fewest walkways 5", d.found && d.meters == 595 && f.found && f.hops == 5); }
    { PathResult d = g.dijkstraShortestPath(5, 17), f = g.bfsShortestPath(5, 17); check("M8  Innovation Hub to Cricket Ground: shortest 270 m, fewest walkways 2", d.found && d.meters == 270 && f.found && f.hops == 2); }
    { PathResult d = g.dijkstraShortestPath(12, 21), f = g.bfsShortestPath(12, 21); check("M9  Cafeteria to Medical Center: shortest 475 m, fewest walkways 4", d.found && d.meters == 475 && f.found && f.hops == 4); }
    { PathResult d = g.dijkstraShortestPath(0, 11), f = g.bfsShortestPath(0, 11); check("M10  CS Department to Convocation Hall: shortest 700 m, fewest walkways 6", d.found && d.meters == 700 && f.found && f.hops == 6); }
    MstResult p = g.primMst(), k = g.kruskalMst();
    check("M11 Prim and Kruskal both give 2645 m over 23 walkways", p.complete && k.complete && p.totalMeters == 2645 && k.totalMeters == 2645 && p.edges.getSize() == 23 && k.edges.getSize() == 23);
    check("M12 the spanning tree is shorter than all walkways together (6300 m)", p.totalMeters < 6300);
}

int main() {
    dsVerbose = false;   // some tests trigger errors on purpose; keep the output clean

    cout << "Testing graph.h" << endl;
    testUnionFind();
    testBuildingTheMap();
    testSampleMap();
    testBfs();
    testDfs();
    testDijkstra();
    testSpanningTree();
    testMatrix();
    testRandomMaps();
    testReports();
    testCampusMap();

    cout << "\n-----------------------------------" << endl;
    cout << "Passed: " << passed << "   Failed: " << failed << endl;
    cout << (failed == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED") << endl;
    return failed == 0 ? 0 : 1;
}
