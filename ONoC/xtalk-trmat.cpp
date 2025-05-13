//
//  ONoC-Optimizer.cpp
//  psion-sa
//
//  Created by Alexandre on 31/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "xtalk.hpp"

using namespace std;

void Xtalk::TransferMatrix::build(SolutionPtr solution) {
    const static int averageNonZeroCountPerRowOrCol = 3; // TODO: verify what this value is in practice
    
    TripletList triplets = {};
    triplets.reserve(size() * averageNonZeroCountPerRowOrCol);
    
    // Set identity triplets
    for (int ij = 0; ij < size(); ij++) {
        triplets.push_back(Triplet(ij, ij, 1));
    }
    
    // Set coefficient triplets
    for (auto& gru : structure->grus) {
        appendValuesForGRU(solution, triplets, gru);
    }
    
    matrix = Matrix(size(), averageNonZeroCountPerRowOrCol);
    matrix.setTriplets(triplets);
    
    // No need to compress since setTriplets does that already
    // matrix.pruneZeroValues(); // TODO: do this??
}

void Xtalk::TransferMatrix::appendValuesForGRU(SolutionPtr solution, TripletList& triplets, Structure::GRURef gru) {
    auto& gruConfig = (*solution)[gru].chosenConfiguration();
    if (gruConfig.isEmpty()) { return; }
    
    // Get MRR wavelengths
    optional<double> topLeftWl = nullopt;
    optional<double> topRightWl = nullopt;
    optional<double> bottomLeftWl = nullopt;
    optional<double> bottomRightWl = nullopt;
    
    // TODO: since the test XML files are saving corner info as wavelengths not message IDs, use this temporary solution
    if (gruConfig.corner(GRU::Corner::TopLeft).hasMRR()) {
        topLeftWl = gruConfig.corner(GRU::Corner::TopLeft).MRRMessageID();//(*solution).messages[gruConfig.corner(GRU::Corner::TopLeft).MRRMessageID()].wavelength();
    }
    if (gruConfig.corner(GRU::Corner::TopRight).hasMRR()) {
        topRightWl = gruConfig.corner(GRU::Corner::TopRight).MRRMessageID();//(*solution).messages[gruConfig.corner(GRU::Corner::TopRight).MRRMessageID()].wavelength();
    }
    if (gruConfig.corner(GRU::Corner::BottomLeft).hasMRR()) {
        bottomLeftWl = gruConfig.corner(GRU::Corner::BottomLeft).MRRMessageID();//(*solution).messages[gruConfig.corner(GRU::Corner::BottomLeft).MRRMessageID()].wavelength();
    }
    if (gruConfig.corner(GRU::Corner::BottomRight).hasMRR()) {
        bottomRightWl = gruConfig.corner(GRU::Corner::BottomRight).MRRMessageID();//(*solution).messages[gruConfig.corner(GRU::Corner::BottomRight).MRRMessageID()].wavelength();
    }
    
    auto wlList = GRUReducer::wavelengthSubList(wl, topLeftWl, topRightWl, bottomLeftWl, bottomRightWl);
    
    // Calculate router waveguide loss factors
    my_map<ID::RouterWaveguide, double> rwgLossFactors = {}; // TODO: continue using ID::RouterWaveguide or use RouterWaveguideRef ?
    
    for (auto& port : GRU::Port::all) {
        auto rwg = gru->waveguideForPort(port);
        if (!rwg) { continue; }
        
        double rwgLossFactor = dbToFactor(-(*solution)[rwg].insertionLoss());
        if (rwg->connGRU2()) {
            rwgLossFactor = sqrt(rwgLossFactor);
        }
        
        rwgLossFactors[rwg] = rwgLossFactor;
    }
    
    // Get simplified config
    auto config = GRUReducer::GRUConfigBasic::from(gruConfig);
    
    // Add factors to the matrix
    for (auto& fromPort : GRU::Port::all) {
        auto fromRwg = gru->waveguideForPort(fromPort);
        if (!fromRwg) { continue; }
        
        for (auto& toPort : GRU::Port::all) {
            auto toRwg = gru->waveguideForPort(toPort);
            if (!toRwg) { continue; }
            
            auto addCoeff = [&] (PowerType fromPowerType, PowerType toPowerType) {
                // (GRU::Port gruPort, PowerType powerType, bool directionIsTowardsCenter)
                auto fromVertex = Xtalk::GRUReducer::Vertex::simplifiedMatrix(fromPort, fromPowerType, true);
                auto toVertex = Xtalk::GRUReducer::Vertex::simplifiedMatrix(toPort, toPowerType, false);
                
                // (ID::RouterWaveguide rwg, Type matrixType, PowerType powerType, bool direction_powerGoingInToConn1GRU)
                auto columnFromIndex = ordering.rwgIndex(fromRwg, type, fromPowerType, fromRwg->connGRU1().first == gru);
                auto rowToIndex = ordering.rwgIndex(toRwg, type, toPowerType, !(toRwg->connGRU1().first == gru));
                
                // Calculate GRU factor
                double internalFactor = Xtalk::GRUReducer::evaluateFactor(config, type, fromVertex, toVertex, wlList);
                if (internalFactor == 0) { return; }
                
                // Add value to matrix - Note: adding negative values (-value) so that the matrix operation T^ = I-T is done immediately here
                double fromRwgF = rwgLossFactors[fromRwg];
                double toRwgF = rwgLossFactors[toRwg];
                double totalFactor = fromRwgF * internalFactor * toRwgF;
                triplets.push_back(Triplet(rowToIndex, columnFromIndex, -totalFactor));
                
                if (rowToIndex >= size() || columnFromIndex >= size()) {
                    FATAL("")
                }
            };
            
            if (true) {
                addCoeff(PowerType::Signal, PowerType::Signal);
            }
            
            if (type.hasNoise()) {
                addCoeff(PowerType::Signal, PowerType::Noise);
                addCoeff(PowerType::Noise, PowerType::Noise); // Includes both loss and xtalk factors (if matrix type is infinite order) already
            }
        }
    }
}

void Xtalk::TransferMatrix::eliminateRouterWaveguide(Structure::RouterWaveguideRef rwg) {
    matrix.eliminateRowCol(ordering.rwgIndex(rwg, type, PowerType::Signal, true));
    matrix.eliminateRowCol(ordering.rwgIndex(rwg, type, PowerType::Signal, false));
    
    if (type.hasNoise()) {
        matrix.eliminateRowCol(ordering.rwgIndex(rwg, type, PowerType::Noise, true));
        matrix.eliminateRowCol(ordering.rwgIndex(rwg, type, PowerType::Noise, false));
    }
}


