#pragma once
#include "predictor.hpp"
#include <vector>

class GsharePredictor : public BranchPredictor {
    private:
        uint32_t pc_bits_;
        uint32_t ghr_bits_;
        uint32_t pht_mask_;
        uint32_t ghr_mask_;
        uint32_t ghr_;
        std::vector<uint8_t> pht_;

        uint32_t get_index(uint64_t pc) const {
            uint32_t pc_part = static_cast<uint32_t>(pc>>2) & pht_mask_;
            uint32_t ghr_part = ghr_ & pht_mask_;
             return (pc_part ^ ghr_part) & pht_mask_;
        }

    public:
    GsharePredictor(uint32_t pc_bits, uint32_t ghr_bits);

    bool predict(uint64_t pc) override;
    void update(uint64_t pc, bool actualtaken) override;
    std::string name() const override;
};
