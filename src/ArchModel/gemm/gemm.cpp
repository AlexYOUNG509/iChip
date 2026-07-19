#include "gemm.h"

#include <algorithm>
#include <stdexcept>

namespace ichip::archmodel::gemm {

namespace {

void validate_inputs(const std::vector<input_t>& a,
                     const std::vector<input_t>& b,
                     const std::vector<accum_t>& c,
                     GemmShape shape)
{
    if (shape.m <= 0 || shape.n <= 0 || shape.k <= 0) {
        throw std::invalid_argument("GEMM shape dimensions must be positive");
    }
    if (static_cast<int>(a.size()) != shape.m * shape.k) {
        throw std::invalid_argument("A size does not match M x K");
    }
    if (static_cast<int>(b.size()) != shape.k * shape.n) {
        throw std::invalid_argument("B size does not match K x N");
    }
    if (static_cast<int>(c.size()) != shape.m * shape.n) {
        throw std::invalid_argument("C size does not match M x N");
    }
}

void validate_top_inputs(const input_t* a,
                         const input_t* b,
                         const accum_t* c,
                         GemmShape shape)
{
    if (shape.m <= 0 || shape.n <= 0 || shape.k <= 0) {
        throw std::invalid_argument("GEMM shape dimensions must be positive");
    }
    if (a == nullptr || b == nullptr || c == nullptr) {
        throw std::invalid_argument("GEMM input and output pointers must be valid");
    }
}

}  // namespace

void gemm_top(const input_t* a,
              const input_t* b,
              accum_t* c,
              GemmShape shape,
              GemmStats* stats)
{
    validate_top_inputs(a, b, c, shape);
    if (stats != nullptr) {
        *stats = GemmStats();
    }
    //C[m][n] = Σ(k=0..K-1) A[m][k] * B[k][n]
    for (int m = 0; m < shape.m; ++m) {
        for (int n = 0; n < shape.n; ++n) {
            accum_t sum = 0;
            for (int k = 0; k < shape.k; ++k) {
                const input_t a_value = a[row_major_index(m, k, shape.k)];
                const input_t b_value = b[row_major_index(k, n, shape.n)];
                sum += static_cast<accum_t>(a_value) *
                       static_cast<accum_t>(b_value);

                if (stats != nullptr) {
                    ++stats->macs;
                    ++stats->a_reads;
                    ++stats->b_reads;
                }
            }
            c[row_major_index(m, n, shape.n)] = sum;
            if (stats != nullptr) {
                ++stats->c_writes;
            }
        }
    }
}

void gemm_reference(const std::vector<input_t>& a,
                    const std::vector<input_t>& b,
                    std::vector<accum_t>& c,
                    GemmShape shape,
                    GemmStats* stats)
{
    validate_inputs(a, b, c, shape);
    gemm_top(a.data(), b.data(), c.data(), shape, stats);
}

void gemm_tiled(const std::vector<input_t>& a,
                const std::vector<input_t>& b,
                std::vector<accum_t>& c,
                GemmShape shape,
                int tile_m,
                int tile_n,
                int tile_k,
                GemmStats* stats)
{
    validate_inputs(a, b, c, shape);
    if (tile_m <= 0 || tile_n <= 0 || tile_k <= 0) {
        throw std::invalid_argument("Tile sizes must be positive");
    }
    if (stats != nullptr) {
        *stats = GemmStats();
    }
    std::fill(c.begin(), c.end(), 0);
    // C[m][n] = (A[m][0]*B[0][n] + A[m][1]*B[1][n])    // kk = 0, k = 0,1
    //         + (A[m][2]*B[2][n] + A[m][3]*B[3][n])    // kk = 2, k = 2,3
    for (int mm = 0; mm < shape.m; mm += tile_m) {
        for (int nn = 0; nn < shape.n; nn += tile_n) {
            for (int kk = 0; kk < shape.k; kk += tile_k) {
                const int m_end = std::min(mm + tile_m, shape.m);
                const int n_end = std::min(nn + tile_n, shape.n);
                const int k_end = std::min(kk + tile_k, shape.k);

                for (int m = mm; m < m_end; ++m) {
                    for (int n = nn; n < n_end; ++n) {
                        accum_t sum = c[row_major_index(m, n, shape.n)];
                        if (stats != nullptr) {
                            ++stats->c_reads;
                        }

                        for (int k = kk; k < k_end; ++k) {
                            const input_t a_value =
                                a[row_major_index(m, k, shape.k)];
                            const input_t b_value =
                                b[row_major_index(k, n, shape.n)];
                            sum += static_cast<accum_t>(a_value) *
                                   static_cast<accum_t>(b_value);

                            if (stats != nullptr) {
                                ++stats->macs;
                                ++stats->a_reads;
                                ++stats->b_reads;
                            }
                        }

                        c[row_major_index(m, n, shape.n)] = sum;
                        if (stats != nullptr) {
                            ++stats->c_writes;
                        }
                    }
                }
            }
        }
    }
}

bool equal_matrix(const std::vector<accum_t>& lhs,
                  const std::vector<accum_t>& rhs)
{
    return lhs == rhs;
}

}  // namespace ichip::archmodel::gemm
