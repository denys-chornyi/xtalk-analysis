//
//  ONoC-Solution.cpp
//  psion-sa
//
//  Created by Alexandre on 31/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "solution.hpp"

using namespace std;

Solution::Message::Message(ID::Message id, Solution& solution, Structure& structure) : Base(id, solution, structure) {
    path_var = Path((int)structure.grus.size(), (int)structure.routerWaveguides.size());
    wavelength_var = nullopt;
}

double Solution::Message::insertionLoss() {
    /*if (cache_insertionLoss.has_value()) {
        return cache_insertionLoss.value() + extraPretendInsertionLoss;
    }*/

    double insertionLoss = 0;

    for (auto& rwg : usedRwgs) { // TODO: temporary (should be path_var.routerWaveguides() )
        insertionLoss += solution[rwg].insertionLoss();
    }

    for (auto& gru : usedGRUs) { // TODO: temporary (should be path_var.GRUs() )
        insertionLoss += solution[gru].internalInsertionLossOfMessage(structure[id]);
    }
    
    insertionLoss += solution.techParams.loss.modulator;
    insertionLoss += solution.techParams.loss.demodulator;
    // TODO: Through loss inside modulator/demodulator?
    
    //cache_insertionLoss = insertionLoss;
    return insertionLoss + extraInsertionLoss;
}

void Solution::Message::invalidateInsertionLossCache() {
    cache_insertionLoss = nullopt;
}

ReversingFunction Solution::Message::removeFromSolution() {
    auto p = path();
    auto wl = wavelength();

    clearPath();
    clearWavelength();

    return [this, p, wl] {
        this->setCompletePath(p);
        this->setWavelength(wl);
    };
}

void Solution::Message::clearPath() {
    invalidateInsertionLossCache();

    for (auto& gru : path_var.GRUs()) {
        solution[gru].removeMessage(structure[id]);
        solution[gru].determineFeasibleConfigurations();
    }
    for (auto& rwg : path_var.routerWaveguides()) {
        solution[rwg].removeMessage(structure[id]);
    }

    Path oldPath = path_var;
    path_var.clear();
}

void Solution::Message::setCompletePath(Path newPath) {
    // Clear elements of old path first
    clearPath();

    // Set new path
    path_var = newPath;

    // Invalidate insertion loss
    invalidateInsertionLossCache();

    // Set modulator array waveguide
    auto& firstNode = path().nodes()[0];
    if (firstNode.first->waveguideForPort(firstNode.second) == structure[id].modulatorArrays[0]->routerWaveguide) {
        this->solution[structure[id].modulatorArrays[0]->routerWaveguide].addMessage(this->structure[id]);
    }

    // Set demodulator array waveguide
    auto& lastNode = path().nodes()[path().nodes().size() - 1];
    if (lastNode.first->waveguideForPort(lastNode.second) == structure[id].demodulatorArrays[0]->routerWaveguide) {
        this->solution[structure[id].demodulatorArrays[0]->routerWaveguide].addMessage(this->structure[id]);
    }

    // Set elements of new path
    for (int i = 0; i < path().nodes().size() - 1; i++) {
        auto& node1 = path().nodes_var[i];
        auto& node2 = path().nodes_var[i + 1];

        auto& gru1 = node1.first;
        auto& gru2 = node2.first;

        auto& port1 = node1.second;
        auto& port2 = node2.second;

        // Adding a GRU
        if (gru1 == gru2) {
            auto& gru = gru1;
            solution[gru].addMessageBetweenPorts(structure[id], port1, port2);
            solution[gru].determineFeasibleConfigurations();
        }
        // Adding a router waveguide
        else if (gru1->waveguideForPort(port1) == gru2->waveguideForPort(port2)) {
            auto rwg = gru1->waveguideForPort(port1);
            solution[rwg].addMessage(structure[id]);
        }
        else {
            FATAL("ERROR HERE");
        }
    }
}

void Solution::Message::clearPathBetweenNodeIndices(int exclusiveStartIndex, int exclusiveEndIndex) {
    //cout << "clearPathBetweenNodeIndices: " << exclusiveStartIndex << " " << exclusiveEndIndex << endl;

    if (exclusiveStartIndex >= exclusiveEndIndex) {
        FATAL("XXXXXXXXX");
    }

    if (exclusiveStartIndex < 0) {
        FATAL("dfghdfg");
    }

    if (exclusiveEndIndex >= path().nodes().size()) {
        FATAL("afsda");
    }

    for (int i = exclusiveStartIndex; i < exclusiveEndIndex; i++) {
        auto& node1 = path().nodes_var[i];
        auto& node2 = path().nodes_var[i + 1];

        auto& gru1 = node1.first;
        auto& gru2 = node2.first;

        auto& port1 = node1.second;
        auto& port2 = node2.second;

        // Removing a GRU
        if (gru1 == gru2) {
            auto& gru = gru1;

            path_var.removeGRU(gru);

            solution[gru].removeMessage(structure[id]);
            solution[gru].determineFeasibleConfigurations();
        }
        // Removing a router waveguide
        else if (gru1->waveguideForPort(port1) == gru2->waveguideForPort(port2)) {
            auto rwg = gru1->waveguideForPort(port1);

            path_var.removeRouterWaveguide(rwg);

            solution[rwg].removeMessage(structure[id]);
        }
        else {
            //FATAL("ERROR HERE");
            // TODO: this case is not an error (right?) if the path to clear has a hole in it
        }

        // Check if we are removing any of the end nodes (connected to [de]modulator arrays)
        /*if (gru2->waveguideForPort(node.second) == structure[id].modulatorArrays[0]->routerWaveguide) {
            appendRouterWaveguide(structure[id].modulatorArrays[0]->routerWaveguide);
        }

        // If we're adding the node of the demodulator array, then add its waveguide too
        if (node.first->waveguideForPort(node.second) == structure[id].demodulatorArrays[0]->routerWaveguide) {
            appendRouterWaveguide(structure[id].demodulatorArrays[0]->routerWaveguide);
        }*/
    }

    path_var.removeNodes(exclusiveStartIndex, exclusiveEndIndex);
}

void Solution::Message::insertNodeAtPathIndex(Path::Node node, int indexOfNodeAfterInsertion) {

    //cout << "insertNodeAtPathIndex: " << node.first.id << " " << node.second << endl;

    path_var.insertNode(node, indexOfNodeAfterInsertion);

    auto appendGRU = [this] (Structure::GRURef gru, ::GRU::Port port1, ::GRU::Port port2) {
        this->path_var.appendGRU(gru);

        this->solution[gru].addMessageBetweenPorts(structure[id], port1, port2);
        this->solution[gru].determineFeasibleConfigurations();

        this->invalidateInsertionLossCache();
    };

    auto appendRouterWaveguide = [this] (Structure::RouterWaveguideRef rwg) {
        this->path_var.appendRouterWaveguide(rwg);

        this->solution[rwg].addMessage(this->structure[id]);

        this->invalidateInsertionLossCache();
    };

    auto processPotentialNodeConnection = [&, this] (Path::Node node1, Path::Node node2) {
        auto& gru1 = node1.first;
        auto& gru2 = node2.first;

        auto& port1 = node1.second;
        auto& port2 = node2.second;

        // GRU
        if (gru1 == gru2) {
            auto& gru = gru1;
            appendGRU(gru, port1, port2);
        }
        // Router waveguide
        else if (gru1->waveguideForPort(port1) == gru2->waveguideForPort(port2)) {
            auto rwg = gru1->waveguideForPort(port1);
            appendRouterWaveguide(rwg);
        }
    };

    // Check node before, if they are connected, then add the corresponding GRU or router waveguide
    if (indexOfNodeAfterInsertion > 0) {
        processPotentialNodeConnection(path_var.nodes_var[indexOfNodeAfterInsertion - 1], path_var.nodes_var[indexOfNodeAfterInsertion]);
    }

    // Check node after, if they are connected, then add the corresponding GRU or router waveguide
    if (indexOfNodeAfterInsertion < path_var.nodes_var.size() - 1) {
        processPotentialNodeConnection(path_var.nodes_var[indexOfNodeAfterInsertion], path_var.nodes_var[indexOfNodeAfterInsertion + 1]);
    }

    // If we're adding the node of the modulator array, then add its waveguide too
    if (node.first->waveguideForPort(node.second) == structure[id].modulatorArrays[0]->routerWaveguide) {
        appendRouterWaveguide(structure[id].modulatorArrays[0]->routerWaveguide);
    }

    // If we're adding the node of the demodulator array, then add its waveguide too
    if (node.first->waveguideForPort(node.second) == structure[id].demodulatorArrays[0]->routerWaveguide) {
        appendRouterWaveguide(structure[id].demodulatorArrays[0]->routerWaveguide);
    }
}

void Solution::Message::setWavelength(optional<Wavelength> newWavelength) {
    optional<Wavelength> oldWavelength = wavelength_var;
    wavelength_var = newWavelength;

    solution.changeWavelengthOfMessage(structure[id], oldWavelength, newWavelength);
    solution[structure[id].modulatorArrays[0]].changeWavelengthOfMessage(structure[id], oldWavelength, newWavelength);
    for (auto& rwg : path_var.routerWaveguides()) {
        solution[rwg].changeWavelengthOfMessage(structure[id], oldWavelength, newWavelength);
    }
}

ReversingFunction Solution::Message::setExtraInsertionLoss(double iloss) {
    extraInsertionLoss = iloss;
    return [this] {
        this->extraInsertionLoss = 0;
    };
}

ReversingFunction Solution::Message::setExtraPathSection(Path::Node n1, Path::Node n2) {
    extraPathSection = {n1, n2};

    auto appendGRU = [this] (Structure::GRURef gru, ::GRU::Port port1, ::GRU::Port port2) -> ReversingFunction {
        this->path_var.appendGRU(gru);

        this->solution[gru].addMessageBetweenPorts(structure[id], port1, port2);
        this->solution[gru].determineFeasibleConfigurations();

        this->invalidateInsertionLossCache();

        return [this, gru] {
            this->path_var.removeGRU(gru);

            this->solution[gru].removeMessage(structure[id]);
            this->solution[gru].determineFeasibleConfigurations();

            this->invalidateInsertionLossCache();

            this->extraPathSection = nullopt;
        };
    };

    auto appendRouterWaveguide = [this] (Structure::RouterWaveguideRef rwg) -> ReversingFunction {
        this->path_var.appendRouterWaveguide(rwg);

        this->solution[rwg].addMessage(this->structure[id]);

        this->invalidateInsertionLossCache();

        return [this, rwg] {
            this->path_var.removeRouterWaveguide(rwg);

            this->solution[rwg].removeMessage(this->structure[id]);

            this->invalidateInsertionLossCache();

            this->extraPathSection = nullopt;
        };
    };

    auto processPotentialNodeConnection = [&, this] (Path::Node node1, Path::Node node2) -> ReversingFunction {
        auto& gru1 = node1.first;
        auto& gru2 = node2.first;

        auto& port1 = node1.second;
        auto& port2 = node2.second;

        // GRU
        if (gru1 == gru2) {
            auto& gru = gru1;
            return appendGRU(gru, port1, port2);
        }
        // Router waveguide
        else if (gru1->waveguideForPort(port1) == gru2->waveguideForPort(port2)) {
            auto rwg = gru1->waveguideForPort(port1);
            return appendRouterWaveguide(rwg);
        }
        else {
            FATAL("there was no connection between given nodes!")
        }
    };

    return processPotentialNodeConnection(n1, n2);
}

ReversingFunction Solution::Message::temporarilyRemoveRouterWaveguideFromPath(const Structure::RouterWaveguideRef rwg) {

    this->path_var.removeRouterWaveguide(rwg);

    this->solution[rwg].removeMessage(this->structure[id]);

    this->invalidateInsertionLossCache();

    return [this, rwg] {
        this->path_var.appendRouterWaveguide(rwg);

        this->solution[rwg].addMessage(this->structure[id]);

        this->invalidateInsertionLossCache();
    };
}

ReversingFunction Solution::Message::temporarilyRemoveGRUFromPath(const Structure::GRURef gru) {
    if (!path().containsGRU(gru)) {
        FATAL("XXXXXXX");
    }

    auto ports = solution[gru].portsUsedByMessage(structure[id]).value();
    auto port1 = ports.first;
    auto port2 = ports.second;

    this->path_var.removeGRU(gru);

    this->solution[gru].removeMessage(structure[id]);
    this->solution[gru].determineFeasibleConfigurations();

    this->invalidateInsertionLossCache();

    return [this, gru, port1, port2] {
        this->path_var.appendGRU(gru);

        this->solution[gru].addMessageBetweenPorts(structure[id], port1, port2);
        this->solution[gru].determineFeasibleConfigurations();

        this->invalidateInsertionLossCache();
    };
}


