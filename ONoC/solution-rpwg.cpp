//
//  ONoC-Solution.cpp
//  psion-sa
//
//  Created by Alexandre on 31/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "solution.hpp"

using namespace std;

double Solution::PDNWaveguide::insertionLoss() {
    double insertionLoss = structure[id].length * solution.techParams.loss.propagationPerUnitLength +
                           structure[id].bendCount * solution.techParams.loss.bending;

    for (auto& rwg : structure[id].routerWaveguideCrossings) {
        if (solution[rwg].isUsed()) {
            insertionLoss += solution.techParams.loss.crossing;
        }
    }

    return insertionLoss;
}

bool Solution::PDNWaveguide::isUsed() {
    bool used;
    if (structure[id].sinkSplitter) {
        used = solution[structure[id].sinkSplitter].requiresPower();
    }
    else if (structure[id].modulatorArray) {
        used = solution[structure[id].modulatorArray].requiresPower();
    }
    else {
        FATAL("An else statement was run which should be impossible to run");
    }

    return used;
}


Solution::RouterWaveguide::RouterWaveguide(ID::RouterWaveguide id, Solution& solution, Structure& structure) : Base(id, solution, structure) {
    wavelengths = WavelengthUsageCounter(structure.maxWavelengthCount());
}

void Solution::RouterWaveguide::addMessage(const Structure::MessageRef msg) {
    if (contains(messages, msg)) {
        FATAL("Trying to add a message to a waveguide where that message already exists");
    }

    messages.insert(msg);

    bool wavelengthWasAdded = false;
    optional<Wavelength> messageWavelength = solution[msg].wavelength();
    if (messageWavelength.has_value()) {
        wavelengths.incrementUsage(messageWavelength.value());
        wavelengthWasAdded = true;
    }
}

void Solution::RouterWaveguide::removeMessage(const Structure::MessageRef msg) {
    //cout << "Going to remove message " << msg.id << " from waveguide " << id << endl;

    if (!contains(messages, msg)) {
        FATAL("Trying to remove a message from a waveguide where that message doesn't exist");
    }

    messages.erase(msg);

    bool wavelengthWasRemoved = false;
    optional<Wavelength> messageWavelength = solution[msg].wavelength();
    if (messageWavelength.has_value()) {
        wavelengths.decrementUsage(messageWavelength.value());
        wavelengthWasRemoved = true;
    }
}

void Solution::RouterWaveguide::changeWavelengthOfMessage(const Structure::MessageRef msg, optional<Wavelength> oldWwavelength, optional<Wavelength> newWavelength) {
    if (!contains(messages, msg)) {
        FATAL("Trying to change the wavelength of a message on a waveguide where that message doesn't exist");
    }

    if (oldWwavelength.has_value()) {
        wavelengths.decrementUsage(oldWwavelength.value());
    }
    if (newWavelength.has_value()) {
        wavelengths.incrementUsage(newWavelength.value());
    }
}

double Solution::RouterWaveguide::insertionLoss() {
    double insertionLoss = structure[id].length * solution.techParams.loss.propagationPerUnitLength +
                           structure[id].bendCount * solution.techParams.loss.bending;
    
    for (auto& pwg : structure[id].pdnWaveguideCrossings) {
        if (solution[pwg].isUsed()) {
            insertionLoss += solution.techParams.loss.crossing;
        }
    }

    return insertionLoss;
}


