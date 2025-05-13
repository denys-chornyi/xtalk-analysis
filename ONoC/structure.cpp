//
//  ONoC-Structure.cpp
//  psion-sa
//
//  Created by Alexandre on 30/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "structure.hpp"

using namespace std;

Structure::GRU& Structure::addGRU() {
    grus.emplace_back((int)grus.size(), *this);
    return grus.back();
}

Structure::Splitter& Structure::addSplitter() {
    splitters.emplace_back((int)splitters.size(), *this);
    return splitters.back();
}

Structure::ModulatorArray& Structure::addModulatorArray() {
    modulatorArrays.emplace_back((int)modulatorArrays.size(), *this);
    return modulatorArrays.back();
}

Structure::DemodulatorArray& Structure::addDemodulatorArray() {
    demodulatorArrays.emplace_back((int)demodulatorArrays.size(), *this);
    return demodulatorArrays.back();
}

Structure::LaserSource& Structure::addLaserSource() {
    laserSources.emplace_back((int)laserSources.size(), *this);
    return laserSources.back();
}

Structure::Message& Structure::addMessage(ID::ModulatorArray fromModulatorArray, ID::DemodulatorArray toDemodulatorArray) {
    vector<ID::ModulatorArray> v1 {fromModulatorArray};
    vector<ID::DemodulatorArray> v2 {toDemodulatorArray};
    return addMessage(v1, v2);
}

Structure::Message& Structure::addMessage(const vector<ID::ModulatorArray>& fromModulatorArrays, const vector<ID::DemodulatorArray>& toDemodulatorArrays) {
    messages.emplace_back((int)messages.size(), *this);
    Message& msg = messages.back();
    
    msg.modulatorArrays = {};
    for (auto& ma : fromModulatorArrays) {
        msg.modulatorArrays.emplace_back(this, ma);
        modulatorArrays[ma].attachedMessages.push_back(msg);
    }
    
    msg.demodulatorArrays = {};
    for (auto& dma : toDemodulatorArrays) {
        msg.demodulatorArrays.emplace_back(this, dma);
        demodulatorArrays[dma].attachedMessages.push_back(msg);
    }
    
    return msg;
}

Structure::RouterWaveguide& Structure::addRouterWaveguide(ID::GRU gru, ::GRU::Port gruPort, ID::ModulatorArray modulatorArray) {
    routerWaveguides.emplace_back((int)routerWaveguides.size(), *this, grus[gru], gruPort, modulatorArrays[modulatorArray]);
    RouterWaveguide& wg = routerWaveguides.back();
    
    grus[gru].setWaveguideForPort(gruPort, wg);
    modulatorArrays[modulatorArray].routerWaveguide = wg;
    
    return wg;
}

Structure::RouterWaveguide& Structure::addRouterWaveguide(ID::GRU gru, ::GRU::Port gruPort, ID::DemodulatorArray demodulatorArray) {
    routerWaveguides.emplace_back((int)routerWaveguides.size(), *this, grus[gru], gruPort, demodulatorArrays[demodulatorArray]);
    RouterWaveguide& wg = routerWaveguides.back();
    
    grus[gru].setWaveguideForPort(gruPort, wg);
    demodulatorArrays[demodulatorArray].routerWaveguide = wg;
    
    return wg;
}

Structure::RouterWaveguide& Structure::addRouterWaveguide(ID::GRU gru1, ::GRU::Port gru1Port, ID::GRU gru2, ::GRU::Port gru2Port) {
    routerWaveguides.emplace_back((int)routerWaveguides.size(), *this, grus[gru1], gru1Port, grus[gru2], gru2Port);
    RouterWaveguide& wg = routerWaveguides.back();
    
    grus[gru1].setWaveguideForPort(gru1Port, wg);
    grus[gru2].setWaveguideForPort(gru2Port, wg);

    return wg;
}

Structure::PDNWaveguide& Structure::addPDNWaveguide(ID::LaserSource laserSource, ID::Splitter sinkSplitter) {
    pdnWaveguides.emplace_back((int)pdnWaveguides.size(), *this);
    PDNWaveguide& wg = pdnWaveguides.back();

    wg.laserSource = laserSources[laserSource];
    wg.sinkSplitter = splitters[sinkSplitter];
    
    laserSources[laserSource].outgoingPDNWaveguide = wg;
    splitters[sinkSplitter].incomingPDNWaveguide = wg;
    
    return wg;
}

Structure::PDNWaveguide& Structure::addPDNWaveguide(ID::Splitter sourceSplitter, ID::Splitter sinkSplitter) {
    pdnWaveguides.emplace_back((int)pdnWaveguides.size(), *this);
    PDNWaveguide& wg = pdnWaveguides.back();

    wg.sourceSplitter = splitters[sourceSplitter];
    wg.sinkSplitter = splitters[sinkSplitter];
    
    if (splitters[sourceSplitter].outgoingPDNWaveguide1) {
        splitters[sourceSplitter].outgoingPDNWaveguide2 = wg;
    }
    else {
        splitters[sourceSplitter].outgoingPDNWaveguide1 = wg;
    }
    
    splitters[sinkSplitter].incomingPDNWaveguide = wg;
    
    return wg;
}

Structure::PDNWaveguide& Structure::addPDNWaveguide(ID::Splitter sourceSplitter, ID::ModulatorArray modulatorArray) {
    pdnWaveguides.emplace_back((int)pdnWaveguides.size(), *this);
    PDNWaveguide& wg = pdnWaveguides.back();

    wg.sourceSplitter = splitters[sourceSplitter];
    wg.modulatorArray = modulatorArrays[modulatorArray];
    
    if (splitters[sourceSplitter].outgoingPDNWaveguide1) {
        splitters[sourceSplitter].outgoingPDNWaveguide2 = wg;
    }
    else {
        splitters[sourceSplitter].outgoingPDNWaveguide1 = wg;
    }
    
    modulatorArrays[modulatorArray].pdnWaveguide = wg;
    
    return wg;
}

