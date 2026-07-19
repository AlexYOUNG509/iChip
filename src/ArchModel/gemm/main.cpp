#include "gemm.h"

#include <cstdio>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace gemm = ichip::archmodel::gemm;

namespace {

// 输出 dump 文件供 HLS testbench 读取
void dump_gemm_data(const std::vector<gemm::input_t>& a,
                    const std::vector<gemm::input_t>& b,
                    const std::vector<gemm::accum_t>& c,
                    gemm::GemmShape shape,
                    const char* dump_dir)
{
    std::string mkdir_cmd = std::string("mkdir -p ") + dump_dir + " 2>nul";
    std::system(mkdir_cmd.c_str());

    std::string shape_path = std::string(dump_dir) + "/shape.txt";
    FILE* f_shape = fopen(shape_path.c_str(), "w");
    if (f_shape) {
        fprintf(f_shape, "%d %d %d", shape.m, shape.n, shape.k);
        fclose(f_shape);
    }

    std::string a_path = std::string(dump_dir) + "/a_dump.bin";
    std::string b_path = std::string(dump_dir) + "/b_dump.bin";
    std::string c_path = std::string(dump_dir) + "/c_dump.bin";

    FILE* f_a = fopen(a_path.c_str(), "wb");
    FILE* f_b = fopen(b_path.c_str(), "wb");
    FILE* f_c = fopen(c_path.c_str(), "wb");

    if (f_a) fwrite(a.data(), sizeof(gemm::input_t), a.size(), f_a);
    if (f_b) fwrite(b.data(), sizeof(gemm::input_t), b.size(), f_b);
    if (f_c) fwrite(c.data(), sizeof(gemm::accum_t), c.size(), f_c);

    if (f_a) fclose(f_a);
    if (f_b) fclose(f_b);
    if (f_c) fclose(f_c);

    std::cout << "\nDump files written to " << dump_dir << "/\n";
}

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

    // Dump input and golden output for HLS verification
    dump_gemm_data(a, b, c_ref, shape, "build/gemm_dump");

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
