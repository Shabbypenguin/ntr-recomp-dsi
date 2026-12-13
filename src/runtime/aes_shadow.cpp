#include "aes_shadow.hpp"

#include <cinttypes>
#include <cstdio>

#include "runtime_internal.hpp"
#include "DSi_AES.h"

namespace ntr {

namespace {

constexpr uint64_t kFnvOffset = 14695981039346656037ull;
constexpr uint64_t kFnvPrime = 1099511628211ull;

void fnv_word(uint64_t& h, uint32_t w) noexcept {
    h ^= uint8_t(w & 0xFFu);
    h *= kFnvPrime;
    h ^= uint8_t((w >> 8) & 0xFFu);
    h *= kFnvPrime;
    h ^= uint8_t((w >> 16) & 0xFFu);
    h *= kFnvPrime;
    h ^= uint8_t((w >> 24) & 0xFFu);
    h *= kFnvPrime;
}

}  // namespace

AesShadow::AesShadow(const uint64_t* frame_counter) : frame_(frame_counter) {}

AesShadow::~AesShadow() {
    if (melonDS::NtrAes.ctx == this) melonDS::NtrAes = {};
}

void AesShadow::reset_slots(const uint8_t key_normal[4][16], const uint8_t key_x[4][16],
                            const uint8_t key_y[4][16], const uint8_t cur_key[16]) {
    model_.reset_slots(key_normal, key_x, key_y, cur_key);
    op_open_ = false;
    melonds_in_bytes_ = 0;
    melonds_out_bytes_ = 0;
    melonds_out_hash_ = kFnvOffset;
    melonds_fifo_reads_ = 0;
}

void AesShadow::write_iv(uint32_t offset, uint32_t val, uint32_t mask) { model_.write_iv(offset, val, mask); }
void AesShadow::write_blkcnt(uint32_t val) { model_.write_blkcnt(val); }
void AesShadow::write_key_normal(uint32_t slot, uint32_t offset, uint32_t val, uint32_t mask) {
    model_.write_key_normal(slot, offset, val, mask);
}
void AesShadow::write_key_x(uint32_t slot, uint32_t offset, uint32_t val, uint32_t mask) {
    model_.write_key_x(slot, offset, val, mask);
}
void AesShadow::write_key_y(uint32_t slot, uint32_t offset, uint32_t val, uint32_t mask) {
    model_.write_key_y(slot, offset, val, mask);
}

void AesShadow::write_cnt(uint32_t val) {
    const bool started = model_.write_cnt(val);
    if (started) {
        op_open_ = true;
        op_mode_ = (val >> 28) & 0x3u;
        op_key_slot_ = model_.key_slot();
        melonds_in_bytes_ = 0;
        melonds_out_bytes_ = 0;
        melonds_out_hash_ = kFnvOffset;
        melonds_fifo_reads_ = 0;
    }
}

void AesShadow::write_input_fifo(uint32_t val) {
    if (op_open_) melonds_in_bytes_ += 4;
    model_.write_input_fifo(val);
}

void AesShadow::melonds_ctr_out_block(const uint32_t words[4]) {
    if (!op_open_) return;
    for (int i = 0; i < 4; ++i) {
        fnv_word(melonds_out_hash_, words[i]);
        melonds_out_bytes_ += 4;
    }
}

void AesShadow::read_output_fifo(uint32_t /*val*/) {
    if (op_open_) ++melonds_fifo_reads_;
}

void AesShadow::op_done(uint32_t mode, uint32_t rem_blocks, uint32_t rem_extra) {
    if (!op_open_) return;
    op_open_ = false;
    const uint64_t idx = op_index_++;
    const uint64_t frame = frame_ ? *frame_ : 0;

    if (mode < 2) {
        ++ccm_skipped_;
        return;
    }

    ++ops_compared_;
    ++ctr_ops_;

    const uint32_t s_mode = model_.mode();
    const uint32_t s_slot = model_.key_slot();
    const uint64_t s_in = model_.op_in_bytes();
    const uint64_t s_out = model_.op_out_bytes();
    const uint64_t s_hash = model_.op_out_hash();

    if ((s_in % 16) != 0 || (s_out % 16) != 0) ++tail_ops_;

    const bool mismatch = (s_mode != mode) || (s_slot != op_key_slot_) || (s_in != melonds_in_bytes_) ||
                          (s_out != melonds_out_bytes_) || (s_hash != melonds_out_hash_) ||
                          (rem_blocks != 0) || (rem_extra != 0);
    if (mismatch) {
        ++mismatches_;
        std::fprintf(stderr,
                     "AES shadow MISMATCH frame=%" PRIu64 " op=%" PRIu64
                     " mode=%u/%u slot=%u/%u in_bytes=%" PRIu64 "/%" PRIu64
                     " out_bytes=%" PRIu64 "/%" PRIu64
                     " shadow_hash=%016" PRIx64 " melonds_hash=%016" PRIx64 "\n",
                     frame, idx, s_mode, mode, s_slot, op_key_slot_, s_in, melonds_in_bytes_,
                     s_out, melonds_out_bytes_, s_hash, melonds_out_hash_);
        fatal("AES shadow mismatch at frame %" PRIu64 " op %" PRIu64
              " mode=%u/%u in=%" PRIu64 "/%" PRIu64 " out=%" PRIu64 "/%" PRIu64
              " shadow_hash=%016" PRIx64 " melonds_hash=%016" PRIx64,
              frame, idx, s_mode, mode, s_in, melonds_in_bytes_, s_out, melonds_out_bytes_,
              s_hash, melonds_out_hash_);
    }

    total_in_bytes_ += s_in;
    total_out_bytes_ += s_out;
}

int AesShadow::finish_compare() const {
    if (ops_compared_ == 0) {
        std::fprintf(stderr, "AES shadow finish_compare: FAIL (zero comparisons)\n");
        return 1;
    }
    if (mismatches_ != 0) {
        std::fprintf(stderr,
                     "AES shadow finish_compare: FAIL (mismatches=%" PRIu64 " ops=%" PRIu64 ")\n",
                     mismatches_, ops_compared_);
        return 1;
    }
    std::fprintf(stderr,
                 "AES shadow finish_compare: PASS: ops=%" PRIu64 " ctr_ops=%" PRIu64
                 " ccm_skipped=%" PRIu64 " tail_ops=%" PRIu64
                 " in_bytes=%" PRIu64 " out_bytes=%" PRIu64 " mismatches=0\n",
                 ops_compared_, ctr_ops_, ccm_skipped_, tail_ops_, total_in_bytes_, total_out_bytes_);
    return 0;
}

}  // namespace ntr
