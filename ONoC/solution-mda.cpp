//
//  ONoC-Solution.cpp
//  psion-sa
//
//  Created by Alexandre on 31/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "solution.hpp"

using namespace std;

Solution::ModulatorArray::ModulatorArray(ID::ModulatorArray id, Solution& solution, Structure& structure) : Base(id, solution, structure) {
    messageForWavelength = fixed_size_map<Wavelength, Structure::MessageRef>(structure.maxWavelengthCount());
}

bool Solution::ModulatorArray::requiresPower() {

    // TODO: code audit

    for (auto& msg : messagesSent()) {
        if (!solution[msg].path().isEmpty() || solution[msg].extraInsertionLoss > 0) { // TODO: should be msg.insertionLoss > 0
            return true;
        }
    }

    return false;
    //return messagesSent().size();
}

vector<Structure::MessageRef> Solution::ModulatorArray::messagesSent() {
    return structure[id].attachedMessages;
}

double Solution::ModulatorArray::insertionLoss(Wavelength wl) {
    if (messageForWavelength.contains(wl)) {
        return solution[messageForWavelength.get(wl)].insertionLoss();
    }
    else {
        return 0;
    }
}

double Solution::ModulatorArray::powerConsumption() {
    return messagesSent().size() * solution.techParams.other.modulatorPowerPerWavelength;
}

void Solution::ModulatorArray::changeWavelengthOfMessage(const Structure::MessageRef msg, std::optional<Wavelength> oldWwavelength, std::optional<Wavelength> newWavelength) {
    // TODO: verify that this code is correct and keeps track of changes as expected

    if (oldWwavelength.has_value()) {
        messageForWavelength.remove(oldWwavelength.value());
    }
    if (newWavelength.has_value()) {
        messageForWavelength.set(newWavelength.value(), msg);
    }
}


bool Solution::DemodulatorArray::receivesMessages() {
    return messagesReceived().size();
}

vector<Structure::MessageRef> Solution::DemodulatorArray::messagesReceived() {

    // TODO: make return value reference
    return structure[id].attachedMessages;
}

double Solution::DemodulatorArray::powerConsumption() {
    return messagesReceived().size() * solution.techParams.other.demodulatorPowerPerWavelength;
}

