#ifndef ICHIP_ARCHMODEL_GEMM_H_
#define ICHIP_ARCHMODEL_GEMM_H_

#include <cstdint>
#include <vector>

namespace ichip::archmodel::gemm {

using input_t = std::int16_t;
using accum_t = std::int32_t;

struct GemmShape {
    int m;
    int n;
    int k;
};

struct GemmStats {
    std::int64_t macs = 0;
    std::int64_t a_reads = 0;
    std::int64_t b_reads = 0;
    std::int64_t c_reads = 0;
    std::int64_t c_writes = 0;
};

inline int row_major_index(int row, int col, int cols)
{
    return row * cols + col;
}

void gemm_top(const input_t* a,
              const input_t* b,
              accum_t* c,
              GemmShape shape,
              GemmStats* stats = nullptr);

void gemm_reference(const std::vector<input_t>& a,
                    const std::vector<input_t>& b,
                    std::vector<accum_t>& c,
                    GemmShape shape,
                    GemmStats* stats = nullptr);

void gemm_tiled(const std::vector<input_t>& a,
                const std::vector<input_t>& b,
                std::vector<accum_t>& c,
                GemmShape shape,
                int tile_m,
                int tile_n,
                int tile_k,
                GemmStats* stats = nullptr);

bool equal_matrix(const std::vector<accum_t>& lhs,
                  const std::vector<accum_t>& rhs);

}  // namespace ichip::archmodel::gemm

#endif  // ICHIP_ARCHMODEL_GEMM_H_
