//
//  gru.cpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#include "gru.hpp"

using namespace std;

GRU::Specialized::Config::Corner& GRU::Specialized::Config::corner(GRU::Corner c) {
    switch (c) {
        case GRU::Corner::TopLeft: return cornerTL;
        case GRU::Corner::TopRight: return cornerTR;
        case GRU::Corner::BottomLeft: return cornerBL;
        case GRU::Corner::BottomRight: return cornerBR;
        default: FATAL("Switch statement reached impossible default option");
    }
}

int GRU::Specialized::Config::MRRCount() {
    return corner(GRU::Corner::BottomLeft).hasMRR() + corner(GRU::Corner::BottomRight).hasMRR() +
    corner(GRU::Corner::TopLeft).hasMRR() + corner(GRU::Corner::TopRight).hasMRR();
}

GRU::Specialized::Config GRU::Specialized::Config::empty() {
    Config c;
    c.centerCrossingH = false;
    c.centerCrossingV = false;
    c.cornerTL = Corner::empty();
    c.cornerTR = Corner::empty();
    c.cornerBL = Corner::empty();
    c.cornerBR = Corner::empty();
    return c;
}

bool GRU::Specialized::Config::hasCenterCrossingOnPort(GRU::Port port) {
    if (port == GRU::Port::Left || port == GRU::Port::Right) {
        return centerCrossingH;
    }
    else if (port == GRU::Port::Top || port == GRU::Port::Bottom) {
        return centerCrossingV;
    }
    else {
        FATAL("XXXXXX")
    }
}

bool GRU::Specialized::Config::isEmpty() {
    return !centerCrossingH && !centerCrossingV && cornerTL.isEmpty() && cornerTR.isEmpty() && cornerBL.isEmpty() && cornerBR.isEmpty();
}


GRU::Generic::Usage GRU::Specialized::Usage::genericUsage() {
    return Generic::Usage(horizontal.size() > 0, vertical.size() > 0, std::min((int)cornerTL.size(), 3), std::min((int)cornerTR.size(), 3), std::min((int)cornerBL.size(), 3), std::min((int)cornerBR.size(), 3));
}

my_set<ID::Message>& GRU::Specialized::Usage::setForCorner(GRU::Corner c) {
    switch (c) {
        case GRU::Corner::TopLeft: return cornerTL;
        case GRU::Corner::TopRight: return cornerTR;
        case GRU::Corner::BottomLeft: return cornerBL;
        case GRU::Corner::BottomRight: return cornerBR;
        default: FATAL("Switch statement reached impossible default option");
    }
}

my_set<ID::Message>& GRU::Specialized::Usage::setForPortPair(GRU::Port p1, GRU::Port p2) {
    if ((p1 == GRU::Port::Top && p2 == GRU::Port::Bottom) || (p1 == GRU::Port::Bottom && p2 == GRU::Port::Top)) {
        return vertical;
    }
    else if ((p1 == GRU::Port::Left && p2 == GRU::Port::Right) || (p1 == GRU::Port::Right && p2 == GRU::Port::Left)) {
        return horizontal;
    }
    else if ((p1 == GRU::Port::Top && p2 == GRU::Port::Left) || (p1 == GRU::Port::Left && p2 == GRU::Port::Top)) {
        return cornerTL;
    }
    else if ((p1 == GRU::Port::Top && p2 == GRU::Port::Right) || (p1 == GRU::Port::Right && p2 == GRU::Port::Top)) {
        return cornerTR;
    }
    else if ((p1 == GRU::Port::Bottom && p2 == GRU::Port::Left) || (p1 == GRU::Port::Left && p2 == GRU::Port::Bottom)) {
        return cornerBL;
    }
    else if ((p1 == GRU::Port::Bottom && p2 == GRU::Port::Right) || (p1 == GRU::Port::Right && p2 == GRU::Port::Bottom)) {
        return cornerBR;
    }
    else {
        FATAL("Reached impossible default option");
    }
}

ID::Message GRU::Specialized::Usage::firstMessageOnCorner(GRU::Corner corner) {
    auto& msgSet = setForCorner(corner);
    if (msgSet.size() == 1) {
        return msgSet.begin()->id;
    }
    else if (msgSet.size() == 2) {
        return min(msgSet.begin()->id, next(msgSet.begin())->id);
    }
    else {
        FATAL("An else statement was run which should be impossible to run for corner " << corner << " with usage count " << msgSet.size());
    }
}

ID::Message GRU::Specialized::Usage::secondMessageOnCorner(GRU::Corner corner) {
    auto& msgSet = setForCorner(corner);
    if (msgSet.size() == 2) {
        return max(msgSet.begin()->id, next(msgSet.begin())->id);
    }
    else {
        FATAL("An else statement was run which should be impossible to run for corner " << corner << " with usage count " << msgSet.size());
    }
}

std::vector<GRU::Specialized::Config> GRU::Specialized::Usage::feasibleConfigurations() {
    std::vector<Config> configs = {};
    
    for (auto& genericConfig : genericUsage().supportiveConfigurations()) {
        Config specializedConfig;
        specializedConfig.centerCrossingH = genericConfig.horizontal;
        specializedConfig.centerCrossingV = genericConfig.vertical;
        
        for (auto& corner : GRU::Corner::all) {
            if (genericConfig.corner(corner).isEmpty()) {
                specializedConfig.corner(corner) = Config::Corner::empty();
            }
            else if (genericConfig.corner(corner).hasBend()) {
                specializedConfig.corner(corner) = Config::Corner::bend();
            }
            else if (genericConfig.corner(corner).hasMRRForFirstMessageOnThisCorner()) {
                specializedConfig.corner(corner) = Config::Corner::MRR(firstMessageOnCorner(corner));
            }
            else if (genericConfig.corner(corner).hasMRRForSecondMessageOnThisCorner()) {
                specializedConfig.corner(corner) = Config::Corner::MRR(secondMessageOnCorner(corner));
            }
            else if (genericConfig.corner(corner).hasMRRForFirstMessageOnOppositeCorner()) {
                specializedConfig.corner(corner) = Config::Corner::MRR(firstMessageOnCorner(corner.opposite()));
            }
            else if (genericConfig.corner(corner).hasMRRForSecondMessageOnOppositeCorner()) {
                specializedConfig.corner(corner) = Config::Corner::MRR(secondMessageOnCorner(corner.opposite()));
            }
        }
        
        configs.push_back(specializedConfig);
    }
    
    return configs;
}

