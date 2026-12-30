#include "gshare.hpp"
#include <algorithm> 

GsharePredictor::GsharePredictor(uint32_t pc_bits, uint32_t ghr_bits)
    : pc_bits_(pc_bits),
      ghr_bits_(ghr_bits),
      pht_mask_((1U << pc_bits) - 1),
      ghr_mask_((1U << ghr_bits) - 1),
      ghr_(0),
      pht_(1U << pc_bits, 2) {}

  bool GsharePredictor::predict(uint64_t pc) {
    uint32_t idx = get_index(pc);
    return pht_[idx] >= 2;
  }

  void GsharePredictor::update(uint64_t pc, bool actualtaken){
   bool pred = predict(pc);

   stats.totalbranches++;
    if (pred != actualtaken) {
        stats.mispredictions++;
    }

    uint32_t idx = get_index(pc);
    if (actualtaken) {
        pht_[idx] = std::min<uint8_t>(pht_[idx] + 1, 3);
    } else {
        pht_[idx] = (pht_[idx] > 0) ? (pht_[idx] - 1) : 0;
    }
    
    ghr_ = ((ghr_ << 1) | (actualtaken ? 1U : 0U)) & ghr_mask_;
   }
    
    std::string GsharePredictor::name() const {
    return "Gshare (m=" + std::to_string(pc_bits_) + ", n=" + std::to_string(ghr_bits_) + ")";
  }
