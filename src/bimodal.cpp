#include "bimodal.hpp"
#include <algorithm>

BimodalPredictor:: BimodalPredictor(uint32_t pc_bits)
    : pc_bits_(pc_bits),
      mask_((1u << pc_bits_) - 1),
      pht_(1u << pc_bits_, 0) {}

 bool BimodalPredictor:: predict(uint64_t pc){
    uint32_t idx = get_index(pc);
    return pht_[idx] >= 2;
 }

 void BimodalPredictor::update(uint64_t pc, bool actualtaken){
    bool pred = predict(pc);

    stats.totalbranches++;
    if(pred != actualtaken){
        stats.mispredictions++;
    }

    uint32_t idx = get_index(pc);
    if(actualtaken){
        pht_[idx] = std::min<uint8_t>(pht_[idx] + 1, 3);
    }else{
        pht_[idx] = (pht_[idx]>0) ? (pht_[idx] - 1) : 0;
    }
 }
 std::string BimodalPredictor::name() const {
    return "Bimodal (m=" + std::to_string(pc_bits_) + ")";
}