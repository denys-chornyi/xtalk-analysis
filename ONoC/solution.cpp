//
//  ONoC-Solution.cpp
//  psion-sa
//
//  Created by Alexandre on 31/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "solution.hpp"

using namespace std;

Solution::Solution(Structure& structure) : structure(structure) {
    usedWavelengths_var = WavelengthUsageCounter(structure.maxWavelengthCount());
};

SolutionPtr Solution::newEmpty(Structure& structure) {
    SolutionPtr solution (new Solution(structure));

    for (auto& gru : structure.grus) { solution->grus.emplace_back(gru.id, *solution, structure); }
    for (auto& msg : structure.messages) { solution->messages.emplace_back(msg.id, *solution, structure); }
    for (auto& sp : structure.splitters) { solution->splitters.emplace_back(sp.id, *solution, structure); }
    for (auto& ls : structure.laserSources) { solution->laserSources.emplace_back(ls.id, *solution, structure); }
    for (auto& pwg : structure.pdnWaveguides) { solution->pdnWaveguides.emplace_back(pwg.id, *solution, structure); }
    for (auto& ma : structure.modulatorArrays) { solution->modulatorArrays.emplace_back(ma.id, *solution, structure); }
    for (auto& rwg : structure.routerWaveguides) { solution->routerWaveguides.emplace_back(rwg.id, *solution, structure); }
    for (auto& dma : structure.demodulatorArrays) { solution->demodulatorArrays.emplace_back(dma.id, *solution, structure); }

    // Populate all GRUs with the empty configuration
    for (auto& gru : solution->grus) { gru.determineFeasibleConfigurations(); }

    return solution;
}

SolutionPtr Solution::newCopy() const {
    SolutionPtr solution (new Solution(structure));

    for (auto& gru : grus) { solution->grus.push_back(gru.copy(*solution)); }
    for (auto& msg : messages) { solution->messages.push_back(msg.copy(*solution)); }
    for (auto& sp : splitters) { solution->splitters.push_back(sp.copy(*solution)); }
    for (auto& ls : laserSources) { solution->laserSources.push_back(ls.copy(*solution)); }
    for (auto& pwg : pdnWaveguides) { solution->pdnWaveguides.push_back(pwg.copy(*solution)); }
    for (auto& ma : modulatorArrays) { solution->modulatorArrays.push_back(ma.copy(*solution)); }
    for (auto& rwg : routerWaveguides) { solution->routerWaveguides.push_back(rwg.copy(*solution)); }
    for (auto& dma : demodulatorArrays) { solution->demodulatorArrays.push_back(dma.copy(*solution)); }

    solution->usedWavelengths_var = usedWavelengths_var;
    solution->objectiveFunctionValue = objectiveFunctionValue;

    return solution;
}

void Solution::changeWavelengthOfMessage(const Structure::MessageRef msg, std::optional<Wavelength> oldWavelength, std::optional<Wavelength> newWavelength) {
    if (oldWavelength.has_value()) {
        usedWavelengths_var.decrementUsage(oldWavelength.value());
    }
    if (newWavelength.has_value()) {
        usedWavelengths_var.incrementUsage(newWavelength.value());
    }
}


Solution::GRU Solution::GRU::copy(Solution& newSolution) const {
    GRU gru {id, newSolution, newSolution.structure};
    gru.usage = usage;
    gru.messagesUsingGRU_var = messagesUsingGRU_var;
    gru.chosenConfigurationIndex_var = chosenConfigurationIndex_var;
    gru.feasibleConfigurations = feasibleConfigurations;
    gru.isRemovedFromSolution = isRemovedFromSolution;
    return gru;
}

Solution::PDNWaveguide Solution::PDNWaveguide::copy(Solution& newSolution) const {
    return PDNWaveguide(id, newSolution, newSolution.structure);
}

Solution::RouterWaveguide Solution::RouterWaveguide::copy(Solution& newSolution) const {
    RouterWaveguide rwg {id, newSolution, newSolution.structure};
    rwg.messages = messages;
    rwg.wavelengths = wavelengths;
    return rwg;
}

Solution::ModulatorArray Solution::ModulatorArray::copy(Solution& newSolution) const {
    ModulatorArray ma {id, newSolution, newSolution.structure};
    ma.messageForWavelength = messageForWavelength;
    return ma;
}

Solution::DemodulatorArray Solution::DemodulatorArray::copy(Solution& newSolution) const {
    return DemodulatorArray(id, newSolution, newSolution.structure);
}

Solution::Message Solution::Message::copy(Solution& newSolution) const {
    Message msg {id, newSolution, newSolution.structure};
    msg.path_var = path_var;
    msg.wavelength_var = wavelength_var;
    msg.cache_insertionLoss = cache_insertionLoss;
    return msg;
}

Solution::Splitter Solution::Splitter::copy(Solution& newSolution) const {
    return Splitter(id, newSolution, newSolution.structure);
}

Solution::LaserSource Solution::LaserSource::copy(Solution& newSolution) const {
    return LaserSource(id, newSolution, newSolution.structure);
}


