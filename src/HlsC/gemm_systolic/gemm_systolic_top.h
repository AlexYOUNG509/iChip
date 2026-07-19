#ifndef ICHIP_HLSC_GEMM_SYSTOLIC_TOP_H_
#define ICHIP_HLSC_GEMM_SYSTOLIC_TOP_H_

#include "gemm_systolic_array.h"

// Top-level wrapper: structural, just instantiates the array and
// connects external streams.
class gemm_systolic_top {
private:
    gemm_systolic_array array_inst_;

public:
    gemm_systolic_top() {}

    void run(ac_channel<gemm_systolic_input_t>& a_in,
             ac_channel<gemm_systolic_input_t>& b_in,
             ac_channel<gemm_systolic_cfg_t>& cfg_in,
             ac_channel<gemm_systolic_output_t>& result_out)
    {
        array_inst_.run(a_in, b_in, cfg_in, result_out);
    }
};

#endif  // ICHIP_HLSC_GEMM_SYSTOLIC_TOP_H_
