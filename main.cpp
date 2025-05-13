//
//  main.cpp
//  psion-sa
//
//  Created by Alexandre on 29/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "ONoC/main.hpp"

#include <fstream>

using namespace std;

#if __APPLE__
    #define THREAD_COUNT (7)
#elif __linux__ && TUM
    #define THREAD_COUNT (48)
#endif

// TODO: review GRU configs, maybe having a MRR is a good thing for filtering, even when a bend is possible...

int main(int argc, char* argv[]) {
    
    TechParams techParams;
    
    // Proton+
//    techParams.loss.drop = 0.5;
//    techParams.loss.bending = 0.005;
//    techParams.loss.crossing = 0.15;
//    techParams.loss.through = 0;
//    techParams.loss.propagationPerUnitLength = 0.000'15; // in dB/um
//    techParams.loss.splitter = 0.2;
//    techParams.loss.modulator = 1;
//    techParams.loss.demodulator = 1;
    
//    // TVLSI
    techParams.loss.drop = 1;
    techParams.loss.bending = 0.005;
    techParams.loss.crossing = 0.05;
    techParams.loss.through = 0.005;
    techParams.loss.propagationPerUnitLength = 0.000'027'4; // in dB/um
    techParams.loss.splitter = 0.2;
    techParams.loss.modulator = 1;
    techParams.loss.demodulator = 1;
    
//    // DEBUG
//    techParams.loss.drop =   100.0;
//    techParams.loss.bending =  1.0;
//    techParams.loss.crossing = 0.01;
//    techParams.loss.through =  0.0001;
//    techParams.loss.propagationPerUnitLength = 0; // in dB/um
//    techParams.loss.splitter = 0;
//    techParams.loss.modulator = 0;
//    techParams.loss.demodulator = 0;
    
    techParams.xtalk.crossingSideSpill = 40;
    techParams.xtalk.crossingBackReflection = numeric_limits<double>::infinity();
    techParams.xtalk.ringOnStateSpill = 25;
    techParams.xtalk.ringOffStateDrop = 20;
    techParams.xtalk.opticalTerminatorBackReflection = 50;
    
    techParams.other.laserEfficiency = 0.2;
    techParams.other.couplingEfficiency = 0.9;
    techParams.other.receiverSensitivity = -20; // in dBm
    techParams.other.thermalTuningPowerPerMRR = 0.06; // in mW
    techParams.other.modulatorPowerPerWavelength = 0.025; // in mW
    techParams.other.demodulatorPowerPerWavelength = 0.05; // in mW
    
    GRU::Generic::precalculateUsageToSupportiveConfigsMapping();
    Xtalk::GRUReducer::precalculateReducedGRUMatrices(techParams, true);
    
    XML::ReaderLegacy reader {};
    
    //reader.read("/Users/alex/Documents/Alexandre/TUM/PhD/PSION 3/psion-sa/Tests/3 More testing after some optimization/1. 16 node, smallest grid, best result, actual correct opt. func. for comparison/model_result.xml");
    
    //reader.read("/Users/alex/Documents/Alexandre/TUM/PhD/PSION 2/Testing/TVLSI 16mm 256msg/Final test files/First test/model_result.xml");
    //reader.read("/Users/alex/Documents/Alexandre/TUM/PhD/PSION 2/Testing/TVLSI 16mm 256msg/Final test files/Second test/saved_during_optimization.xml");
    reader.read("/Users/alex/Documents/Alexandre/TUM/PhD/PSION 2/Testing/TVLSI 16mm 256msg/Final test files/Third test/saved_during_optimization.xml"); // <---------

    //reader.read("/Users/alex/Documents/Alexandre/TUM/PhD/PSION 2/Testing/Manual comparison tests/Testing logs/10/model_result.xml");
    
    StructurePtr structure = reader.structure;
    SolutionPtr solution = reader.solution;
    
    solution->techParams = techParams;
    
    // TODO: Just because solution.cpp code is incomplete
    for (auto& msg : solution->messages) {
        solution->usedWavelengths_var.incrementUsage(msg.wavelength().value());
    }
    
    cout << solution->usedWavelengths().count() << endl;
    
    Xtalk::calculate(structure, solution, techParams, Xtalk::TransferMatrix::Type::FirstOrderNoise, "/Users/alex/Documents/Alexandre/TUM/PhD/matrix-xtalk-calculations/Testing for paper/Test case 1/snr_results_1st.csv");
    Xtalk::calculate(structure, solution, techParams, Xtalk::TransferMatrix::Type::InfiniteOrderNoise, "/Users/alex/Documents/Alexandre/TUM/PhD/matrix-xtalk-calculations/Testing for paper/Test case 1/snr_results_inf.csv");
    
    return 0;
}



// Since only a few rows in the result of Ax=b are needed, is there a method that takes advantage of that?

// Total crosstalk is always the same value for each message in a demodulator, can that be used to speed up xtalk calculations?

// Optimize code that builds matrix

// Optimize for incremental changes:
// Remove rows/cols from matrix (increase build time to reduce solve time) only for some rows/cols (by blocks so it plays well with changes in the PLT)
// Only change coeffs in matrix for GRUs that changed
// Do matrix changes using triplets
// Use prune function to set zeros, etc



// Using sparse LU decomp, no iterative method, using starting solution not possible
// Using matrix method for iloss calculations is not efficient, direct calculation with for loops seems faster
// About 110us for infinite crosstalk per solve
// About 80-90us for first order xtalk per solve
// About 1500us-2000us per compute (ie. per matrix)
// Each method has a different proportion of compute and solve times
// About 3500us for building matrix (but code is not efficient currently: 1) full matrix is built, 2) insertions of nonzeros are not done smartly BUT 3) memory is reserved and that provides a 10x speed boost already)
// TOTAL: about 5ms per wavelength
// Xtalk values seem reasonable compared to TVLSI paper
// Building matrix slower than solving it, methods for reducing matrix size speed up solving at the cost of slowing down building, so they should not be used ?
// Infinite order xtalk is slightly worse than 1st order, as expected
// As #wavelengths decrease, SNR gets better
// Remove rows/cols from matrix (increase build time to reduce solve time): even removing ALL rows/cols except the mod/demod ones, it helps only a little bit with BiCGSTAB and barely, IF ANY, helps with SparseLU. Plus, the trade-off (when removing all rows/cols) is terrible, it's much faster to just solve with everything in
// "dual" problem A^T y = q
// Eigen in parallel: for the current size of matrices it does not cross the threshold of being faster to run in parallel
// Reordering of rwgs in the matrix does not produce any appreciable time reductions both for BiCGSTAB and SparseLU, both when doing general analysis of the PLT *and* when using the current solution to compress all the non-zero coeffs to the bottom right of the matrix
// ...?


