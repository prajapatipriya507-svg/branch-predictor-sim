#include "tournament.hpp"
#include <algorithm>

TournamentPredictor::TournamentPredictor(uint32_t pc_bits, uint32_t ghr_bits, uint32_t chooser_bits)
    : bimodal_(pc_bits),
      gshare_(pc_bits, ghr_bits),
      chooser_bits_(chooser_bits),
      chooser_mask_((1U << chooser_bits) - 1),
      chooser_(1U << chooser_bits, 2) {}

bool TournamentPredictor::predict(uint64_t pc) {
    uint32_t idx = get_chooser_index(pc);
    bool use_gshare = (chooser_[idx] >= 2);
    return use_gshare ? gshare_.predict(pc) : bimodal_.predict(pc);
}

void TournamentPredictor::update(uint64_t pc, bool actualtaken) {
    bool b_pred = bimodal_.predict(pc);
    bool g_pred = gshare_.predict(pc);
    bool final_pred = predict(pc);

    stats.totalbranches++;
    if (final_pred != actualtaken) {
        stats.mispredictions++;
    }

    uint32_t idx = get_chooser_index(pc);
    if (g_pred != b_pred) {
        if (g_pred == actualtaken) {
            chooser_[idx] = std::min<uint8_t>(chooser_[idx] + 1, 3);
        } else {
            chooser_[idx] = (chooser_[idx] > 0) ? (chooser_[idx] - 1) : 0;
        }
    }

    bimodal_.update(pc, actualtaken);
    gshare_.update(pc, actualtaken);
}

std::string TournamentPredictor::name() const {
    return "Tournament (m=" + std::to_string(chooser_bits_) + ")";
}