#include <iostream>
#include <fstream>
#include <memory>
#include <vector>
#include <iomanip>
#include "predictor.hpp"
#include "bimodal.hpp"
#include "gshare.hpp"
#include "tournament.hpp"


 int main(int argc, char* argv[]){
    // we check if the user has provided a trace file as a command line argument
    if(argc<2){
        std:: cerr << "Usage:" << argv[0] << " <tracefile>" << std:: endl;
        return 1; 
    }
  
  std:: ifstream trace_file(argv[1]); // here we open the trace file for reading
  if(!trace_file.is_open()){
    std::cerr << "Error: could not open trace file " << argv[1] << std::endl;
    return 1;
  }

  uint32_t m = (argc >= 3) ? static_cast<uint32_t>(std::stoul(argv[2])) : 12;
  std::vector<std::unique_ptr<BranchPredictor>> predictors; // now we create a vector of unique pointers to BranchPredictor objects
  // we add instances of the different predictors to the vector
  predictors.push_back(std::make_unique<BimodalPredictor>(m));
  predictors.push_back(std::make_unique<GsharePredictor>(m,m));
  predictors.push_back(std::make_unique<TournamentPredictor>(m,m,m)); 

  uint64_t pc=0;
  char outcome;
  uint64_t total_branches=0;
 
  // we read the trace file line by line, extracting the program counter and the outcome of each branch
  while (trace_file >> std::hex >> pc >> outcome) {
        bool actual_taken = (outcome == 'T' || outcome == 't' || outcome == '1'); // we consider 'T', 't', or '1' as taken branches
        for (auto& bp : predictors) { 
            bp->update(pc, actual_taken); // we update each predictor with the actual outcome of the branch
        }
        total_branches++;
    }

    uint64_t est_instructions = total_branches * 5; // we estimate the total number of instructions as 5 times the number of branches
    
    std::cout << "====================================================================\n";
    std::cout << "Trace Branches Processed: " << total_branches << "\n";
    std::cout << "====================================================================\n";
    std::cout << std::left << std::setw(25) << "Predictor"
              << std::setw(18) << "Mispredictions"
              << std::setw(15) << "Accuracy (%)"
              << std::setw(12) << "Est. MPKI" << "\n";
    std::cout << "--------------------------------------------------------------------\n";

    // we iterate over each predictor, retrieve its statistics, and print them
     for(auto& bp : predictors){
        std::cout << std::left << std::setw(25) << bp->name() 
                  << std::setw(18) << bp->stats.mispredictions 
                  << std::setw(15) << std::fixed << std::setprecision(3) << bp->stats.accuracy()
                  << std::setw(12) << std::fixed << std::setprecision(3) << bp->stats.mpki(est_instructions)
                  << "\n";
     }
     return 0; 
}

