// Saim_23i-0840_Assignment2
#pragma GCC target("avx2")
#include <iostream>
#include <vector>
#include <algorithm>
#include <fstream>
#include <chrono>
#include <immintrin.h>
#include <omp.h>

using namespace std;
using namespace std::chrono;

struct Edge {
    int u, v;
};

bool compareEdges(const Edge& a, const Edge& b) {
    if (a.u != b.u) return a.u < b.u;
    return a.v < b.v;
}

// --- SIMD KERNEL ---
// This function implements data-level parallelism using AVX2 intrinsics.
int intersectSIMD(const int* a, int na, const int* b, int nb) {
    int count = 0;
    int i = 0, j = 0;
    // process 8 elements at once if both lists allow for simd load
    while (i < na && j < nb) {
        if (i + 8 <= na && j + 8 <= nb) {
            // load neighbors into 256-bit wide simd registers
            __m256i va = _mm256_loadu_si256((__m256i*)&a[i]);
            __m256i vb = _mm256_loadu_si256((__m256i*)&b[j]);
            // check for matches by rotating one of the registers
            for (int k = 0; k < 8; ++k) {
                __m256i vcmp = _mm256_cmpeq_epi32(va, vb);
                int mask = _mm256_movemask_ps(_mm256_castsi256_ps(vcmp));
                // add the number of matches found to the total count
                count += __builtin_popcount(mask);
                // shift bits to perform circular comparison against all neighbors
                vb = _mm256_permutevar8x32_epi32(vb, _mm256_set_epi32(0, 7, 6, 5, 4, 3, 2, 1));
            }
            // branch based on max value in blocks to advance efficiently
            if (a[i + 7] < b[j + 7]) i += 8;
            else if (a[i + 7] > b[j + 7]) j += 8;
            else { i += 8; j += 8; }
        } else {
            // sequential merge fallback for tail elements of the adjacency lists
            if (a[i] == b[j]) { count++; i++; j++; }
            else if (a[i] < b[j]) i++;
            else j++;
        }
    }
    return count;
}

int main(int argc, char* argv[]) {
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
    while (getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        sscanf(line.c_str(), "%d %d", &u, &v);
        if (u == v) continue;
        if (u > v) swap(u, v);
        edges.push_back({u, v});
        maxId = max({maxId, u, v});
    }
    sort(edges.begin(), edges.end(), compareEdges);
    edges.erase(unique(edges.begin(), edges.end(), [](const Edge& a, const Edge& b) {
        return a.u == b.u && a.v == b.v;
    }), edges.end());
    int n = maxId + 1;
    vector<int> degree(n, 0);
    for (const auto& e : edges) {
        degree[e.u]++;
        degree[e.v]++;
    }
    auto customOrder = [&](int a, int b) {
        if (degree[a] != degree[b]) return degree[a] < degree[b];
        return a < b;
    };
    vector<vector<int>> adj(n);
    for (const auto& e : edges) {
        if (customOrder(e.u, e.v)) adj[e.u].push_back(e.v);
        else adj[e.v].push_back(e.u);
    }
    for (int i = 0; i < n; i++) sort(adj[i].begin(), adj[i].end());
    long long triangleCount = 0;
    auto start = high_resolution_clock::now();
    // --- HYBRID INTEGRATION & OPENMP PARALLELIZATION ---
    // Outer loop parallelized with OpenMP (Task-level)
    // Inner intersection vectorized via SIMD Kernel (Data-level)
    #pragma omp parallel for reduction(+:triangleCount) schedule(dynamic, 16)
    for (int i = 0; i < n; i++) {
        for (int neighbor : adj[i]) {
            // invoke manual avx2 kernel inside each thread context
            triangleCount += intersectSIMD(adj[i].data(), adj[i].size(), adj[neighbor].data(), adj[neighbor].size());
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
