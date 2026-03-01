# Triangle Counting Optimization (PDC Assignment 2)

## 🚀 How to Run the Code

### 1. Compilation
A `Makefile` is provided to compile all versions at once.
```bash
make clean && make
```
*Note: The Makefile requires a CPU supporting AVX2 and a compiler supporting OpenMP (g++).*

### 2. Execution
Run any of the generated binaries by providing a dataset file path as the first argument:
```bash
./task1_v4 email-Eu-core.txt
```

### 3. Automated Reproducibility
To run all 6 versions sequentially on the `email` dataset:
```bash
chmod +x reproduce.sh
./reproduce.sh
```

---

## 📁 Version Descriptions

| Binary | Implementation Detail |
| :--- | :--- |
| **task1_v0** | **Baseline:** Simple scalar sequential code (No SIMD, No Threads). |
| **task1_v1** | **SIMD:** Accelerated using explicit AVX2 Intrinsics. |
| **task1_v2** | **OMP SIMD:** Accelerated using `#pragma omp simd`. |
| **task1_v3** | **OMP Threads:** Parallelized using `#pragma omp parallel for`. |
| **task1_v4** | **Hybrid I:** SIMD Intrinsics + OpenMP Threading. |
| **task1_v5** | **Hybrid II:** OpenMP SIMD + OpenMP Threading. |

---

## 📂 Directory Structure
- `src/`: Contains all `.cpp` source files.
- `docs/`: Assignment description, hardware report, and research papers.
- `Makefile`: Build script.
- `reproduce.sh`: Automated experiment script.
