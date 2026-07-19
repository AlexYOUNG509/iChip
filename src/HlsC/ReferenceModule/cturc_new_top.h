#ifndef HLSC_CTURC_NEW_TOP_H_
#define HLSC_CTURC_NEW_TOP_H_

#include "cturc_new_fetch_pack.h"
#include "cturc_new_compute.h"
#include "cturc_new_writeback.h"

class cturc_new_top {
private:
    cturc_new_fetch_pack fetch_pack_inst;
    cturc_new_compute compute_inst;
    cturc_new_writeback writeback_inst;

    ac_channel<cturc_new_ctu_input_t> fetch_to_compute_ctu;
    ac_channel<cturc_new_cu16_input_t> fetch_to_compute_cu16;
    ac_channel<cturc_new_ctu_input_t> compute_to_writeback_ctu;
    ac_channel<cturc_new_qp_result_t> compute_to_writeback_qp;

public:
    void run(ac_channel<cturc_new_reg_t>& reg_in,
             ac_channel<cturc_new_ctu_event_t>& ctu_event_in,
             ac_channel<cturc_new_ctu_event_t>& ctu_event_out,
             ac_channel<cturc_new_dmal_start_t>& cturc_lut_rd_start,
             ac_channel<cturc_new_dmal_32bit_data_t>& cturc_lut_data,
             ac_channel<cturc_new_dmal_start_t>& qpoff_rd_start,
             ac_channel<cturc_new_dmal_8bit_data_t>& qpoff_data,
             ac_channel<cturc_new_dmal_start_t>& ttl_rd_start,
             ac_channel<cturc_new_dmal_8bit_data_t>& ttl_data,
             ac_channel<cturc_new_dmal_start_t>& roi_bias_rd_start,
             ac_channel<cturc_new_dmal_8bit_data_t>& roi_bias_data,
             ac_channel<cturc_new_dmal_start_t>& subjective_rd_start,
             ac_channel<cturc_new_dmal_8bit_data_t>& subjective_data,
             ac_channel<cturc_new_dmal_start_t>& motion_mag_rd_start,
             ac_channel<cturc_new_dmal_8bit_data_t>& motion_mag_data,
             ac_channel<cturc_new_dmal_start_t>& skin_type_rd_start,
             ac_channel<cturc_new_dmal_8bit_data_t>& skin_type_data,
             ac_channel<cturc_new_param_req_t>& param_wr_req_out,
             ac_channel<cturc_new_param_data_t>& param_wr_data_out)
    {
        fetch_pack_inst.run(reg_in,
                            cturc_lut_rd_start,
                            qpoff_rd_start,
                            ttl_rd_start,
                            roi_bias_rd_start,
                            subjective_rd_start,
                            motion_mag_rd_start,
                            skin_type_rd_start,
                            ctu_event_in,
                            qpoff_data,
                            roi_bias_data,
                            fetch_to_compute_ctu,
                            fetch_to_compute_cu16);

        compute_inst.run(fetch_to_compute_ctu,
                         fetch_to_compute_cu16,
                         ttl_data,
                         subjective_data,
                         motion_mag_data,
                         skin_type_data,
                         compute_to_writeback_ctu,
                         compute_to_writeback_qp);

        writeback_inst.run(compute_to_writeback_ctu,
                           compute_to_writeback_qp,
                           cturc_lut_data,
                           param_wr_req_out,
                           param_wr_data_out,
                           ctu_event_out);
    }
};

#endif  // HLSC_CTURC_NEW_TOP_H_