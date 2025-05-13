//
//  ONoC-Solution.cpp
//  psion-sa
//
//  Created by Alexandre on 31/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "solution.hpp"

using namespace std;

void Solution::GRU::addMessageBetweenPorts(const Structure::MessageRef msg, ::GRU::Port p1, ::GRU::Port p2) {
    if (contains(messagesUsingGRU_var, msg)) {
        FATAL("Trying to add a message to a GRU where that message already exists");
    }

    messagesUsingGRU_var.insert(msg);
    
    bool top = (p1 == ::GRU::Port::Top || p2 == ::GRU::Port::Top);
    bool bottom = (p1 == ::GRU::Port::Bottom || p2 == ::GRU::Port::Bottom);
    bool left = (p1 == ::GRU::Port::Left || p2 == ::GRU::Port::Left);
    bool right = (p1 == ::GRU::Port::Right || p2 == ::GRU::Port::Right);
    
    if (top && bottom) {
        usage.vertical.insert(msg);
    }
    else if (left && right) {
        usage.horizontal.insert(msg);
    }
    else if (top && left) {
        usage.cornerTL.insert(msg);
    }
    else if (top && right) {
        usage.cornerTR.insert(msg);
    }
    else if (bottom && left) {
        usage.cornerBL.insert(msg);
    }
    else if (bottom && right) {
        usage.cornerBR.insert(msg);
    }
    else {
        FATAL("Reached impossible default option");
    }

    for (auto& msg : messagesUsingGRU()) {
        solution[msg].invalidateInsertionLossCache();
    }
}

void Solution::GRU::removeMessage(const Structure::MessageRef msg) {
    if (!contains(messagesUsingGRU_var, msg)) {
        FATAL("Trying to remove a message from a GRU where that message doesn't exist");
    }

    //cout << "remove message, usage before: " << usage.usageTuple().horizontal << " " << usage.usageTuple().vertical << " " << usage.usageTuple().cornerTL << " " << usage.usageTuple().cornerTR << " " << usage.usageTuple().cornerBL << " " << usage.usageTuple().cornerBR << endl;

    messagesUsingGRU_var.erase(msg);

    bool h = usage.horizontal.erase(msg) > 0;
    bool v = usage.vertical.erase(msg) > 0;
    bool tl = usage.cornerTL.erase(msg) > 0;
    bool tr = usage.cornerTR.erase(msg) > 0;
    bool bl = usage.cornerBL.erase(msg) > 0;
    bool br = usage.cornerBR.erase(msg) > 0;

    for (auto& msg : messagesUsingGRU()) {
        solution[msg].invalidateInsertionLossCache();
    }
}

bool Solution::GRU::canRouteMessageBetweenPorts(::GRU::Port p1, ::GRU::Port p2, optional<Wavelength> usingWavelength) {
    if (p1 == p2) {
        FATAL("Cannot route between the same port!");
    }

    auto countHorizontal = usage.horizontal.size();
    auto countVertical = usage.vertical.size();
    auto countCornerTL = usage.cornerTL.size();
    auto countCornerTR = usage.cornerTR.size();
    auto countCornerBL = usage.cornerBL.size();
    auto countCornerBR = usage.cornerBR.size();

    bool top = (p1 == ::GRU::Port::Top || p2 == ::GRU::Port::Top);
    bool bottom = (p1 == ::GRU::Port::Bottom || p2 == ::GRU::Port::Bottom);
    bool left = (p1 == ::GRU::Port::Left || p2 == ::GRU::Port::Left);
    bool right = (p1 == ::GRU::Port::Right || p2 == ::GRU::Port::Right);

    if (top && bottom) {
        countVertical++;
    }
    else if (left && right) {
        countHorizontal++;
    }
    else if (top && left) {
        countCornerTL++;
    }
    else if (top && right) {
        countCornerTR++;
    }
    else if (bottom && left) {
        countCornerBL++;
    }
    else if (bottom && right) {
        countCornerBR++;
    }
    else {
        FATAL("Reached impossible option");
    }

    // TODO: respect usingWavelength option

    if (countCornerTL <= 1 && countCornerBR <= 1 && countHorizontal == 0 && countVertical == 0) {
        return true;
    }
    else if (countCornerBL <= 1 && countCornerTR <= 1 && countHorizontal == 0 && countVertical == 0) {
        return true;
    }
    else if (countCornerTL + countCornerBR <= 2 && countCornerTR + countCornerBL <= 2) {
        return true;
    }
    else {
        return false;
    }
}

void Solution::GRU::determineFeasibleConfigurations() {
    // Save previous info
    auto previousConfigs = feasibleConfigurations;
    auto previousConfigIndex = chosenConfigurationIndex_var;

    // Get new config list
    feasibleConfigurations = usage.feasibleConfigurations();

    // Instead of resetting the chosen index to a known value, just make sure that it is within the new range
    // This means that we can call this function on GRUs that don't need to change and the config index will be kept
    chosenConfigurationIndex_var = chosenConfigurationIndex_var % feasibleConfigurationCount();
}

void Solution::GRU::setChosenConfigurationIndex(int index) {
    if (index < 0 || index >= feasibleConfigurationCount()) {
        FATAL("Chosen configuration index for GRU is invalid");
    }

    auto previous_chosenConfigurationIndex = chosenConfigurationIndex();

    chosenConfigurationIndex_var = index;

    for (auto& msg : messagesUsingGRU()) {
        solution[msg].invalidateInsertionLossCache();
    }
}

ReversingFunction Solution::GRU::removeFromSolution() {
    isRemovedFromSolution = true;

    for (auto& msg : messagesUsingGRU()) {
        solution[msg].invalidateInsertionLossCache();
    }

    return [this] {
        isRemovedFromSolution = false;

        for (auto& msg : messagesUsingGRU()) {
            solution[msg].invalidateInsertionLossCache();
        }
    };
}

std::optional<std::pair<::GRU::Port, ::GRU::Port>> Solution::GRU::portsUsedByMessage(const Structure::MessageRef msg) {
    if (contains(usage.horizontal, msg.id)) {
        return {{::GRU::Port::Left, ::GRU::Port::Right}};
    }
    else if (contains(usage.vertical, msg.id)) {
        return {{::GRU::Port::Top, ::GRU::Port::Bottom}};
    }
    else {
        for (auto& corner : ::GRU::Corner::all) {
            if (contains(usage.setForCorner(corner), msg.id)) {
                return corner.adjacentPorts();
            }
        }
    }

    return nullopt;
}

::GRU::InternalPath Solution::GRU::internalPathOfMessage(const Structure::MessageRef msg) {
    auto t = structure[id].waveguideForPort(::GRU::Port::Top);
    auto b = structure[id].waveguideForPort(::GRU::Port::Bottom);
    auto l = structure[id].waveguideForPort(::GRU::Port::Left);
    auto r = structure[id].waveguideForPort(::GRU::Port::Right); // TODO: temporary
    
    if (contains(solution[msg].usedRwgs, l) && contains(solution[msg].usedRwgs, r)/*contains(usage.horizontal, msg.id)*/) { // TODO: temporary
        return ::GRU::InternalPath::horizontal();
    }
    else if (contains(solution[msg].usedRwgs, t) && contains(solution[msg].usedRwgs, b)/*contains(usage.vertical, msg.id)*/) { // TODO: temporary
        return ::GRU::InternalPath::vertical();
    }
    else {
        for (auto& corner : ::GRU::Corner::all) {
            
            auto x = structure[id].waveguideForPort(corner.adjacentPorts().first);
            auto y = structure[id].waveguideForPort(corner.adjacentPorts().second);
            bool usesThisCorner = contains(solution[msg].usedRwgs, x) && contains(solution[msg].usedRwgs, y);
            
            
            if (usesThisCorner /*contains(usage.setForCorner(corner), msg.id)*/) { // TODO: temporary
                auto& config = chosenConfiguration();

                if (config.corner(corner).hasBend()) {
                    return ::GRU::InternalPath::cornerBend(corner);
                }
                else if (config.corner(corner).hasMRR() && config.corner(corner).MRRMessageID() == solution[msg].wavelength_var.value()) { // TODO: temporary (should be message ID (msg->id) not wavelength)
                    return ::GRU::InternalPath::directMRR(corner);
                }
                else if (config.corner(corner.opposite()).hasMRR() && config.corner(corner.opposite()).MRRMessageID() == solution[msg].wavelength_var.value()) {
                    return ::GRU::InternalPath::oppositeMRR(corner);
                }
                else {
                    FATAL("An else statement was run which should be impossible to run for message with id = " << msg->id);
                }
            }
        }
    }

    return ::GRU::InternalPath::notInside();
}

double Solution::GRU::internalInsertionLossOfMessage(const Structure::MessageRef msg) {
    if (isRemovedFromSolution) {
        return 0;
    }

    auto& config = chosenConfiguration();
    double insertionLoss = 0;
    
    auto path = internalPathOfMessage(msg);
    switch (path.option) {
        case ::GRU::InternalPath::NotInside:
            break;
        
        case ::GRU::InternalPath::Horizontal: {
            insertionLoss += solution.techParams.loss.through * config.MRRCount();
            if (config.centerCrossingV) { insertionLoss += solution.techParams.loss.crossing; }
        } break;

        case ::GRU::InternalPath::Vertical: {
            insertionLoss += solution.techParams.loss.through * config.MRRCount();
            if (config.centerCrossingH) { insertionLoss += solution.techParams.loss.crossing; }
        } break;

        case ::GRU::InternalPath::CornerBend: {
            insertionLoss += solution.techParams.loss.bending;
            if (config.corner(path.corner.value().adjacentCorners().first).hasMRR()) { insertionLoss += solution.techParams.loss.through; }
            if (config.corner(path.corner.value().adjacentCorners().second).hasMRR()) { insertionLoss += solution.techParams.loss.through; }
        } break;

        case ::GRU::InternalPath::DirectMRR: {
            insertionLoss += solution.techParams.loss.drop;
            if (config.corner(path.corner.value().adjacentCorners().first).hasMRR()) { insertionLoss += solution.techParams.loss.through; }
            if (config.corner(path.corner.value().adjacentCorners().second).hasMRR()) { insertionLoss += solution.techParams.loss.through; }
        } break;

        case ::GRU::InternalPath::OppositeMRR: {
            insertionLoss += solution.techParams.loss.drop;
            insertionLoss += solution.techParams.loss.crossing * 2;
            if (config.corner(path.corner.value()).hasMRR()) { insertionLoss += solution.techParams.loss.through * 2; }
            if (config.corner(path.corner.value().adjacentCorners().first).hasMRR()) { insertionLoss += solution.techParams.loss.through; }
            if (config.corner(path.corner.value().adjacentCorners().second).hasMRR()) { insertionLoss += solution.techParams.loss.through; }
        } break;

        default: FATAL("Switch statement reached impossible default option");
    }

    return insertionLoss;
}




