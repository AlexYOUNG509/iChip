#ifndef HLSC_CTURC_NEW_COMPUTE_H_
#define HLSC_CTURC_NEW_COMPUTE_H_

#include <ac_math/ac_div.h>

#include "cturc_new_func.h"

class cturc_new_compute {
private:
    static const int PENDING_DEPTH = 32;

    enum compute_state_t {
        COMPUTE_IDLE = 0,
        COMPUTE_MCTF_PREFIX = 1,
        COMPUTE_MCTF_TTL = 2,
        COMPUTE_QP_STREAM = 3,
        COMPUTE_QP_DRAIN = 4
    };

    struct pending_result_t {
        ac_int<2, false> qg_size;
        ac_int<3, false> x;
        ac_int<3, false> y;
        ac_int<32, true> sum;
        ac_int<7, false> count;
        ac_int<7, false> inner_skin_count;
        ac_int<7, false> border_skin_count;
        ac_int<1, false> last;
    };

    ac_int<3, false> state_;
    cturc_new_reg_t reg_;
    cturc_new_ctu_event_t event_;

    ac_int<64, false> avg_weight_raw_;
    ac_int<64, false> avg_weight_;
    ac_int<1, false> avg_weight_valid_;
    ac_int<7, false> ttl_prefix_byte_idx_;
    ac_int<4, false> ttl_byte_idx_;
    ac_int<7, false> ttl_word_idx_;
    ac_int<64, false> ttl_raw_;
    ac_int<16, true> mctf_dqp_[CTURC_NEW_CU16_NUM];

    ac_int<3, false> subjective_count_;
    ac_int<3, false> motion_count_;
    ac_int<4, false> subjective_byte_idx_;
    ac_int<4, false> motion_byte_idx_;
    ac_int<64, false> subjective_raw_;
    ac_int<64, false> motion_raw_;
    cturc_new_subjective_t subjective_[4];
    ac_int<16, false> motion_mag_[4];

    ac_int<8, false> skin_byte_;
    ac_int<4, false> skin_byte_index_;
    ac_int<5, false> skin_next_byte_index_;
    ac_int<1, false> skin_byte_valid_;

    cturc_new_cu16_input_t cu16_;
    ac_int<1, false> cu16_valid_;
    ac_int<7, false> remaining_;
    ac_int<1, false> input_done_;

    ac_int<32, true> sum32_;
    ac_int<32, true> sum64_;
    ac_int<32, true> sum128_;
    ac_int<7, false> count32_;
    ac_int<7, false> count64_;
    ac_int<7, false> count128_;
    ac_int<7, false> inner32_;
    ac_int<7, false> inner64_;
    ac_int<7, false> inner128_;
    ac_int<7, false> border32_;
    ac_int<7, false> border64_;
    ac_int<7, false> border128_;

    pending_result_t pending_[PENDING_DEPTH];
    ac_int<5, false> pending_head_;
    ac_int<5, false> pending_tail_;
    ac_int<6, false> pending_count_;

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

    static cturc_new_subjective_t decode_subjective(
        ac_int<64, false> raw)
    {
        cturc_new_subjective_t out;
        out.text_ctu_map = raw.slc<1>(38);
        out.num_text_blks = raw.slc<5>(33);
        out.grad_ctu_map = ac_int<9, true>(raw.slc<9>(24));
        out.avg_pixel_ctu_map = raw.slc<8>(16);
        out.light_noise_map = raw.slc<1>(15);
        out.hog_ctu_map = raw.slc<1>(14);
        out.hog_blk_cnt_plus1 = raw.slc<7>(7);
        out.hog_blk_cnt = raw.slc<7>(0);
        return out;
    }

    void clear_ctu_context()
    {
        ttl_byte_idx_ = 0;
        ttl_word_idx_ = 0;
        ttl_raw_ = 0;

        subjective_count_ = 0;
        motion_count_ = 0;
        subjective_byte_idx_ = 0;
        motion_byte_idx_ = 0;
        subjective_raw_ = 0;
        motion_raw_ = 0;
        subjective_[0] = cturc_new_subjective_t();
        subjective_[1] = cturc_new_subjective_t();
        subjective_[2] = cturc_new_subjective_t();
        subjective_[3] = cturc_new_subjective_t();
        motion_mag_[0] = 0;
        motion_mag_[1] = 0;
        motion_mag_[2] = 0;
        motion_mag_[3] = 0;

        skin_byte_ = 0;
        skin_byte_index_ = 0;
        skin_next_byte_index_ = 0;
        skin_byte_valid_ = false;

        cu16_valid_ = false;
        remaining_ = CTURC_NEW_CU16_NUM;
        input_done_ = false;

        sum32_ = 0;
        sum64_ = 0;
        sum128_ = 0;
        count32_ = 0;
        count64_ = 0;
        count128_ = 0;
        inner32_ = 0;
        inner64_ = 0;
        inner128_ = 0;
        border32_ = 0;
        border64_ = 0;
        border128_ = 0;

        pending_head_ = 0;
        pending_tail_ = 0;
        pending_count_ = 0;
    }

    ac_int<1, false> pending_empty() const
    {
        return pending_count_ == 0;
    }

    void push_pending(const pending_result_t& result)
    {
        pending_[pending_tail_] = result;
        ++pending_tail_;
        ++pending_count_;
    }

    pending_result_t pop_pending()
    {
        const pending_result_t result = pending_[pending_head_];
        ++pending_head_;
        --pending_count_;
        return result;
    }

    void enqueue_result(ac_int<2, false> qg_size,
                        ac_int<3, false> x,
                        ac_int<3, false> y,
                        ac_int<32, true> sum,
                        ac_int<7, false> count,
                        ac_int<7, false> inner_skin_count,
                        ac_int<7, false> border_skin_count,
                        ac_int<1, false> last)
    {
        pending_result_t result;
        result.qg_size = qg_size;
        result.x = x;
        result.y = y;
        result.sum = sum;
        result.count = count;
        result.inner_skin_count = inner_skin_count;
        result.border_skin_count = border_skin_count;
        result.last = last;
        push_pending(result);
    }

    bool receive_ttl_prefix(
        ac_channel<cturc_new_dmal_8bit_data_t>& ttl_data)
    {
        cturc_new_dmal_8bit_data_t data;
        if (!ttl_data.nb_read(data)) {
            return false;
        }
        if (ttl_prefix_byte_idx_ < 8) {
            avg_weight_raw_ |= ac_int<64, false>(data)
                             << (8 * ttl_prefix_byte_idx_.to_uint());
        }
        ++ttl_prefix_byte_idx_;
        return ttl_prefix_byte_idx_ == 64;
    }

    void calculate_avg_weight()
    {
        const ac_int<20, false> sample_count =
            reg_.mctfqp_n_cu16.data;
        if (sample_count == 0) {
            avg_weight_ = 0;
        } else {
            ac_int<64, false> quotient;
            ac_math::ac_div(avg_weight_raw_,
                            ac_int<64, false>(sample_count),
                            quotient);
            avg_weight_ = quotient;
        }
        avg_weight_valid_ = true;
    }

    static ac_int<6, false> ttl_word_to_z(ac_int<6, false> index)
    {
        ac_int<3, false> x;
        ac_int<3, false> y;
        x[0] = index[0];
        x[1] = index[1];
        x[2] = index[5];
        y[0] = index[2];
        y[1] = index[3];
        y[2] = index[4];
        return cturc_new_raster_to_z(x, y);
    }

    ac_int<16, true> calculate_mctf_dqp(
        ac_int<32, true> strength) const
    {
        if (avg_weight_ == 0) {
            return 0;
        }

        ac_int<65, true> numerator = strength;
        numerator <<= 8;
        const ac_int<65, true> denominator = avg_weight_;
        ac_int<65, true> quotient;
        ac_math::ac_div(numerator, denominator, quotient);
        return cturc_new_get_mctf_dqp_from_fil_prop(
            reg_, ac_int<32, true>(quotient));
    }

    bool receive_one_ttl(
        ac_channel<cturc_new_dmal_8bit_data_t>& ttl_data)
    {
        ac_int<4, false> byte_idx = ttl_byte_idx_;
        if (!read_dmal_word<4>(ttl_data, byte_idx, ttl_raw_)) {
            ttl_byte_idx_ = byte_idx;
            return false;
        }
        ttl_byte_idx_ = byte_idx;

        const ac_int<32, true> strength =
            ac_int<32, true>(ttl_raw_.slc<32>(0));
        const ac_int<6, false> z =
            ttl_word_to_z(ttl_word_idx_.slc<6>(0));
        mctf_dqp_[z] = calculate_mctf_dqp(strength);
        ttl_raw_ = 0;
        ++ttl_word_idx_;
        return ttl_word_idx_ == CTURC_NEW_CU16_NUM;
    }

    void receive_subjective(
        ac_channel<cturc_new_dmal_8bit_data_t>& subjective_data)
    {
        if (subjective_count_ == 4) {
            return;
        }
        if (read_dmal_word<5>(subjective_data,
                              subjective_byte_idx_,
                              subjective_raw_)) {
            subjective_[subjective_count_] =
                decode_subjective(subjective_raw_);
            subjective_raw_ = 0;
            ++subjective_count_;
        }
    }

    void receive_motion(
        ac_channel<cturc_new_dmal_8bit_data_t>& motion_mag_data)
    {
        if (motion_count_ == 4) {
            return;
        }
        if (read_dmal_word<2>(motion_mag_data,
                              motion_byte_idx_,
                              motion_raw_)) {
            motion_mag_[motion_count_] = motion_raw_.slc<16>(0);
            motion_raw_ = 0;
            ++motion_count_;
        }
    }

    void receive_skin(
        ac_channel<cturc_new_dmal_8bit_data_t>& skin_type_data)
    {
        if (skin_byte_valid_ || skin_next_byte_index_ == 16) {
            return;
        }
        cturc_new_dmal_8bit_data_t data;
        if (skin_type_data.nb_read(data)) {
            skin_byte_ = data;
            skin_byte_index_ = skin_next_byte_index_;
            ++skin_next_byte_index_;
            skin_byte_valid_ = true;
        }
    }

    void receive_aux(
        ac_channel<cturc_new_dmal_8bit_data_t>& subjective_data,
        ac_channel<cturc_new_dmal_8bit_data_t>& motion_mag_data,
        ac_channel<cturc_new_dmal_8bit_data_t>& skin_type_data)
    {
        if (reg_.subjective_qp_cfg.motion_en ||
            reg_.subjective_qp_cfg.text_en ||
            reg_.subjective_qp_cfg.hog_en) {
            receive_subjective(subjective_data);
        }
        if (reg_.subjective_qp_cfg.motion_en) {
            receive_motion(motion_mag_data);
        }
        if (reg_.skin_qp_cfg.en) {
            receive_skin(skin_type_data);
        }
    }

    bool cu16_aux_ready(const cturc_new_cu16_input_t& in) const
    {
        const ac_int<2, false> cu64_index =
            cturc_new_cu64_index_for_cu16(in.pos.x, in.pos.y);
        const ac_int<4, false> skin_index = in.pos.z_idx >> 2;
        const ac_int<1, false> subjective_enabled =
            reg_.subjective_qp_cfg.motion_en ||
            reg_.subjective_qp_cfg.text_en ||
            reg_.subjective_qp_cfg.hog_en;

        return (!subjective_enabled ||
                subjective_count_ > cu64_index) &&
               (!reg_.subjective_qp_cfg.motion_en ||
                motion_count_ > cu64_index) &&
               (!reg_.skin_qp_cfg.en ||
                (skin_byte_valid_ && skin_byte_index_ == skin_index));
    }

    ac_int<2, false> current_skin_type(
        const cturc_new_cu16_input_t& in) const
    {
        if (!reg_.skin_qp_cfg.en) {
            return 0;
        }
        const ac_int<2, false> slot = in.pos.z_idx & 0x3;
        return (skin_byte_ >> (2 * slot.to_uint())) & 0x3;
    }

    void process_cu16(const cturc_new_cu16_input_t& in)
    {
        const ac_int<1, false> avg_cu_qp_mode =
            reg_.cturc_cfg.AvgCuQpMode == 1;
        const ac_int<32, true> roi_qpoff =
            cturc_new_get_roi_qpoff(reg_,
                                    in.roi_flag,
                                    in.roi_bias);
        const ac_int<16, true> mctf_dqp =
            reg_.mctfqp_cfg.en
                ? mctf_dqp_[in.pos.z_idx]
                : ac_int<16, true>(0);
        ac_int<32, true> qpoff =
            ac_int<32, true>(in.base_qpoff_x256) +
            ac_int<32, true>(mctf_dqp) +
            roi_qpoff;
        if (avg_cu_qp_mode) {
            if (qpoff < -3840) {
                qpoff = -3840;
            }
            qpoff = cturc_new_div32_trunc(qpoff);
            qpoff = cturc_new_qp2qscale_266(qpoff);
        }

        const ac_int<6, false> z = in.pos.z_idx;
        const ac_int<3, false> x = in.pos.x;
        const ac_int<3, false> y = in.pos.y;
        const ac_int<1, false> valid = in.pos.valid;
        const ac_int<2, false> skin_type = current_skin_type(in);
        const ac_int<1, false> inner_skin =
            valid && skin_type == 1;
        const ac_int<1, false> border_skin =
            valid && skin_type == 2;

        if ((z & 0x3) == 0) {
            sum32_ = 0;
            count32_ = 0;
            inner32_ = 0;
            border32_ = 0;
        }
        if ((z & 0xf) == 0) {
            sum64_ = 0;
            count64_ = 0;
            inner64_ = 0;
            border64_ = 0;
        }

        if (valid) {
            sum32_ += qpoff;
            sum64_ += qpoff;
            sum128_ += qpoff;
            ++count32_;
            ++count64_;
            ++count128_;
            inner32_ += inner_skin;
            inner64_ += inner_skin;
            inner128_ += inner_skin;
            border32_ += border_skin;
            border64_ += border_skin;
            border128_ += border_skin;
        }

        enqueue_result(0,
                       x,
                       y,
                       valid ? qpoff : ac_int<32, true>(0),
                       valid ? ac_int<7, false>(1)
                             : ac_int<7, false>(0),
                       inner_skin,
                       border_skin,
                       false);

        if ((z & 0x3) == 0x3) {
            enqueue_result(1,
                           x >> 1,
                           y >> 1,
                           sum32_,
                           count32_,
                           inner32_,
                           border32_,
                           false);
        }
        if ((z & 0xf) == 0xf) {
            enqueue_result(2,
                           x >> 2,
                           y >> 2,
                           sum64_,
                           count64_,
                           inner64_,
                           border64_,
                           false);
        }

        const ac_int<1, false> last_cu16 = remaining_ == 1;
        --remaining_;
        if (last_cu16) {
            enqueue_result(3,
                           0,
                           0,
                           sum128_,
                           count128_,
                           inner128_,
                           border128_,
                           true);
            input_done_ = true;
        }

        if (reg_.skin_qp_cfg.en && (z & 0x3) == 0x3) {
            skin_byte_valid_ = false;
        }
    }

    ac_int<32, true> calculate_average(
        const pending_result_t& result) const
    {
        if (result.count == 0 || !reg_.cturc_cfg.en) {
            return 0;
        }

        if (reg_.cturc_cfg.AvgCuQpMode == 1) {
            const ac_int<64, false> numerator =
                ac_int<64, false>(result.sum) +
                (result.count >> 1);
            ac_int<64, false> quotient;
            ac_math::ac_div(numerator,
                            ac_int<64, false>(result.count),
                            quotient);
            return cturc_new_qscale2qp_266(quotient);
        }

        const ac_int<65, true> numerator = result.sum;
        const ac_int<65, true> denominator = result.count;
        ac_int<65, true> quotient;
        ac_math::ac_div(numerator, denominator, quotient);
        return ac_int<32, true>(quotient);
    }

    void write_current_result(
        const pending_result_t& result,
        ac_int<32, true> average,
        ac_channel<cturc_new_qp_result_t>& qp_result_out)
    {
        const ac_int<32, true> final_qp =
            cturc_new_finish_final_qp_vvc(
                reg_,
                event_,
                average,
                result.count,
                result.inner_skin_count,
                result.border_skin_count,
                result.qg_size,
                result.x,
                result.y,
                subjective_,
                motion_mag_);
        cturc_new_qp_result_t out;
        out.qg_size = result.qg_size;
        out.x = result.x;
        out.y = result.y;
        out.qp = cturc_new_clip_qp6(final_qp);
        out.last = result.last;
        qp_result_out.write(out);
    }

    void finish_one_pending(
        ac_channel<cturc_new_qp_result_t>& qp_result_out)
    {
        if (pending_empty()) {
            return;
        }
        const pending_result_t result = pop_pending();
        write_current_result(result,
                             calculate_average(result),
                             qp_result_out);
    }

    void receive_and_process_cu16(
        ac_channel<cturc_new_cu16_input_t>& cu16_in)
    {
        if (!cu16_valid_) {
            cturc_new_cu16_input_t packet;
            if (cu16_in.nb_read(packet)) {
                cu16_ = packet;
                cu16_valid_ = true;
            }
        }

        if (cu16_valid_ &&
            pending_count_ <= PENDING_DEPTH - 4 &&
            cu16_aux_ready(cu16_)) {
            process_cu16(cu16_);
            cu16_valid_ = false;
        }
    }

public:
    cturc_new_compute()
        : state_(COMPUTE_IDLE),
          avg_weight_raw_(0),
          avg_weight_(0),
          avg_weight_valid_(false),
          ttl_prefix_byte_idx_(0),
          ttl_byte_idx_(0),
          ttl_word_idx_(0),
          ttl_raw_(0),
          subjective_count_(0),
          motion_count_(0),
          subjective_byte_idx_(0),
          motion_byte_idx_(0),
          subjective_raw_(0),
          motion_raw_(0),
          skin_byte_(0),
          skin_byte_index_(0),
          skin_next_byte_index_(0),
          skin_byte_valid_(false),
          cu16_valid_(false),
          remaining_(0),
          input_done_(false),
          pending_head_(0),
          pending_tail_(0),
          pending_count_(0)
    {
        clear_ctu_context();
    }

    ac_int<1, false> busy() const
    {
        return state_ != COMPUTE_IDLE;
    }

    void run(
        ac_channel<cturc_new_ctu_input_t>& ctu_in,
        ac_channel<cturc_new_cu16_input_t>& cu16_in,
        ac_channel<cturc_new_dmal_8bit_data_t>& ttl_data,
        ac_channel<cturc_new_dmal_8bit_data_t>& subjective_data,
        ac_channel<cturc_new_dmal_8bit_data_t>& motion_mag_data,
        ac_channel<cturc_new_dmal_8bit_data_t>& skin_type_data,
        ac_channel<cturc_new_ctu_input_t>& ctu_out,
        ac_channel<cturc_new_qp_result_t>& qp_result_out)
    {
        switch (state_) {
        case COMPUTE_IDLE:
#ifndef __SYNTHESIS__
            if (ctu_in.available(1))
#endif
        {
            const cturc_new_ctu_input_t context = ctu_in.read();
            reg_ = context.reg;
            event_ = context.event;
            clear_ctu_context();
            ctu_out.write(context);

            const ac_int<1, false> first_ctu =
                event_.ctu_x == 0 && event_.ctu_y == 0;
            if (!reg_.mctfqp_cfg.en) {
                state_ = COMPUTE_QP_STREAM;
            } else if (first_ctu) {
                avg_weight_raw_ = 0;
                avg_weight_ = 0;
                avg_weight_valid_ = false;
                ttl_prefix_byte_idx_ = 0;
                state_ = COMPUTE_MCTF_PREFIX;
            } else {
                state_ = COMPUTE_MCTF_TTL;
            }
            break;
        }

        case COMPUTE_MCTF_PREFIX:
            if (receive_ttl_prefix(ttl_data)) {
                calculate_avg_weight();
                state_ = COMPUTE_MCTF_TTL;
            }
            break;

        case COMPUTE_MCTF_TTL:
            if (receive_one_ttl(ttl_data)) {
                state_ = COMPUTE_QP_STREAM;
            }
            break;

        case COMPUTE_QP_STREAM:
            receive_aux(subjective_data,
                        motion_mag_data,
                        skin_type_data);
            finish_one_pending(qp_result_out);
            receive_and_process_cu16(cu16_in);
            if (input_done_) {
                state_ = COMPUTE_QP_DRAIN;
            }
            break;

        case COMPUTE_QP_DRAIN:
            finish_one_pending(qp_result_out);
            if (pending_empty()) {
                state_ = COMPUTE_IDLE;
            }
            break;

        default:
            state_ = COMPUTE_IDLE;
            break;
        }
    }
};

#endif  // HLSC_CTURC_NEW_COMPUTE_H_