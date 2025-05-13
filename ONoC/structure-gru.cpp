//
//  structure-gru.cpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#include "structure.hpp"

using namespace std;

double Structure::GRU::size = 70;

Structure::RouterWaveguideRef Structure::GRU::waveguideConnectedToGRUs(const GRURef gru1, const GRURef gru2) {
    if (auto p = gru1->portForGRU(gru2)) {
        return gru1->waveguideForPort(*p);
    }
    return {};
}

optional<GRU::Port> Structure::GRU::portForWaveguide(const RouterWaveguideRef wg) const {
    if (waveguideTop == wg) { return ::GRU::Port::Top; }
    else if (waveguideBottom == wg) { return ::GRU::Port::Bottom; }
    else if (waveguideLeft == wg) { return ::GRU::Port::Left; }
    else if (waveguideRight == wg) { return ::GRU::Port::Right; }
    return nullopt;
}

optional<GRU::Port> Structure::GRU::portForGRU(const GRURef gru) const {
    for (auto& port : ::GRU::Port::all) {
        if (waveguideForPort(port) && waveguideForPort(port)->otherGRU(this) == gru) {
            return port;
        }
    }
    
    return nullopt;
}

bool Structure::GRU::portIsConnected(::GRU::Port port) const {
    if (!waveguideForPort(port)) { return false; }
    return modulatorArrayForPort(port) || demodulatorArrayForPort(port) || GRUForPort(port);
}

Structure::RouterWaveguideRef Structure::GRU::waveguideForPort(::GRU::Port port) const {
    switch (port) {
        case ::GRU::Port::Top: return waveguideTop;
        case ::GRU::Port::Bottom: return waveguideBottom;
        case ::GRU::Port::Left: return waveguideLeft;
        case ::GRU::Port::Right: return waveguideRight;
        default: return {};
    }
}

Structure::GRURef Structure::GRU::GRUForPort(::GRU::Port port) const {
    if (!waveguideForPort(port)) { return {}; }
    return waveguideForPort(port)->otherGRU(this);
}

Structure::ModulatorArrayRef Structure::GRU::modulatorArrayForPort(::GRU::Port port) const {
    if (!waveguideForPort(port)) { return {}; }
    return waveguideForPort(port)->connModulatorArray();
}

Structure::DemodulatorArrayRef Structure::GRU::demodulatorArrayForPort(::GRU::Port port) const {
    if (!waveguideForPort(port)) { return {}; }
    return waveguideForPort(port)->connDemodulatorArray();
}

Coord Structure::GRU::coordForPort(::GRU::Port port) const {
    double r = GRU::size / 2;
    
    switch (port) {
        case ::GRU::Port::Top: return coord - Coord(0,r);
        case ::GRU::Port::Bottom: return coord + Coord(0,r);
        case ::GRU::Port::Left: return coord - Coord(r,0);
        case ::GRU::Port::Right: return coord + Coord(r,0);
        default: FATAL("Switch statement reached impossible default option");
    }
}

void Structure::GRU::setWaveguideForPort(::GRU::Port port, Structure::RouterWaveguideRef wg) {
    switch (port) {
        case ::GRU::Port::Top: waveguideTop = wg; break;
        case ::GRU::Port::Bottom: waveguideBottom = wg; break;
        case ::GRU::Port::Left: waveguideLeft = wg; break;
        case ::GRU::Port::Right: waveguideRight = wg; break;
        default: FATAL("Switch statement reached impossible default option");
    }
}

