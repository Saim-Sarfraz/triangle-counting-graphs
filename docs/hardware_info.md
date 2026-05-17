# System Architectural Capabilities

## SIMD Support
- **Instruction Sets**: AVX, AVX2 (Detected).
- **SIMD Register Width**: 256-bit (32 bytes).
- **Lanes per Register**: 
    - 8 lanes for 32-bit integers (used in our triangle counting implementation).
    - 4 lanes for 64-bit doubles.

## Threading Information
- **Physical Cores**: 4
- **Hardware Threads**: 8
- **OpenMP Thread Configuration**: 
    - Recommended `OMP_NUM_THREADS=8` to fully utilize hardware threads.
    - Dynamic scheduling used to handle graph sparsity skewness.

## Processor Identification
- **Model**: Intel(R) Core(TM) i5-1035G1 CPU @ 1.00GHz
- **Architecture**: x86_64
- **Optimizations**: Supported Bit Manipulation Instructions (BMI1, BMI2), FMA, and AES-NI.
