#ifndef ICHIP_HLSC_GEMM_SYSTOLIC_ARRAY_H_
#define ICHIP_HLSC_GEMM_SYSTOLIC_ARRAY_H_

#include "gemm_systolic_pe.h"

// PE array: GEMM_SYSTOLIC_ARRAY_M rows x GEMM_SYSTOLIC_ARRAY_N columns.
// Output-stationary; results are read out during drain phase.
class gemm_systolic_array {
private:
    enum array_state_t {
        ARRAY_IDLE = 0,
        ARRAY_LOAD = 1,
        ARRAY_DRAIN = 2
    };

    gemm_systolic_pe pe_[GEMM_SYSTOLIC_ARRAY_M][GEMM_SYSTOLIC_ARRAY_N];

    // Horizontal channels: pe[r][c] → pe[r][c+1]
    ac_channel<gemm_systolic_pe_pkt_t>
        a_horiz_[GEMM_SYSTOLIC_ARRAY_M][GEMM_SYSTOLIC_ARRAY_N + 1];
    // Vertical channels: pe[r][c] → pe[r+1][c]
    ac_channel<gemm_systolic_pe_pkt_t>
        b_vert_[GEMM_SYSTOLIC_ARRAY_M + 1][GEMM_SYSTOLIC_ARRAY_N];

    array_state_t state_;
    ac_int<8, false> k_count_;
    ac_int<8, false> total_k_;
    ac_int<3, false> drain_row_;
    ac_int<3, false> drain_col_;

    void reset_pes()
    {
        for (int r = 0; r < GEMM_SYSTOLIC_ARRAY_M; ++r) {
            for (int c = 0; c < GEMM_SYSTOLIC_ARRAY_N; ++c) {
                pe_[r][c].reset();
            }
        }
    }

    // Drive all PEs for one cycle
    void step_array()
    {
#pragma HLS INLINE
        for (int r = 0; r < GEMM_SYSTOLIC_ARRAY_M; ++r) {
            for (int c = 0; c < GEMM_SYSTOLIC_ARRAY_N; ++c) {
                pe_[r][c].step(
                    a_horiz_[r][c],     // a_in  from left PE
                    b_vert_[r][c],      // b_in  from top PE
                    a_horiz_[r][c + 1], // a_out to right PE
                    b_vert_[r + 1][c]   // b_out to bottom PE
                );
            }
        }
    }

    // Feed one row of A values and one row of B values into array edges
    bool feed_edges(ac_channel<gemm_systolic_input_t>& a_data,
                    ac_channel<gemm_systolic_input_t>& b_data)
    {
        gemm_systolic_pe_pkt_t a_pkt, b_pkt;
        a_pkt.valid = 1;
        b_pkt.valid = 1;

        bool has_any = false;
        for (int r = 0; r < GEMM_SYSTOLIC_ARRAY_M; ++r) {
            gemm_systolic_input_t val;
            if (a_data.nb_read(val)) {
                a_pkt.data = val;
                a_horiz_[r][0].write(a_pkt);
                has_any = true;
            }
        }
        for (int c = 0; c < GEMM_SYSTOLIC_ARRAY_N; ++c) {
            gemm_systolic_input_t val;
            if (b_data.nb_read(val)) {
                b_pkt.data = val;
                b_vert_[0][c].write(b_pkt);
                has_any = true;
            }
        }
        return has_any;
    }

    // Drain one result from the PE array each call
    bool drain_one(ac_channel<gemm_systolic_output_t>& result_out)
    {
        gemm_systolic_output_t out;
        out.value = pe_[drain_row_][drain_col_].accum();
        out.row   = drain_row_;
        out.col   = drain_col_;

        drain_col_ = drain_col_ + 1;
        if (drain_col_ == GEMM_SYSTOLIC_ARRAY_N) {
            drain_col_ = 0;
            drain_row_ = drain_row_ + 1;
        }

        const bool is_last =
            (drain_row_ == GEMM_SYSTOLIC_ARRAY_M && drain_col_ == 0);
        out.last = is_last ? ac_int<1, false>(1) : ac_int<1, false>(0);
        result_out.write(out);
        return is_last;
    }

public:
    gemm_systolic_array()
        : state_(ARRAY_IDLE),
          k_count_(0),
          total_k_(0),
          drain_row_(0),
          drain_col_(0)
    {
    }

    ac_int<1, false> busy() const { return state_ != ARRAY_IDLE; }

    void run(ac_channel<gemm_systolic_input_t>& a_data,
             ac_channel<gemm_systolic_input_t>& b_data,
             ac_channel<gemm_systolic_cfg_t>& cfg_in,
             ac_channel<gemm_systolic_output_t>& result_out)
    {
        switch (state_) {
        case ARRAY_IDLE:
            gemm_systolic_cfg_t cfg;
            if (cfg_in.nb_read(cfg)) {
                reset_pes();
                total_k_    = cfg.k;
                k_count_    = 0;
                drain_row_  = 0;
                drain_col_  = 0;
                state_      = ARRAY_LOAD;
            }
            break;

        case ARRAY_LOAD:
            if (feed_edges(a_data, b_data)) {
                k_count_ = k_count_ + 1;
            } else {
                state_ = ARRAY_DRAIN;
            }
            step_array();
            break;

        case ARRAY_DRAIN:
            if (drain_one(result_out)) {
                state_ = ARRAY_IDLE;
            }
            break;

        default:
            state_ = ARRAY_IDLE;
            break;
        }
    }
};

#endif  // ICHIP_HLSC_GEMM_SYSTOLIC_ARRAY_H_
