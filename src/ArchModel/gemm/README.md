# GEMM Architecture Model

This directory contains the first algorithm-level model for the AI chip project.

GEMM means general matrix multiplication:

```text
C[M][N] = A[M][K] * B[K][N]
```

Expanded form:

```text
C[m][n] = sum(A[m][k] * B[k][n]) for k = 0..K-1
```

## Why GEMM First

- CNN convolution can be lowered to GEMM with `im2col` or computed with a GEMM-like MAC datapath.
- Transformer linear layers, attention score `Q * K^T`, attention value `P * V`, and MLP layers are GEMM-heavy.
- RNN/LSTM/GRU use matrix-vector multiplication, which is a smaller GEMM case.
- Systolic arrays are hardware structures commonly used to accelerate the MAC pattern inside GEMM.

## Files

- `gemm.h`: Public API, data layout helpers, and statistics type.
- `gemm.cpp`: Top-level GEMM interface, reference wrapper, and tiled GEMM implementation.
- `main.cpp`: Testbench-style random-input demo and correctness check.

## Top-Level Interface

The algorithm model exposes `gemm_top()` as the main interface:

```cpp
void gemm_top(const input_t* a,
              const input_t* b,
              accum_t* c,
              GemmShape shape,
              GemmStats* stats = nullptr);
```

The testbench owns the input data and passes `A`, `B`, `C`, and `shape` into this interface. The current testbench generates random `A` and `B` matrices with a fixed seed so failures are reproducible. This keeps the model close to a future HLS top function, where these arguments can later become arrays, AXI memory ports, or streams.

## Build

From the repository root:

```powershell
g++ -std=c++17 -Wall -Wextra -O2 src/ArchModel/gemm/gemm.cpp src/ArchModel/gemm/main.cpp -o build/gemm_demo.exe
./build/gemm_demo.exe
```

On Windows PowerShell, create the build directory first if needed:

```powershell
New-Item -ItemType Directory -Force build
```

## Uarch Thinking

- `M x N` output elements each need `K` multiply-accumulate operations.
- Total MACs are `M * N * K`.
- A simple PE computes one output element by accumulating over `K`.
- A small PE array computes multiple output elements in parallel.
- Tiling reuses A and B sub-matrices to reduce memory bandwidth.
- A systolic array streams A and B through PEs while partial sums stay local or move along the array.

## Useful Official Reference

- Xilinx Vitis Accel Examples has an official systolic-array matrix multiplication example: `https://github.com/Xilinx/Vitis_Accel_Examples/tree/master/cpp_kernels/systolic_array`
