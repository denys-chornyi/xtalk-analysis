//
//  ONoC-Optimizer.cpp
//  psion-sa
//
//  Created by Alexandre on 31/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "xtalk.hpp"

using namespace std;

Xtalk::VertexOrdering Xtalk::VertexOrdering::identity() {
    return VertexOrdering();
}

Xtalk::VertexOrdering Xtalk::VertexOrdering::CuthillMcKee(StructurePtr structure) {
    // Uses Cuthill-McKee ordering: https://en.wikipedia.org/wiki/Cuthill%E2%80%93McKee_algorithm
    
    auto rwgIndexMap = fixed_size_map<Structure::RouterWaveguideRef, int>(structure->routerWaveguides.size());
    auto rwgOrderArray = vector<Structure::RouterWaveguideRef>();
    
    auto addRwg = [&] (Structure::RouterWaveguideRef rwg) -> void {
        rwgOrderArray.push_back(rwg);
        rwgIndexMap.set(rwg, rwgOrderArray.size() - 1);
    };
    
    auto neighbors = [&] (Structure::RouterWaveguideRef rwg) -> vector<Structure::RouterWaveguideRef> {
        vector<Structure::RouterWaveguideRef> vector = {};
        
        for (auto port : GRU::Port::all) {
            if (port != rwg->connGRU1().second) {
                auto otherRwg = rwg->connGRU1().first->waveguideForPort(port);
                if (otherRwg) {
                    vector.push_back(otherRwg);
                }
            }
            
            if (rwg->connGRU2().has_value()) {
                if (port != rwg->connGRU2().value().second) {
                    auto otherRwg = rwg->connGRU2().value().first->waveguideForPort(port);
                    if (otherRwg) {
                        vector.push_back(otherRwg);
                    }
                }
            }
        }
        
        return vector;
    };
    
    auto minimumPredecessorIndex = [&] (Structure::RouterWaveguideRef rwg) -> int {
        int min = numeric_limits<int>::max();
        
        for (auto neighbor : neighbors(rwg)) {
            if (rwgIndexMap.contains(neighbor)) {
                int index = rwgIndexMap.get(neighbor);
                if (index < min) {
                    min = index;
                }
            }
        }
        
        return min;
    };
    
    auto vertexDegree = [&] (Structure::RouterWaveguideRef rwg) -> int {
        return neighbors(rwg).size();
    };
    
    auto initialNode = [&] () -> Structure::RouterWaveguideRef {
        // Choose the lowest degree waveguide
        
        int minDegree = numeric_limits<int>::max();
        Structure::RouterWaveguideRef minDegreeRwg;
        
        for (auto& rwg : structure->routerWaveguides) {
            int degree = vertexDegree(rwg);
            
            if (degree < minDegree) {
                minDegree = degree;
                minDegreeRwg = rwg;
            }
        }
        
        return minDegreeRwg;
    };
    
    // Add the first node
    addRwg(initialNode());
    
    // Add all other nodes
    for (int currentRwgIndex = rwgOrderArray.size() - 1; rwgOrderArray.size() < structure->routerWaveguides.size() && currentRwgIndex < rwgOrderArray.size(); currentRwgIndex++) {
        auto currentRwg = rwgOrderArray[currentRwgIndex];
        
        vector<pair<Structure::RouterWaveguideRef, pair<int, int>>> adjacentRwgsNotAddedAlready = {}; // pair<waveguide, pair<predecessor index, vertex degree>>
        
        for (auto neighbor : neighbors(currentRwg)) {
            if (!rwgIndexMap.contains(neighbor)) {
                adjacentRwgsNotAddedAlready.push_back({neighbor, {minimumPredecessorIndex(neighbor), vertexDegree(neighbor)}});
            }
        }
        
        sort(adjacentRwgsNotAddedAlready.begin(), adjacentRwgsNotAddedAlready.end(), [](auto& elm1, auto& elm2) -> bool { return elm1.second < elm2.second; });
        
        for (auto neighbor : adjacentRwgsNotAddedAlready) {
            addRwg(neighbor.first);
        }
    }
    
    auto vo = VertexOrdering();
    vo.map = rwgIndexMap;
    return vo;
}


int Xtalk::VertexOrdering::vertexIndex(Structure::RouterWaveguideRef rwg, TransferMatrix::Type mType, PowerType powerType, bool direction_powerGoingInToConn1GRU) {
    int rwgOrderIndex = map.has_value() ? map.value().get(rwg) : rwg.id.id;
    int rwgInternalIndex = (powerType == PowerType::Noise) << 1 | (direction_powerGoingInToConn1GRU == true) << 0;
    
#if true
    // internal indices next to each other
    // this is great, it does restrict very much how far away the non-zero values are from the diagonal
    return rwgOrderIndex * mType.vertexCountPerCompoundVertex() + rwgInternalIndex;
#else
    // internal indices form 4 separate matrix blocks
    // this is terrible, coefficients that transfer power from signal to crosstalk, etc (ie. between interal index types) create bands very far away from the diagonal
    return rwgInternalIndex * solution->routerWaveguides.size() + rwgOrderIndex;
#endif
}

int Xtalk::VertexOrdering::rwgIndex(Structure::RouterWaveguideRef rwg, TransferMatrix::Type matrixType, PowerType powerType, bool direction_powerGoingInToConn1GRU) {
    return vertexIndex(rwg, matrixType, powerType, direction_powerGoingInToConn1GRU);
}

int Xtalk::VertexOrdering::modulatorIndex(Structure::ModulatorArrayRef ma, TransferMatrix::Type matrixType, PowerType powerType) {
    return vertexIndex(ma->routerWaveguide, matrixType, powerType, true);
}

int Xtalk::VertexOrdering::demodulatorIndex(Structure::DemodulatorArrayRef dma, TransferMatrix::Type matrixType, PowerType powerType) {
    return vertexIndex(dma->routerWaveguide, matrixType, powerType, false);
}


