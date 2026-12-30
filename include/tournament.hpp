#pragma once
#include "predictor.hpp"
#include "bimodal.hpp"
#include "gshare.hpp"
#include <vector>

class TournamentPredictor : public BranchPredictor {
private:
    BimodalPredictor bimodal_;
    GsharePredictor gshare_;
    uint32_t chooser_bits_;
    uint32_t chooser_mask_;
    std::vector<uint8_t> chooser_;

    uint32_t get_chooser_index(uint64_t pc) const {
        return static_cast<uint32_t>((pc >> 2) & chooser_mask_);
    }

public:
    TournamentPredictor(uint32_t pc_bits, uint32_t ghr_bits, uint32_t chooser_bits);

    bool predict(uint64_t pc) override;
    void update(uint64_t pc, bool actualtaken) override;
    std::string name() const override;
};