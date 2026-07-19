#ifndef ICHIP_HLSC_GEMM_SYSTOLIC_COMMON_H_
#define ICHIP_HLSC_GEMM_SYSTOLIC_COMMON_H_

#include "ac_channel.h"
#include "ac_int.h"

// PE array dimensions
static const int GEMM_SYSTOLIC_ARRAY_M = 4;
static const int GEMM_SYSTOLIC_ARRAY_N = 4;
// Maximum K depth
static const int GEMM_SYSTOLIC_MAX_K = 16;

// Data types, aligned with ArchModel
typedef ac_int<16, true>  gemm_systolic_input_t;
typedef ac_int<32, true>  gemm_systolic_accum_t;

// Packet passed between PEs
struct gemm_systolic_pe_pkt_t {
    gemm_systolic_input_t data;
    ac_int<1, false>      valid;
};

// Top-level output packet
struct gemm_systolic_output_t {
    ac_int<3, false>       row;
    ac_int<3, false>       col;
    gemm_systolic_accum_t  value;
    ac_int<1, false>       last;
};

// Top-level configuration
struct gemm_systolic_cfg_t {
    ac_int<8, false> m;
    ac_int<8, false> n;
    ac_int<8, false> k;
};

#endif  // ICHIP_HLSC_GEMM_SYSTOLIC_COMMON_H_
