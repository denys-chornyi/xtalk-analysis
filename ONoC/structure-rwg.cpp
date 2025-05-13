//
//  structure-routerwaveguide.cpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#include "structure.hpp"

using namespace std;

Structure::GRURef Structure::RouterWaveguide::GRUConnectedToWaveguides(const RouterWaveguideRef rwg1, const RouterWaveguideRef rwg2) {
    if (rwg1->gru1 && rwg1->gru1 == rwg2->gru1) {
        return rwg1->gru1;
    }
    else if (rwg1->gru1 && rwg1->gru1 == rwg2->gru2) {
        return rwg1->gru1;
    }
    else if (rwg1->gru2 && rwg1->gru2 == rwg2->gru1) {
        return rwg1->gru2;
    }
    else if (rwg1->gru2 && rwg1->gru2 == rwg2->gru2) {
        return rwg1->gru2;
    }
    return {};
}

pair<Structure::GRURef, GRU::Port> Structure::RouterWaveguide::connGRU1() const {
    return {gru1, gru1Port};
}

optional<pair<Structure::GRURef, GRU::Port>> Structure::RouterWaveguide::connGRU2() const {
    if (!gru2) { return nullopt; }
    return {{gru2, gru2Port.value()}};
}

Structure::ModulatorArrayRef Structure::RouterWaveguide::connModulatorArray() const {
    return modulatorArray;
}

Structure::DemodulatorArrayRef Structure::RouterWaveguide::connDemodulatorArray() const {
    return demodulatorArray;
}

bool Structure::RouterWaveguide::isConnectedToGRU(const GRURef gru) const {
    return gru == gru1 || gru == gru2;
}

Structure::GRURef Structure::RouterWaveguide::otherGRU(const GRURef gru) const {
    if (gru == gru1) { return gru2; }
    if (gru == gru2) { return gru1; }
    return GRURef();
}
