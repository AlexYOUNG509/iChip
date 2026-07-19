#ifndef HLSC_CTURC_NEW_FUNC_H_
#define HLSC_CTURC_NEW_FUNC_H_

#include "cturc_new_common.h"
#include "ifunctions.h"
#include "../cturc/cturc.h"

inline ac_int<6, false> cturc_new_raster_to_z(
    ac_int<3, false> x,
    ac_int<3, false> y)
{
    ac_int<6, false> z;
    z[0] = x[0];
    z[1] = y[0];
    z[2] = x[1];
    z[3] = y[1];
    z[4] = x[2];
    z[5] = y[2];
    return z;
}

inline ac_int<6, false> cturc_new_z_to_raster(
    ac_int<6, false> z)
{
    ac_int<6, false> raster;
    raster[0] = z[0];
    raster[1] = z[2];
    raster[2] = z[4];
    raster[3] = z[1];
    raster[4] = z[3];
    raster[5] = z[5];
    return raster;
}

inline ac_int<6, false> cturc_new_vertical_split_index(
    ac_int<3, false> x,
    ac_int<3, false> y)
{
    ac_int<6, false> idx;
    idx[0] = x[0];
    idx[1] = x[1];
    idx[2] = y[0];
    idx[3] = y[1];
    idx[4] = y[2];
    idx[5] = x[2];
    return idx;
}

inline ac_int<1, false> cturc_new_cu16_valid(
    const cturc_new_reg_t& reg,
    ac_int<16, false> ctu_x,
    ac_int<16, false> ctu_y,
    ac_int<3, false> cu16_x,
    ac_int<3, false> cu16_y)
{
    ac_int<23, false> px = 0;
    ac_int<23, false> py = 0;
    px.set_slc(7, ctu_x);
    px.set_slc(4, cu16_x);
    py.set_slc(7, ctu_y);
    py.set_slc(4, cu16_y);

    const ac_int<16, false> width = reg.pic_size_pixel.width;
    const ac_int<16, false> height = reg.pic_size_pixel.height;
    const ac_int<1, false> x_valid = px < width;
    const ac_int<1, false> y_valid = py < height;
    return x_valid & y_valid;
}

inline ac_int<2, false> cturc_new_cu64_index_for_cu16(
    ac_int<3, false> x,
    ac_int<3, false> y)
{
    ac_int<2, false> idx;
    idx[0] = x[2];
    idx[1] = y[2];
    return idx;
}

inline ac_int<32, true> cturc_new_clip3(
    ac_int<32, true> min_value,
    ac_int<32, true> max_value,
    ac_int<32, true> value)
{
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {
        return max_value;
    }
    return value;
}

inline ac_int<6, false> cturc_new_clip_qp6(ac_int<32, true> qp)
{
    if (qp < 0) {
        return 0;
    }
    if (qp > 63) {
        return 63;
    }
    return qp.slc<6>(0);
}

inline ac_int<32, true> cturc_new_div32_trunc(
    ac_int<32, true> value)
{
    ac_int<33, true> wide = value;
    if (wide < 0) {
        return -((-wide) >> 5);
    }
    return wide >> 5;
}

inline ac_int<32, true> cturc_new_div256_trunc(
    ac_int<32, true> value)
{
    ac_int<33, true> wide = value;
    if (wide < 0) {
        return -((-wide) >> 8);
    }
    return wide >> 8;
}

inline ac_int<32, true> cturc_new_qp2qscale_266(
    ac_int<32, true> qp)
{
    ac_int<32, true> clipped_qp = qp;
    if (clipped_qp < -256) {
        clipped_qp = -256;
    } else if (clipped_qp > 255) {
        clipped_qp = 255;
    }
    const ac_int<9, false> index = clipped_qp + 256;
    return ac_int<32, false>(qscale_table[index]);
}

inline ac_int<32, true> cturc_new_qscale2qp_266(
    ac_int<32, false> qscale_in)
{
    ac_int<7, false> qscale_index;
    ac_int<4, false> log2_scale;
    if (qscale_in < 0x80) {
        qscale_index = qscale_in;
        log2_scale = 10;
    } else if (qscale_in < 0x100) {
        qscale_index = qscale_in >> 1;
        log2_scale = 9;
    } else if (qscale_in < 0x200) {
        qscale_index = qscale_in >> 2;
        log2_scale = 8;
    } else if (qscale_in < 0x400) {
        qscale_index = qscale_in >> 3;
        log2_scale = 7;
    } else if (qscale_in < 0x1000) {
        qscale_index = qscale_in >> 5;
        log2_scale = 5;
    } else {
        const ac_int<25, false> scaled = qscale_in >> 7;
        qscale_index = scaled >= 128
                           ? ac_int<7, false>(127)
                           : ac_int<7, false>(scaled);
        log2_scale = 3;
    }

    const ac_int<32, true> log_lut_value =
        ac_int<32, false>(log_lut_266[qscale_index]);
    const ac_int<32, true> log_res =
        log_lut_value - ac_int<32, true>(log2_scale) * 177;
    const ac_int<48, true> product =
        ac_int<48, true>(log_res) * 554;
    ac_int<48, true> scaled_log;
    if (product < 0) {
        scaled_log = -((-product) >> 8);
    } else {
        scaled_log = product >> 8;
    }
    return ac_int<32, true>(768 + scaled_log);
}

inline ac_int<16, true> cturc_new_get_mctf_dqp_from_fil_prop(
    const cturc_new_reg_t& reg,
    ac_int<32, true> fil_prop)
{
    if (!reg.mctfqp_cfg.en) {
        return 0;
    }

    const ac_int<12, true> th_lo_raw =
        ac_int<12, false>(reg.mctfqp_propth.FilPropThLo);
    const ac_int<12, true> th_hi_raw =
        ac_int<12, false>(reg.mctfqp_propth.FilPropThHi);
    const ac_int<12, true> lo_qp_plus_raw =
        ac_int<12, false>(reg.mctfqp_qpoff.LoQPPlus);
    const ac_int<12, true> hi_qp_minus_raw =
        ac_int<12, false>(reg.mctfqp_qpoff.HiQPMinus);
    const ac_int<32, true> th_lo = th_lo_raw;
    const ac_int<32, true> th_hi = th_hi_raw;
    const ac_int<32, true> lo_qp_plus = lo_qp_plus_raw;
    const ac_int<32, true> hi_qp_minus = hi_qp_minus_raw;
    const ac_int<32, true> slope =
        ac_int<32, false>(reg.mctfqp_slope.data);
    const ac_int<1, false> use_linear_mode =
        (reg.mctfqp_cfg.mode & 0x1) != 0;

    ac_int<32, true> dqp = 0;
    if (fil_prop < th_lo) {
        dqp = lo_qp_plus;
    } else if (fil_prop >= th_hi) {
        dqp = hi_qp_minus;
    } else if (use_linear_mode) {
        const ac_int<65, true> product =
            ac_int<33, true>(slope) *
            ac_int<33, true>(fil_prop - th_lo);
        dqp = ac_int<32, true>(product >> 8) + lo_qp_plus;
        dqp = cturc_new_clip3(-2048, 2047, dqp);
    }
    return dqp.slc<16>(0);
}

inline ac_int<32, true> cturc_new_get_roi_qpoff(
    const cturc_new_reg_t& reg,
    ac_int<1, false> roi_flag,
    ac_int<16, true> roi_bias_map_value)
{
    if (reg.roi_cfg.mode == 0) {
        return 0;
    }

    const ac_int<32, true> qp_delta_roi = ac_int<14, false>(reg.roi_cfg.qp_delta_ROI);
    const ac_int<32, true> qp_delta_non_roi = ac_int<14, false>(reg.roi_cfg.qp_delta_nonROI);
    const ac_int<32, true> roi_factor = ac_int<16, false>(reg.roi_cfg2.RoiFactor);
    const ac_int<1, false> roi_bias_mode = (reg.roi_cfg.mode & 0x2) != 0;
    ac_int<32, true> roi_bias = 0;
    if (roi_bias_mode) {
        if (roi_flag) {
            if (reg.roi_cfg2.FrameLevel != reg.roi_cfg2.Log2GopSize) {
                roi_bias = roi_bias_map_value;
            }
        } else if (reg.roi_cfg2.FrameLevel > 1 &&
                   (qp_delta_non_roi - qp_delta_roi) > 768) {
            roi_bias = roi_bias_map_value;
        } else {
            roi_bias = roi_factor;
        }
    }
    ac_int<32, true> roi_delta = qp_delta_non_roi;
    if (roi_flag) {
        roi_delta = -qp_delta_roi;
    }
    return roi_delta + roi_bias;
}

inline ac_int<2, false> cturc_new_subjective_index(
    ac_int<2, false> qg_size,
    ac_int<3, false> qg_x,
    ac_int<3, false> qg_y)
{
    ac_int<2, false> index = 0;
    if (qg_size == 0) {
        index[0] = qg_x[2];
        index[1] = qg_y[2];
    } else if (qg_size == 1) {
        index[0] = qg_x[1];
        index[1] = qg_y[1];
    } else if (qg_size == 2) {
        index[0] = qg_x[0];
        index[1] = qg_y[0];
    }
    return index;
}

inline ac_int<32, true> cturc_new_get_subjective_qpoff(
    const cturc_new_reg_t& reg,
    const cturc_new_ctu_event_t& event,
    ac_int<32, true> cur_qp,
    ac_int<2, false> qg_size,
    ac_int<3, false> qg_x,
    ac_int<3, false> qg_y,
    const cturc_new_subjective_t subjective[4],
    const ac_int<16, false> motion_mag[4])
{
    const ac_int<1, false> subjective_enabled =
        reg.subjective_qp_cfg.motion_en ||
        reg.subjective_qp_cfg.text_en ||
        reg.subjective_qp_cfg.hog_en;
    if (!subjective_enabled) {
        return 0;
    }

    const ac_int<1, false> is_i_slice =
        reg.slice_cfg.sliceType == 2;
    if (reg.roi_cfg2.FrameLevel >
            reg.subjective_qp_cfg.subOptLevelTH ||
        (reg.subjective_qp_cfg.subOptNoISlice && is_i_slice)) {
        return 0;
    }

    ac_int<23, false> ctu_pixel_x = 0;
    ac_int<23, false> ctu_pixel_y = 0;
    ctu_pixel_x.set_slc(7, event.ctu_x);
    ctu_pixel_y.set_slc(7, event.ctu_y);
    const ac_int<24, true> width_remaining =
        ac_int<24, false>(reg.pic_size_pixel.width) -
        ac_int<24, false>(ctu_pixel_x);
    const ac_int<24, true> height_remaining =
        ac_int<24, false>(reg.pic_size_pixel.height) -
        ac_int<24, false>(ctu_pixel_y);
    const ac_int<8, false> ctu_width =
        width_remaining >= 128
            ? ac_int<8, false>(128)
            : ac_int<8, false>(width_remaining);
    const ac_int<8, false> ctu_height =
        height_remaining >= 128
            ? ac_int<8, false>(128)
            : ac_int<8, false>(height_remaining);

    const ac_int<1, false> large_qg = qg_size >= 2;
    const ac_int<1, false> ctu_qp_limit =
        large_qg
            ? ac_int<1, false>(
                  cur_qp >=
                  29 + ac_int<32, false>(reg.roi_cfg2.FrameLevel))
            : ac_int<1, false>(reg.subjective_qp_cfg.subQPLimit != 0);
    if (!ctu_qp_limit) {
        return 0;
    }

    ac_int<12, true> grad = 0;
    ac_int<10, false> avg_pel = 0;
    ac_int<18, false> motion = 0;
    ac_int<3, false> text_count = 0;
    ac_int<3, false> hog_count = 0;
    ac_int<3, false> light_noise_count = 0;
    ac_int<2, false> selected_count = 1;
    ac_int<2, false> selected_index[4];
    selected_index[0] =
        cturc_new_subjective_index(qg_size, qg_x, qg_y);
    selected_index[1] = 0;
    selected_index[2] = 0;
    selected_index[3] = 0;

    if (qg_size == 3) {
        if (ctu_width <= 64 && ctu_height <= 64) {
            selected_index[0] = 0;
        } else if (ctu_width > 64 && ctu_height <= 64) {
            selected_count = 2;
            selected_index[0] = 0;
            selected_index[1] = 1;
        } else if (ctu_width <= 64 && ctu_height > 64) {
            selected_count = 2;
            selected_index[0] = 0;
            selected_index[1] = 2;
        } else {
            selected_count = 4;
            selected_index[0] = 0;
            selected_index[1] = 1;
            selected_index[2] = 2;
            selected_index[3] = 3;
        }
    }

    for (ac_int<3, false> i = 0; i < selected_count; ++i) {
        const ac_int<2, false> index = selected_index[i];
        grad += subjective[index].grad_ctu_map;
        avg_pel += subjective[index].avg_pixel_ctu_map;
        motion += motion_mag[index];
        text_count += subjective[index].text_ctu_map;
        hog_count += subjective[index].hog_ctu_map;
        light_noise_count += subjective[index].light_noise_map;
    }
    if (selected_count == 2) {
        grad = (grad + 1) >> 1;
        avg_pel = (avg_pel + 1) >> 1;
        motion = (motion + 1) >> 1;
    } else if (selected_count == 4) {
        grad = (grad + 2) >> 2;
        avg_pel = (avg_pel + 2) >> 2;
        motion = (motion + 2) >> 2;
    }

    const ac_int<2, false> map_threshold =
        selected_count == 4 ? ac_int<2, false>(2)
                            : ac_int<2, false>(1);
    const ac_int<1, false> text_ctu_map =
        text_count >= map_threshold;
    const ac_int<1, false> hog_ctu_map =
        hog_count >= map_threshold;
    const ac_int<1, false> light_noise_map =
        light_noise_count >= map_threshold;

    ac_int<32, true> large_bias;
    ac_int<32, true> mid_bias;
    ac_int<32, true> small_bias;
    if (large_qg) {
        const ac_int<40, true> qp_x13 =
            ac_int<40, true>(cur_qp) * 13;
        large_bias = qp_x13 - 1152;
        mid_bias = qp_x13 - 896;
        small_bias = qp_x13 - 640;
        if (large_bias > 0) {
            large_bias = 0;
        }
        if (mid_bias > 0) {
            mid_bias = 0;
        }
        if (small_bias > 0) {
            small_bias = 0;
        }
    } else {
        large_bias = -652;
        mid_bias = -376;
        small_bias = -128;
    }

    if (reg.subjective_qp_cfg.qpoff_large != 0 ||
        reg.subjective_qp_cfg.qpoff_mid != 0 ||
        reg.subjective_qp_cfg.qpoff_small != 0) {
        const ac_int<5, true> large_raw =
            ac_int<5, false>(reg.subjective_qp_cfg.qpoff_large);
        const ac_int<5, true> mid_raw =
            ac_int<5, false>(reg.subjective_qp_cfg.qpoff_mid);
        const ac_int<5, true> small_raw =
            ac_int<5, false>(reg.subjective_qp_cfg.qpoff_small);
        large_bias = ac_int<32, true>(large_raw) << 8;
        mid_bias = ac_int<32, true>(mid_raw) << 8;
        small_bias = ac_int<32, true>(small_raw) << 8;
    }

    ac_int<8, false> max_mv_mag_thr;
    ac_int<8, false> mid_mv_mag_thr;
    ac_int<8, false> min_mv_mag_thr;
    const ac_int<16, false> picture_width =
        reg.pic_size_pixel.width;
    const ac_int<16, false> picture_height =
        reg.pic_size_pixel.height;
    const ac_int<16, false> min_resolution =
        picture_width < picture_height ? picture_width : picture_height;
    if (min_resolution <= 480 && min_resolution >= 360) {
        max_mv_mag_thr = 45;
        mid_mv_mag_thr = 20;
        min_mv_mag_thr = 10;
    } else if (min_resolution <= 548) {
        max_mv_mag_thr = 35;
        mid_mv_mag_thr = 25;
        min_mv_mag_thr = 10;
    } else if (min_resolution <= 728) {
        max_mv_mag_thr = 85;
        mid_mv_mag_thr = 60;
        min_mv_mag_thr = 35;
    } else if (min_resolution <= 1088) {
        max_mv_mag_thr = 120;
        mid_mv_mag_thr = 90;
        min_mv_mag_thr = 50;
    } else {
        max_mv_mag_thr = 180;
        mid_mv_mag_thr = 135;
        min_mv_mag_thr = 75;
    }

    ac_int<32, true> ctu_qp_offset = 0;
    if (reg.subjective_qp_cfg.motion_en &&
        !is_i_slice &&
        grad > ac_int<9, false>(reg.subjective_agmvgrad.th_low) &&
        grad < ac_int<9, false>(reg.subjective_agmvgrad.th_high) &&
        avg_pel > 28) {
        if (motion >= max_mv_mag_thr) {
            ctu_qp_offset = large_bias;
        } else if (motion >= mid_mv_mag_thr) {
            ctu_qp_offset = mid_bias;
        } else if (motion >= min_mv_mag_thr) {
            ctu_qp_offset = small_bias;
        }
    }

    if (reg.subjective_qp_cfg.text_en &&
        ctu_qp_offset > small_bias &&
        text_ctu_map) {
        ctu_qp_offset = large_bias;
    }
    if (reg.subjective_qp_cfg.hog_en &&
        hog_ctu_map &&
        !(light_noise_map && avg_pel < 75) &&
        ctu_qp_offset > small_bias &&
        (cur_qp * 256 + ctu_qp_offset) < 11776) {
        ctu_qp_offset = large_bias;
    }
    return ctu_qp_offset;
}

inline ac_int<32, true> cturc_new_apply_skin_qp(
    const cturc_new_reg_t& reg,
    ac_int<32, true> qp,
    ac_int<7, false> valid_count,
    ac_int<7, false> inner_skin_count,
    ac_int<7, false> border_skin_count)
{
    if (!reg.skin_qp_cfg.en || valid_count == 0) {
        return qp;
    }

    const ac_int<19, false> inner_threshold_raw =
        (ac_int<18, false>(reg.skin_qp_cfg.cuInnerSkinMbRatioTh) *
             valid_count +
         512) >>
        10;
    const ac_int<19, false> border_threshold_raw =
        (ac_int<18, false>(reg.skin_qp_cfg.cuBorderSkinMbRatioTh) *
             valid_count +
         512) >>
        10;
    const ac_int<7, false> inner_threshold =
        inner_threshold_raw > 1
            ? ac_int<7, false>(inner_threshold_raw)
            : ac_int<7, false>(1);
    const ac_int<7, false> border_threshold =
        border_threshold_raw > 1
            ? ac_int<7, false>(border_threshold_raw)
            : ac_int<7, false>(1);

    ac_int<11, false> ratio = 0;
    if (border_skin_count >= border_threshold) {
        ratio = reg.skin_qp_adjratio.border_adjratio;
    } else if (inner_skin_count >= inner_threshold) {
        ratio = reg.skin_qp_adjratio.inner_adjratio;
    } else {
        return qp;
    }
    const ac_int<48, true> adjusted =
        ac_int<36, true>(qp) * ac_int<12, false>(ratio) + 512;
    return ac_int<32, true>(adjusted >> 10);
}

inline ac_int<32, true> cturc_new_finish_final_qp_vvc(
    const cturc_new_reg_t& reg,
    const cturc_new_ctu_event_t& event,
    ac_int<32, true> average_qpoff_x256,
    ac_int<7, false> cu16_count,
    ac_int<7, false> inner_skin_count,
    ac_int<7, false> border_skin_count,
    ac_int<2, false> qg_size,
    ac_int<3, false> qg_x,
    ac_int<3, false> qg_y,
    const cturc_new_subjective_t subjective[4],
    const ac_int<16, false> motion_mag[4])
{
    const ac_int<32, true> slice_qp =
        ac_int<6, false>(reg.slice_cfg.sliceQP);
    const ac_int<32, true> max_delta_qp =
        ac_int<6, false>(reg.cturc_cfg.MAX_DELTA_QP);
    const ac_int<32, true> frame_qp_minus =
        slice_qp - max_delta_qp;
    const ac_int<32, true> frame_qp_plus =
        slice_qp + max_delta_qp;
    ac_int<32, true> final_qp = slice_qp;
    if (reg.pic_param.cu_qp_delta_enabled_flag) {
        final_qp = 0;
    }

    if (cu16_count != 0) {
        if (reg.cturc_cfg.en) {
            average_qpoff_x256 <<= 2;
        } else {
            average_qpoff_x256 = 0;
        }

        if (reg.cturc_fqp.CuQpOffAdjMode != 0) {
            const ac_int<8, true> lower_raw =
                ac_int<8, false>(reg.cturc_fqp.CuQpOffAdjLowerTh);
            const ac_int<8, true> higher_raw =
                ac_int<8, false>(reg.cturc_fqp.CuQpOffAdjHigherTh);
            const ac_int<32, true> lower_threshold =
                ac_int<32, true>(lower_raw) << 8;
            const ac_int<32, true> higher_threshold =
                ac_int<32, true>(higher_raw) << 8;
            ac_int<32, true> lower_bound = -128;
            if (lower_threshold > 128) {
                lower_bound = -lower_threshold;
            }
            if (average_qpoff_x256 <= lower_bound) {
                ac_int<32, true> ceil_qpoff =
                    cturc_new_div256_trunc(average_qpoff_x256) << 8;
                if (average_qpoff_x256 > 0 &&
                    average_qpoff_x256.slc<8>(0) != 0) {
                    ceil_qpoff += 256;
                }
                const ac_int<32, true> ceil_delta =
                    ceil_qpoff - average_qpoff_x256;
                if (higher_threshold == 0 ||
                    average_qpoff_x256 > -higher_threshold) {
                    average_qpoff_x256 +=
                        ceil_delta >= 128 ? 128 : 256;
                } else {
                    average_qpoff_x256 +=
                        ceil_delta >= 128 ? 256 : 512;
                }
            }
        }

        const ac_int<32, true> fqp =
            ac_int<14, false>(reg.cturc_fqp.FQP);
        const ac_int<32, true> cur_qp =
            (fqp + average_qpoff_x256 + 128) >> 8;
        const ac_int<32, true> subjective_qpoff_x256 =
            cturc_new_get_subjective_qpoff(reg,
                                           event,
                                           cur_qp,
                                           qg_size,
                                           qg_x,
                                           qg_y,
                                           subjective,
                                           motion_mag);
        const ac_int<32, true> rc_qp_pre_fixed8 =
            fqp + average_qpoff_x256 + 128;
        const ac_int<32, true> rc_qp_pre_h266 =
            rc_qp_pre_fixed8 +
            (rc_qp_pre_fixed8 < 0 ? 256 : 0);
        const ac_int<32, true> rc_qp =
            (rc_qp_pre_h266 + subjective_qpoff_x256) >> 8;
        const ac_int<32, true> skin_qp =
            cturc_new_apply_skin_qp(reg,
                                    rc_qp,
                                    cu16_count,
                                    inner_skin_count,
                                    border_skin_count);
        if (reg.pic_param.cu_qp_delta_enabled_flag) {
            final_qp =
                cturc_new_clip3(
                    ac_int<6, false>(reg.cturc_cfg.RC_MIN_QP),
                    ac_int<6, false>(reg.cturc_cfg.RC_MAX_QP),
                    skin_qp);
        }
    }

    return cturc_new_clip3(frame_qp_minus,
                           frame_qp_plus,
                           final_qp);
}

inline cturc_new_param_data_t cturc_new_make_param_from_qp(
    const cturc_new_reg_t& reg,
    const cturc_new_lut_t& lut,
    ac_int<6, false> qp)
{   //TODO：检查代码合理性，可综合性和拍子是否OK
    const ac_int<6, true> chroma_qp_offset_raw =
        ac_int<6, false>(reg.slice_cfg.sliceQP_offset);
    ac_int<7, true> chroma_qp_offset = chroma_qp_offset_raw;
    if (chroma_qp_offset < -12) {
        chroma_qp_offset = -12;
    } else if (chroma_qp_offset > 12) {
        chroma_qp_offset = 12;
    }

    const ac_int<6, false> qp_luma = qp;
    const ac_int<7, true> qp_bd_offset =
        reg.ve_cfg.bitdepth ? ac_int<7, true>(12)
                            : ac_int<7, true>(0);
    const ac_int<8, false> mapped_qp =
        chroma_qp_map_tbl[reg.cturc_cfg.allIntraFlag][qp_luma];
    const ac_int<9, true> qp_c = mapped_qp + chroma_qp_offset;

    ac_int<9, true> qp_c_base = qp_c;
    if (qp_c_base < -qp_bd_offset) {
        qp_c_base = -qp_bd_offset;
    } else if (qp_c_base > 63) {
        qp_c_base = 63;
    }

    ac_int<6, false> qp_c_clipped;
    if (qp_c_base < 0) {
        qp_c_clipped = 0;
    } else {
        qp_c_clipped = qp_c_base;
    }

    ac_int<9, true> qp_c_idx_wide = qp_c_base;
    const ac_int<7, false> rc_min_qp = reg.cturc_cfg.RC_MIN_QP;
    const ac_int<7, false> rc_max_qp = reg.cturc_cfg.RC_MAX_QP;
    if (qp_c_idx_wide < rc_min_qp) {
        qp_c_idx_wide = rc_min_qp;
    } else if (qp_c_idx_wide > rc_max_qp) {
        qp_c_idx_wide = rc_max_qp;
    }
    const ac_int<6, false> qp_c_idx = qp_c_idx_wide;

    ac_int<9, true> chroma_weight_idx_wide =
        16 - (ac_int<9, true>(qp_luma) - qp_c_clipped);
    if (chroma_weight_idx_wide < 0) {
        chroma_weight_idx_wide = 0;
    } else if (chroma_weight_idx_wide > 31) {
        chroma_weight_idx_wide = 31;
    }
    const ac_int<5, false> chroma_weight_idx =
        chroma_weight_idx_wide;

    ac_int<10, true> alf_chroma_weight_idx_wide =
        ac_int<10, true>(qp_luma) - qp_c + 16;
    if (alf_chroma_weight_idx_wide < 0) {
        alf_chroma_weight_idx_wide = 0;
    } else if (alf_chroma_weight_idx_wide > 31) {
        alf_chroma_weight_idx_wide = 31;
    }
    const ac_int<5, false> alf_chroma_weight_idx =
        alf_chroma_weight_idx_wide;

    cturc_new_param_data_t param;
    param.qp = qp_luma;
    param.qp_uv = qp_c_base;
    param.dist_scale = lut.dist_scale[qp_luma].slc<24>(0);
    param.satd_scale = lut.satd_scale[qp_luma].slc<21>(0);
    param.lambda_sqrt_uv = lut.lambda_sqrt[qp_c_idx].slc<15>(0);
    param.lambda_sqrt = lut.lambda_sqrt[qp_luma].slc<16>(0);
    param.lambda_uv = lut.lambda[qp_c_idx].slc<28>(0);
    param.lambda = lut.lambda[qp_luma].slc<28>(0);
    param.chroma_weight =
        lut.chroma_weight[chroma_weight_idx].slc<12>(0);
    param.alf_chroma_weight =
        lut.chroma_weight[alf_chroma_weight_idx].slc<12>(0);
    return param;
}

#endif  // HLSC_CTURC_NEW_FUNC_H_