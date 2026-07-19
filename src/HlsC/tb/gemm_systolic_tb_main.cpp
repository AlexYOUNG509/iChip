#include "gemm_systolic_tb.h"

int main()
{
    std::printf("=== GEMM Systolic Array HLS Testbench ===\n\n");

    const gemm_systolic_tb_report_t report = gemm_systolic_run_tb();

    const int total = report.passed + report.failed;
    std::printf("\n=== RESULTS ===\n");
    std::printf("  total   = %d\n", total);
    std::printf("  passed  = %d\n", report.passed);
    std::printf("  failed  = %d\n", report.failed);

    if (report.failed == 0) {
        std::printf("\nPASS: systolic array matches golden model\n");
        return 0;
    }

    std::printf("\nFAIL: %d mismatches found\n", report.failed);
    return 1;
}
