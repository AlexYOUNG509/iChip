#ifndef ICHIP_HLSC_GEMM_SYSTOLIC_PE_H_
#define ICHIP_HLSC_GEMM_SYSTOLIC_PE_H_

#include "gemm_systolic_common.h"

// Single processing element.
// Output-stationary: partial sum stays inside the PE.
// A flows left → right, B flows top → bottom.
class gemm_systolic_pe {
private:
    gemm_systolic_accum_t accum_;
    ac_int<1, false>      active_;

public:
    gemm_systolic_pe()
        : accum_(0), active_(false)
    {
    }

    void reset()
    {
        accum_  = 0;
        active_ = false;
    }

    gemm_systolic_accum_t accum() const { return accum_; }

    // Called once per cycle: reads A from left PE, B from top PE,
    // computes MAC, passes A to right PE, B to bottom PE.
    void step(ac_channel<gemm_systolic_pe_pkt_t>& a_in,
              ac_channel<gemm_systolic_pe_pkt_t>& b_in,
              ac_channel<gemm_systolic_pe_pkt_t>& a_out,
              ac_channel<gemm_systolic_pe_pkt_t>& b_out)
    {
        gemm_systolic_pe_pkt_t a_pkt, b_pkt;
        const bool has_a = a_in.nb_read(a_pkt);
        const bool has_b = b_in.nb_read(b_pkt);

        if (has_a && has_b) {
            accum_ += static_cast<gemm_systolic_accum_t>(a_pkt.data) *
                      static_cast<gemm_systolic_accum_t>(b_pkt.data);
            active_ = true;
        }

        // Forward data to neighbours
        if (has_a) {
            a_out.write(a_pkt);
        }
        if (has_b) {
            b_out.write(b_pkt);
        }
    }
};

#endif  // ICHIP_HLSC_GEMM_SYSTOLIC_PE_H_
