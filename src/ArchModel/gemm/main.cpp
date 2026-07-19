#include "gemm.h"

#include <iostream>
#include <random>
#include <vector>

namespace gemm = ichip::archmodel::gemm;

namespace {

void print_matrix(const std::vector<gemm::accum_t>& matrix,
                  int rows,
                  int cols)
{
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            std::cout << matrix[gemm::row_major_index(r, c, cols)] << ' ';
        }
        std::cout << '\n';
    }
}

void print_stats(const char* name, const gemm::GemmStats& stats)
{
    std::cout << name << " stats:\n";
    std::cout << "  macs     = " << stats.macs << '\n';
    std::cout << "  a_reads  = " << stats.a_reads << '\n';
    std::cout << "  b_reads  = " << stats.b_reads << '\n';
    std::cout << "  c_reads  = " << stats.c_reads << '\n';
    std::cout << "  c_writes = " << stats.c_writes << '\n';
}

std::vector<gemm::input_t> make_random_matrix(int rows,
                                              int cols,
                                              std::mt19937& rng)
{
    std::uniform_int_distribution<int> dist(-8, 8);
    std::vector<gemm::input_t> matrix(rows * cols);
    for (gemm::input_t& value : matrix) {
        value = static_cast<gemm::input_t>(dist(rng));
    }
    return matrix;
}

}  // namespace

int main()
{
    const gemm::GemmShape shape{4, 4, 4};
    constexpr unsigned int seed = 20260718;
    std::mt19937 rng(seed);

    // Testbench-owned random input tensors. A fixed seed keeps failures
    // reproducible while avoiding hand-written matrix values.
    const std::vector<gemm::input_t> a =
        make_random_matrix(shape.m, shape.k, rng);
    const std::vector<gemm::input_t> b =
        make_random_matrix(shape.k, shape.n, rng);

    std::vector<gemm::accum_t> c_ref(shape.m * shape.n, 0);
    std::vector<gemm::accum_t> c_tiled(shape.m * shape.n, 0);

    gemm::GemmStats ref_stats;
    gemm::GemmStats tiled_stats;
    gemm::gemm_top(a.data(), b.data(), c_ref.data(), shape, &ref_stats);
    gemm::gemm_tiled(a, b, c_tiled, shape, 2, 2, 2, &tiled_stats);

    std::cout << "Random seed = " << seed << "\n\n";
    std::cout << "Reference GEMM result:\n";
    print_matrix(c_ref, shape.m, shape.n);
    std::cout << '\n';

    print_stats("Reference", ref_stats);
    std::cout << '\n';
    print_stats("Tiled", tiled_stats);
    std::cout << '\n';

    if (!gemm::equal_matrix(c_ref, c_tiled)) {
        std::cerr << "ERROR: tiled GEMM does not match reference GEMM\n";
        return 1;
    }

    std::cout << "PASS: tiled GEMM matches reference GEMM\n";
    return 0;
}
