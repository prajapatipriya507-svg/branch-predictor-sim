#pragma once
#include <cstdint>
#include <string>

struct PredictorStats{
    uint64_t totalbranches=0;
    uint64_t mispredictions=0;

    public:
     double accuracy() const{
        if(totalbranches==0) return 0;
        return 100.0 * (1.0 - (double)mispredictions/totalbranches);
     }
     
     double mpki(uint64_t totalinstructions) const{
        if(totalinstructions==0) return 0;
        return 1000.0 * (double)mispredictions/totalinstructions;
     }
};

class BranchPredictor{
  public:
    virtual ~BranchPredictor() = default; // Destructor to allow for proper cleanup of derived classes
    virtual bool predict(uint64_t pc) = 0;
    virtual void update(uint64_t pc, bool actualtaken) = 0;
    virtual std::string name() const = 0;

   PredictorStats stats;
   PredictorStats getStats() const {
     return stats;
   }
        
};