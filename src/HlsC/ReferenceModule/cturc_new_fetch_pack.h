#ifndef HLSC_CTURC_NEW_FETCH_PACK_H_
#define HLSC_CTURC_NEW_FETCH_PACK_H_

#include "cturc_new_func.h"

class cturc_new_fetch_pack {
private:
    bool have_reg_;
    bool ctu_active_;
    bool qpoff_valid_;
    bool roi_bias_valid_;
    ac_int<7, false> z_idx_;
    ac_int<4, false> qpoff_byte_idx_;
    ac_int<4, false> roi_bias_byte_idx_;
    ac_int<64, false> qpoff_raw_;
    ac_int<64, false> roi_bias_raw_;
    cturc_new_reg_t reg_;
    cturc_new_ctu_event_t event_;

    template <int ByteCount>
    static bool read_dmal_word(
        ac_channel<cturc_new_dmal_8bit_data_t>& data_in,
        ac_int<4, false>& byte_idx,
        ac_int<64, false>& raw)
    {
        cturc_new_dmal_8bit_data_t data;
        if (!data_in.nb_read(data)) {
            return false;
        }
        raw |= ac_int<64, false>(data)
             << (8 * byte_idx.to_uint());
        ++byte_idx;
        if (byte_idx == ByteCount) {
            byte_idx = 0;
            return true;
        }
        return false;
    }

    void reset_ctu_state()
    {
        z_idx_ = 0;
        qpoff_byte_idx_ = 0;
        roi_bias_byte_idx_ = 0;
        qpoff_raw_ = 0;
        roi_bias_raw_ = 0;
        qpoff_valid_ = false;
        roi_bias_valid_ = false;
    }

    void start_dmal_streams(
        ac_channel<cturc_new_dmal_start_t>& cturc_lut_rd_start,
        ac_channel<cturc_new_dmal_start_t>& qpoff_rd_start,
        ac_channel<cturc_new_dmal_start_t>& ttl_rd_start,
        ac_channel<cturc_new_dmal_start_t>& roi_bias_rd_start,
        ac_channel<cturc_new_dmal_start_t>& subjective_rd_start,
        ac_channel<cturc_new_dmal_start_t>& motion_mag_rd_start,
        ac_channel<cturc_new_dmal_start_t>& skin_type_rd_start)
    {
        const cturc_new_dmal_start_t start = 1;
        cturc_lut_rd_start.write(start);
        if (reg_.cturc_cfg.en) {
            qpoff_rd_start.write(start);
        }
        if (reg_.mctfqp_cfg.en) {
            ttl_rd_start.write(start);
        }
        if (reg_.roi_cfg.mode != 0) {
            roi_bias_rd_start.write(start);
        }
        if (reg_.subjective_qp_cfg.motion_en ||
            reg_.subjective_qp_cfg.text_en ||
            reg_.subjective_qp_cfg.hog_en) {
            subjective_rd_start.write(start);
        }
        if (reg_.subjective_qp_cfg.motion_en) {
            motion_mag_rd_start.write(start);
        }
        if (reg_.skin_qp_cfg.en) {
            skin_type_rd_start.write(start);
        }
    }

    void start_ctu(const cturc_new_ctu_event_t& event,
                   ac_channel<cturc_new_ctu_input_t>& ctu_out)
    {
        event_ = event;
        reset_ctu_state();
        ctu_active_ = true;

        cturc_new_ctu_input_t context;
        context.reg = reg_;
        context.event = event_;
        ctu_out.write(context);
    }

    bool emit_one_cu16(
        ac_channel<cturc_new_dmal_8bit_data_t>& qpoff_data,
        ac_channel<cturc_new_dmal_8bit_data_t>& roi_bias_data,
        ac_channel<cturc_new_cu16_input_t>& cu16_out)
    {
        const bool rc_en = reg_.cturc_cfg.en;
        const bool roi_en = reg_.roi_cfg.mode != 0;

        if (!rc_en) {
            qpoff_raw_ = 0;
            qpoff_valid_ = true;
        } else if (!qpoff_valid_ &&
                   read_dmal_word<4>(qpoff_data,
                                     qpoff_byte_idx_,
                                     qpoff_raw_)) {
            qpoff_valid_ = true;
        }

        if (roi_en &&
            !roi_bias_valid_ &&
            read_dmal_word<2>(roi_bias_data,
                              roi_bias_byte_idx_,
                              roi_bias_raw_)) {
            roi_bias_valid_ = true;
        }

        if (!qpoff_valid_ || (roi_en && !roi_bias_valid_)) {
            return false;
        }

        const ac_int<6, false> raster = cturc_new_z_to_raster(z_idx_);
        const ac_int<3, false> x = raster & 0x7;
        const ac_int<3, false> y = raster >> 3;
        const ac_int<32, false> qpoff_raw = qpoff_raw_.slc<32>(0);

        cturc_new_cu16_input_t packet;
        packet.pos.z_idx = z_idx_;
        packet.pos.raster_idx = raster;
        packet.pos.x = x;
        packet.pos.y = y;
        packet.pos.valid = cturc_new_cu16_valid(reg_,
                                                event_.ctu_x,
                                                event_.ctu_y,
                                                x,
                                                y);
        packet.inv_qscale = qpoff_raw.slc<16>(16);
        packet.roi_flag = qpoff_raw.slc<1>(15);
        const ac_int<15, true> base_qpoff =
            qpoff_raw.slc<15>(0);
        packet.base_qpoff_x256 = base_qpoff;
        const ac_int<16, true> roi_bias =
            roi_bias_raw_.slc<16>(0);
        packet.roi_bias = roi_en ? roi_bias : ac_int<16, true>(0);
        cu16_out.write(packet);

        qpoff_valid_ = false;
        qpoff_raw_ = 0;
        roi_bias_valid_ = false;
        roi_bias_raw_ = 0;
        ++z_idx_;
        return z_idx_ == CTURC_NEW_CU16_NUM;
    }

public:
    cturc_new_fetch_pack()
        : have_reg_(false),
          ctu_active_(false),
          qpoff_valid_(false),
          roi_bias_valid_(false),
          z_idx_(0),
          qpoff_byte_idx_(0),
          roi_bias_byte_idx_(0),
          qpoff_raw_(0),
          roi_bias_raw_(0)
    {
    }

    bool busy() const
    {
        return ctu_active_;
    }

    void run(ac_channel<cturc_new_reg_t>& reg_in,
             ac_channel<cturc_new_dmal_start_t>& cturc_lut_rd_start,
             ac_channel<cturc_new_dmal_start_t>& qpoff_rd_start,
             ac_channel<cturc_new_dmal_start_t>& ttl_rd_start,
             ac_channel<cturc_new_dmal_start_t>& roi_bias_rd_start,
             ac_channel<cturc_new_dmal_start_t>& subjective_rd_start,
             ac_channel<cturc_new_dmal_start_t>& motion_mag_rd_start,
             ac_channel<cturc_new_dmal_start_t>& skin_type_rd_start,
             ac_channel<cturc_new_ctu_event_t>& ctu_event_in,
             ac_channel<cturc_new_dmal_8bit_data_t>& qpoff_data,
             ac_channel<cturc_new_dmal_8bit_data_t>& roi_bias_data,
             ac_channel<cturc_new_ctu_input_t>& ctu_out,
             ac_channel<cturc_new_cu16_input_t>& cu16_out)
    {
        cturc_new_reg_t reg;
        if (reg_in.nb_read(reg)) {
            reg_ = reg;
            have_reg_ = true;
            start_dmal_streams(cturc_lut_rd_start,
                               qpoff_rd_start,
                               ttl_rd_start,
                               roi_bias_rd_start,
                               subjective_rd_start,
                               motion_mag_rd_start,
                               skin_type_rd_start);
        }

        if (!ctu_active_ && have_reg_) {
#ifndef __SYNTHESIS__
            if (ctu_event_in.available(1))
#endif
            {
                const cturc_new_ctu_event_t event = ctu_event_in.read();
                start_ctu(event, ctu_out);
            }
        }

        if (ctu_active_ &&
            emit_one_cu16(qpoff_data, roi_bias_data, cu16_out)) {
            ctu_active_ = false;
        }
    }
};

#endif  // HLSC_CTURC_NEW_FETCH_PACK_H_