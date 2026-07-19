#ifndef HLSC_CTURC_NEW_COMMON_H_
#define HLSC_CTURC_NEW_COMMON_H_

#include "ac_channel.h"
#include "ac_int.h"
#include "ac_sync.h"
#include "../../../LibEncoder/hai/yaml/reg/inc/encoder_reg_ao.h"

static const int CTURC_NEW_CU16_NUM = 64;
typedef ac_int<8, false> cturc_new_dmal_8bit_data_t;
typedef ac_int<32, false> cturc_new_dmal_32bit_data_t;
typedef ac_int<1, false> cturc_new_dmal_start_t;

struct cturc_new_ctu_event_t {
    ac_int<16, false> ctu_x;
    ac_int<16, false> ctu_y;
};

struct cturc_new_reg_t {
    encoder_reg_ao::VEP0_CTURC_CFG cturc_cfg;
    encoder_reg_ao::VEP0_CTURC_CHROMA_WEIGHT cturc_chroma_weight;
    encoder_reg_ao::VEP0_CTURC_FQP cturc_fqp;
    encoder_reg_ao::VEP0_ENC_CFG enc_cfg;
    encoder_reg_ao::VEP0_MCTFQP_CFG mctfqp_cfg;
    encoder_reg_ao::VEP0_MCTFQP_N_CU16 mctfqp_n_cu16;
    encoder_reg_ao::VEP0_MCTFQP_PROPTH mctfqp_propth;
    encoder_reg_ao::VEP0_MCTFQP_QPOFF mctfqp_qpoff;
    encoder_reg_ao::VEP0_MCTFQP_SLOPE mctfqp_slope;
    encoder_reg_ao::VEP0_PIC_PARAM pic_param;
    encoder_reg_ao::VEP0_PIC_SIZE_CTU pic_size_ctu;
    encoder_reg_ao::VEP0_PIC_SIZE_PIXEL pic_size_pixel;
    encoder_reg_ao::VEP0_ROI_CFG2 roi_cfg2;
    encoder_reg_ao::VEP0_ROI_CFG roi_cfg;
    encoder_reg_ao::VEP0_SKIN_QP_ADJRATIO skin_qp_adjratio;
    encoder_reg_ao::VEP0_SKIN_QP_CFG skin_qp_cfg;
    encoder_reg_ao::VEP0_SLICE_CFG slice_cfg;
    encoder_reg_ao::VEP0_SLICE_LAMBDA_C slice_lambda_c;
    encoder_reg_ao::VEP0_SLICE_LAMBDA_Y slice_lambda_y;
    encoder_reg_ao::VEP0_SUBJECTIVE_AGMVGRAD subjective_agmvgrad;
    encoder_reg_ao::VEP0_SUBJECTIVE_QP_CFG subjective_qp_cfg;
    encoder_reg_ao::VEP0_VE_CFG ve_cfg;
};

struct cturc_new_lut_t {
    ac_int<32, false> lambda[64];
    ac_int<32, false> lambda_sqrt[64];
    ac_int<32, false> dist_scale[64];
    ac_int<32, false> satd_scale[64];
    ac_int<32, false> chroma_weight[32];
};

struct cturc_new_subjective_t {
    ac_int<1, false> text_ctu_map;
    ac_int<5, false> num_text_blks;
    ac_int<9, true> grad_ctu_map;
    ac_int<8, false> avg_pixel_ctu_map;
    ac_int<1, false> light_noise_map;
    ac_int<1, false> hog_ctu_map;
    ac_int<7, false> hog_blk_cnt_plus1;
    ac_int<7, false> hog_blk_cnt;
};

struct cturc_new_ctu_input_t {
    cturc_new_reg_t reg;
    cturc_new_ctu_event_t event;
};

struct cturc_new_cu16_pos_t {
    ac_int<6, false> z_idx;
    ac_int<6, false> raster_idx;
    ac_int<3, false> x;
    ac_int<3, false> y;
    ac_int<1, false> valid;
};

struct cturc_new_cu16_input_t {
    cturc_new_cu16_pos_t pos;
    ac_int<16, true> base_qpoff_x256;
    ac_int<16, false> inv_qscale;
    ac_int<1, false> roi_flag;
    ac_int<16, true> roi_bias;
};

struct cturc_new_qp_result_t {
    ac_int<2, false> qg_size;
    ac_int<3, false> x;
    ac_int<3, false> y;
    ac_int<6, false> qp;
    ac_int<1, false> last;
};

struct cturc_new_param_req_t {
    ac_int<2, false> qg_size;
    ac_int<3, false> x;
    ac_int<3, false> y;
};

struct cturc_new_param_data_t {
    ac_int<12, false> chroma_weight;
    ac_int<12, false> alf_chroma_weight;
    ac_int<24, false> dist_scale;
    ac_int<21, false> satd_scale;
    ac_int<15, false> lambda_sqrt_uv;
    ac_int<16, false> lambda_sqrt;
    ac_int<28, false> lambda_uv;
    ac_int<28, false> lambda;
    ac_int<7, true> qp_uv;
    ac_int<6, false> qp;
};

#endif  // HLSC_CTURC_NEW_COMMON_H_