#pragma once
#include "predictor.hpp"
#include <vector>


class BimodalPredictor : public BranchPredictor { // all the properties and methods of the base class BranchPredictor are inherited by BimodalPredictor
  private: 
    uint32_t pc_bits_;
    uint32_t mask_;
    std::vector<uint8_t> pht_;
  
   uint32_t get_index(uint64_t pc) const{
    return static_cast<uint32_t>((pc>>2) & mask_);
  }

  public:
       explicit BimodalPredictor(uint32_t pc_bits_);
       bool predict(uint64_t pc) override;
       void update(uint64_t pc, bool actual_taken) override;
       std::string name() const override;
};