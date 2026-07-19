# GEMM Systolic Array — HLS C Implementation

Systolic-array GEMM module following the project HLS C code style.

## Architecture

```text
                   B[0][n]     B[1][n]     ...
                    |            |
                    v            v
          ┌──────┐   ┌──────┐   ┌──────┐
A[m][0]──→│PE[0,0]│──→│PE[0,1]│──→│PE[0,2]│──→ ...
          │       │   │       │   │       │
          └───┬───┘   └───┬───┘   └───┬───┘
              |            |            |
A[m][1]──→│PE[1,0]│──→│PE[1,1]│──→│PE[1,2]│──→ ...
          │       │   │       │   │       │
          └───┬───┘   └───┬───┘   └───┬───┘
              |            |            |
              v            v            v
```

- **Output stationary**: each PE holds one `C[m][n]`.
- **A flows left→right**, **B flows top→bottom** each cycle.
- Each cycle: `accum += a_in * b_in`, then forward `a_in` right and `b_in` down.

## Files

| File | Description |
|------|-------------|
| `gemm_systolic_common.h` | Data types, array dimensions, config/result structs |
| `gemm_systolic_pe.h` | Single processing element |
| `gemm_systolic_array.h` | PE array with FSM (idle→load→drain) |
| `gemm_systolic_top.h` | Top wrapper |

## Testbench Flow

1. `ArchModel/gemm` dumps random A, B, golden C into `build/gemm_dump/`.
2. HLS testbench reads the dump files.
3. Testbench feeds A/B into `gemm_systolic_top` via `ac_channel`.
4. Compares DUT outputs against golden C.

## Build (Simulation Only)

Requires Algorithmic C headers from `third_party/hlslibs/ac_types`.

```powershell
# From repo root, add hlslibs include path (adjust as needed)
g++ -std=c++17 -Wall -Wextra -O2 ^
    -I third_party/hlslibs/ac_types/include ^
    -I third_party/hlslibs/ac_math/include ^
    src/HlsC/tb/gemm_systolic_tb_main.cpp ^
    -o build/gemm_systolic_tb.exe
```
