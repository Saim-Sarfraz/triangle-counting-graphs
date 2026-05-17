// Saim_23i-0840_Assignment2
#include <iostream>
#include <vector>
#include <algorithm>
#include <fstream>
#include <chrono>

using namespace std;
using namespace std::chrono;

// simple structure to keep track of undirected connections
struct Edge {
    int u, v;
};

// comparator to sort edges first by source then by destination
bool compareEdges(const Edge& a, const Edge& b) {
    if (a.u != b.u) return a.u < b.u;
    return a.v < b.v;
}

// standard linear scan to find common elements in two sorted neighbor lists
int intersectScalar(const int* a, int na, const int* b, int nb) {
    int count = 0;
    int i = 0, j = 0;
    // traverse both lists concurrently using two pointers
    while (i < na && j < nb) {
        if (a[i] == b[j]) { 
            // matching neighbor found, increment both pointers
            count++; i++; j++; 
        }
        else if (a[i] < b[j]) i++;
        else j++;
    }
    return count;
}

int main(int argc, char* argv[]) {
    // ensure the dataset file is provided as a command line argument
    if (argc < 2) {
        cout << "Usage: " << argv[0] << " <dataset_file>" << endl;
        return 1;
    }
    ifstream file(argv[1]);
    if (!file.is_open()) {
        cout << "Error: Could not open file " << argv[1] << endl;
        return 1;
    }
    vector<Edge> edges;
    int u, v, maxId = 0;
    string line;
    // read each line of the input file and parse the vertex pairs
    while (getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        sscanf(line.c_str(), "%d %d", &u, &v);
        // ignore self-loops and normalize edge orientation
        if (u == v) continue;
        if (u > v) swap(u, v);
        edges.push_back({u, v});
        maxId = max({maxId, u, v});
    }

    // pre-sort edges to efficiently remove duplicates
    sort(edges.begin(), edges.end(), compareEdges);
    edges.erase(unique(edges.begin(), edges.end(), [](const Edge& a, const Edge& b) {
        return a.u == b.u && a.v == b.v;
    }), edges.end());

    int n = maxId + 1;
    vector<int> degree(n, 0);
    // count raw degree of each vertex for the ordering phase
    for (const auto& e : edges) {
        degree[e.u]++;
        degree[e.v]++;
    }

    // define vertex ordering based on degree to reduce work during counting
    auto customOrder = [&](int a, int b) {
        if (degree[a] != degree[b]) return degree[a] < degree[b];
        return a < b;
    };

    // build the directed acyclic graph based on the custom order
    vector<vector<int>> adj(n);
    for (const auto& e : edges) {
        if (customOrder(e.u, e.v)) adj[e.u].push_back(e.v);
        else adj[e.v].push_back(e.u);
    }

    // internal lists must be sorted to allow binary/merge intersection
    for (int i = 0; i < n; i++) sort(adj[i].begin(), adj[i].end());

    long long triangleCount = 0;
    auto start = high_resolution_clock::now();
    for (int i = 0; i < n; i++) {
        for (int neighbor : adj[i]) {
            // compute intersection of neighbors of i and neighbors of neighbor
            triangleCount += intersectScalar(adj[i].data(), adj[i].size(), adj[neighbor].data(), adj[neighbor].size());
        }
    }
    auto end = high_resolution_clock::now();

    double elapsed = duration_cast<microseconds>(end - start).count() / 1000000.0;
    cout << "Number of vertices: " << n << endl;
    cout << "Number of edges: " << edges.size() << endl;
    cout << "Total triangle count: " << triangleCount << endl;
    cout << "Execution time: " << elapsed << " s" << endl;
    
    return 0;
}
