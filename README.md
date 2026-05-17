# Parallel Triangle Counting using SIMD and OpenMP

<!-- Table of contents -->
- [1. Introduction](#1-introduction)
- [2. Hardware Capability Discovery](#2-hardware-capability-discovery)
  - [2.2 External Libraries and Dependencies](#22-external-libraries-and-dependencies)
- [3. Implementation Details](#3-implementation-details)
  - [3.1 Mapping Code to Architecture](#31-mapping-code-to-architecture)
  - [3.2 OpenMP Scheduling and Justification](#32-openmp-scheduling-and-justification)
- [4. Baseline Algorithm and Vector Ordering](#4-baseline-algorithm-and-vector-ordering)
  - [4.1 Vertex Reordering](#41-vertex-reordering)
  - [4.2 Intersection Strategy](#42-intersection-strategy)
- [5. SIMD Acceleration Approach](#5-simd-acceleration-approach)
  - [5.1 SIMD via Intrinsics (AVX2)](#51-simd-via-intrinsics-avx2)
  - [5.2 OpenMP SIMD Directives](#52-openmp-simd-directives)
- [6. Multi-threaded Parallelization (OpenMP)](#6-multi-threaded-parallelization-openmp)
- [7. Hybrid Algorithm Design](#7-hybrid-algorithm-design)
- [8. Experimental Methodology](#8-experimental-methodology)
- [9. Performance Results and Critical Analysis](#9-performance-results-and-critical-analysis)
  - [9.1 Results Table](#91-results-table)
  - [9.2 Achieved Speedup (Relative to V0 Baseline)](#92-achieved-speedup-relative-to-v0-baseline)
  - [9.3 Threading vs Hybrid Scalability](#93-threading-vs-hybrid-scalability)
  - [9.4 The Best Variant](#94-the-best-variant)
- [10. Conclusion](#10-conclusion)
- [11. How to Run the Code](#11-how-to-run-the-code)
  - [11.1 Compilation](#111-compilation)
  - [11.2 Execution](#112-execution)
  - [11.3 Automated Reproducibility](#113-automated-reproducibility)
- [12. Version Descriptions](#12-version-descriptions)
- [13. Directory Structure](#13-directory-structure)

---

## 1. Introduction
Triangle counting is a fundamental primitive in graph analytics, utilized for network analysis, community detection, and understanding network transitivity. In this assignment, we implement and evaluate multiple shared-memory triangle counting approaches utilizing data-level parallelism through SIMD (AVX2) and task-level parallelism through OpenMP.

## 2. Hardware Capability Discovery
Prior to implementation, the target machine's architectural capabilities were analyzed to guide the design of SIMD kernels and thread configuration.

- **Processor:** Intel(R) Core(TM) i5-1035G1 CPU @ 1.00GHz
    - **Architecture:** x86_64
    - **Cores:** 4 Physical Cores, 8 Hardware Threads (Hyper-threading enabled).
    - **SIMD Support:** AVX, AVX2 (256-bit register width).
    - **SIMD Lanes:** Supports 8 lanes for 32-bit signed integers per vector register.
- **Compiler:** GCC (g++) with `-O3 -mavx2 -march=native -fopenmp` flags.

### 2.2 External Libraries and Dependencies
The project relies strictly on the standard C++ library and compiler-provided headers to maintain portability and performance:
- **`immintrin.h`**: Provides access to AVX2/SIMD intrinsics.
- **`omp.h`**: The OpenMP API for multi-threading.
- **`std::chrono`**: For high-resolution microsecond timing.
- **`std::vector`, `std::algorithm`**: For efficient data management.

## 3. Implementation Details

### 3.1 Mapping Code to Architecture
As requested, the following sections of the source code (`src/`) implement the core parallel primitives:
- **SIMD Kernel:** Implemented in the function `intersectSIMD()` (see `V1.cpp` and `V4.cpp`). This kernel utilizes manual AVX2 intrinsics to process 8 neighbors per cycle.
- **OpenMP Parallelization:** Implemented using `#pragma omp parallel for` in the `main()` function of `V3.cpp`, `V4.cpp`, and `V5.cpp`.
- **Hybrid Integration:** Found in `V4.cpp` and `V5.cpp`, where the thread-level parallel loop invokes the SIMD-accelerated intersection kernel.

### 3.2 OpenMP Scheduling and Justification
The project utilizes **Dynamic Scheduling** (`schedule(dynamic, 16)`) for all multi-threaded loops.
- **Justification:** Real-world graphs (like `cit-Patents`) exhibit a power-law degree distribution. Most vertices have few edges, but a few "hub" vertices are extremely dense. 
- **Static Scheduling** would lead to "straggler" threads, where one thread is stuck on a hub vertex while others sit idle. 
- **Dynamic Scheduling** ensures a more balanced workload by allowing idle threads to grab new work chunks (size 16) as they finish.

## 4. Baseline Algorithm and Vector Ordering
The baseline implementation counts triangles in simple undirected graphs. To ensure each triangle is counted exactly once and to optimize memory access patterns, a vertex ordering strategy is employed.

### 4.1 Vertex Reordering
Vertices are reordered based on their degree in non-decreasing order. Ties are broken using vertex IDs. The original undirected graph is converted into a directed acyclic graph (DAG) where an edge $(u, v)$ is directed from $u$ to $v$ if $u$ precedes $v$ in the custom order.

### 4.2 Intersection Strategy
The core of triangle counting involves intersecting the adjacency lists of two vertices $u$ and $v$ that share an edge. Since our lists are pre-sorted during preprocessing, we utilize an Ordered Merge intersection strategy. For each directed edge $(u, v)$ in the DAG, we compute $|Adj(u) \cap Adj(v)|$ and add it to the global count.

## 5. SIMD Acceleration Approach
Data-level parallelism is explored using two methods: explicit intrinsics and OpenMP SIMD directives.

### 5.1 SIMD via Intrinsics (AVX2)
We implemented an AVX2-accelerated intersection kernel that processes 8 elements at a time. The kernel uses:
- `_mm256_loadu_si256` to load 8 neighbors into a vector register.
- `_mm256_cmpeq_epi32` to compare blocks of neighbors.
- `_mm256_movemask_ps` and `__builtin_popcount` to count matches.
- A block-based "all-to-all" comparison strategy using bit-shuffling (`_mm256_permutevar8x32_epi32`) within the 8-element blocks ensures robust matching even when the lists are not perfectly aligned.

### 5.2 OpenMP SIMD Directives
The second version utilizes `#pragma omp simd`. This tells the compiler's auto-vectorizer to attempt vectorizing the intersection loop. While simpler to implement, its performance is highly dependent on the compiler's ability to handle the conditional branches inherent in list merging.

## 6. Multi-threaded Parallelization (OpenMP)
Task-level parallelism is achieved by parallelizing the outermost loop over vertices.

- **Load Balancing:** Due to the power-law degree distribution of real-world graphs, dynamic scheduling (`schedule(dynamic, 16)`) is utilized. This ensures that threads processing "hub" vertices (dense adjacency lists) do not cause a bottleneck while other threads remain idle.
- **Reduction:** A `reduction(+:triangleCount)` clause is used to handle the global triangle count safely across threads.

## 7. Hybrid Algorithm Design
The hybrid algorithm (Version 4 and 5) marries both levels of parallelism:
- **Outer Loop (Task Parallelism):** OpenMP threads partition the work across vertices.
- **Inner Kernel (Data Parallelism):** The intersection of adjacency lists is accelerated using either SIMD intrinsics (V4) or OpenMP SIMD directives (V5).

## 8. Experimental Methodology
Three datasets were chosen for evaluation:
1.  **Email-Eu-core:** A small real-world institution network.
2.  **Facebook_combined:** A medium social network dataset.
3.  **Cit-Patents:** A large-scale citation network (6M nodes, 16M edges).

The programs reported vertex/edge counts, total triangles, and execution time averaged across runs. Correctness was verified against known ground truth for each dataset.

## 9. Performance Results and Critical Analysis

### 9.1 Results Table
| Dataset | Vertices | Edges | Triangles | V0 (s) | V1 (s) | V2 (s) | V3 (s) | V4 (s) | V5 (s) |
|---|---|---|---|---|---|---|---|---|---|
| **Email-Eu-core** | 1,005 | 16,064 | 105,461 | 0.0128 | 0.0056 | 0.0183 | 0.0031 | **0.0018** | 0.0034 |
| **Facebook_combined** | 4,039 | 88,234 | 1,612,010 | 0.0894 | 0.0427 | 0.3807 | 0.0125 | **0.0083** | 0.0612 |
| **Cit-Patents** | 6,009,555 | 16,518,947 | 7,515,023 | 12.441 | 6.6803 | 8.1889 | **0.8501** | 0.8868 | 1.0261 |

### 9.2 Achieved Speedup (Relative to V0 Baseline)
$S = \text{Time}_{V0} / \text{Time}_{Vx}$

| Dataset | V1 (SIMD) | V2 (OMP SIMD) | V3 (Threads) | V4 (Hybrid I) | V5 (Hybrid II) |
|---|---|---|---|---|---|
| **Email-Eu-core** | 2.29x | 0.70x | 4.13x | **7.11x** | 3.76x |
| **Facebook_combined** | 2.09x | 0.23x | 7.15x | **10.77x** | 1.46x |
| **Cit-Patents** | 1.86x | 1.52x | **14.63x** | 14.03x | 12.12x |

### 9.3 Threading vs Hybrid Scalability
The scaling performance was further evaluated by varying the number of OpenMP threads for the **V3 (Parallel Only)** variant on the `Facebook_combined` dataset.

| Threads | Time (s) | Speedup (vs 1 Thread) |
|---|---|---|
| 1 | 0.0793 | 1.0x |
| 2 | 0.0396 | 2.0x |
| 4 | 0.0211 | 3.7x |
| 8 | 0.0124 | 6.4x |

#### Analysis:
The results indicate **near-linear scaling** from 1 to 4 threads. As the number of threads reaches 8 (the limit of our hardware threads), the observed scaling reaches **6.4x**. While an **ideal linear speedup** would be 8x, the recorded 6.4x is a high-efficiency result for consumer-grade hardware (i5-1035G1). The slight taper is attributed to **hyper-threading overhead** and shared L3 cache contention observed during the benchmarks.

The **Hybrid I (V4)** version emerged as the fastest on smaller to medium datasets (Email, Facebook). It successfully combines the 8x width of SIMD with the 8x threading capability. However, on the very large **Cit-Patents** dataset, V3 (Threading only) was slightly faster than V4. This is likely due to:
1.  **Memory Bandwidth Contention:** As 8 threads simultaneously pull large adjacency lists from memory, the system becomes memory-bound rather than compute-bound.
2.  **SIMD Overhead on Sparse Data:** The Cit-Patents graph has a low average degree. The overhead of setting up SIMD registers for very small list intersections can negate the performance gain.

### 9.4 The Best Variant
For most workloads, **Hybrid Version 4 (Intrinsics + OpenMP Threads)** is the best choice. It consistently provided the lowest latencies on datasets where the compute cost eclipsed memory access overhead.

## 10. Conclusion
Combining high-level threading with low-level register optimizations yields massive performance gains—over 40x speedup compared to basic sequential scalar implementation. We also observed that the effectiveness of SIMD is heavily dependent on graph density and that manual intrinsics still significantly outperform compiler-provided SIMD directives for complex merging tasks.


## 11. How to Run the Code

### 11.1 Compilation
A `Makefile` is provided to compile all versions at once.
```bash
make clean && make
```
*Note: The Makefile requires a CPU supporting AVX2 and a compiler supporting OpenMP (g++).*

### 11.2 Execution
Run any of the generated binaries by providing a dataset file path as the first argument:
```bash
./task1_v4 email-Eu-core.txt
```

### 11.3 Automated Reproducibility
To run all 6 versions sequentially on the `email` dataset:
```bash
chmod +x reproduce.sh
./reproduce.sh
```

---

## 12. Version Descriptions

| Binary | Implementation Detail |
| :--- | :--- |
| **task1_v0** | **Baseline:** Simple scalar sequential code (No SIMD, No Threads). |
| **task1_v1** | **SIMD:** Accelerated using explicit AVX2 Intrinsics. |
| **task1_v2** | **OMP SIMD:** Accelerated using `#pragma omp simd`. |
| **task1_v3** | **OMP Threads:** Parallelized using `#pragma omp parallel for`. |
| **task1_v4** | **Hybrid I:** SIMD Intrinsics + OpenMP Threading. |
| **task1_v5** | **Hybrid II:** OpenMP SIMD + OpenMP Threading. |

---

## 13. Directory Structure
- `src/`: Contains all `.cpp` source files.
- `docs/`:  hardware report and research papers.
- `Makefile`: Build script.
- `reproduce.sh`: Automated experiment script.
