//
//  gru.cpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#include "gru.hpp"

using namespace std;

namespace GRU::Generic {
    static_size_map<Usage, std::vector<Config>, Usage::maxArrayIndexPlusOne> usageToSupportiveConfigsMapping = {};
}


GRU::Generic::Config::Corner& GRU::Generic::Config::corner(GRU::Corner c) {
    switch (c) {
        case GRU::Corner::TopLeft: return cornerTL;
        case GRU::Corner::TopRight: return cornerTR;
        case GRU::Corner::BottomLeft: return cornerBL;
        case GRU::Corner::BottomRight: return cornerBR;
        default: FATAL("Switch statement reached impossible default option");
    }
}

GRU::Generic::Config GRU::Generic::Config::rotateRight() {
    return Config(vertical, horizontal, cornerBL, cornerTL, cornerBR, cornerTR);
}

GRU::Generic::Config GRU::Generic::Config::mirrorOnVerticalAxis() {
    return Config(horizontal, vertical, cornerTR, cornerTL, cornerBR, cornerBL);
}

bool GRU::Generic::Config::isHeuristicallyAbsorbedByConfiguration(Config potentiallyBetterConfig) {
    
    // Heuristic rules:
    // - For each corner, bend is always better than ring
    // - For each message on each corner, ring on this corner is always better than ring on opposite corner
    
    // If going from our current config "*this" to "potentiallyBetterConfig", we find a bend where a ring was (for example), which
    // makes "potentiallyBetterConfig" better, and we don't find the opposite happening anywhere, which would make "potentiallyBetterConfig"
    // worse than "*this", then "*this" is absorbed by "potentiallyBetterConfig"
    
    
    // First rule:
    
    // No corner is made worse when going to "potentiallyBetterConfig"
    for (auto& c : GRU::Corner::all) {
        if (corner(c).hasBend() && potentiallyBetterConfig.corner(c).hasMRRForAMessageOnThisCorner()) {
            return false;
        }
    }
    
    // At least a corner is improved when going to "potentiallyBetterConfig"
    bool improved_1 = false;
    for (auto& c : GRU::Corner::all) {
        if (corner(c).hasMRRForAMessageOnThisCorner() && potentiallyBetterConfig.corner(c).hasBend()) {
            improved_1 = true;
            break;
        }
    }
    
    
    // Second rule:
    
    // Cannot make the first or second message on a corner go from going around the MRR on its corner to going around the MRR on the opposite corner
    for (auto& c : GRU::Corner::all) {
        if ((corner(c).hasMRRForFirstMessageOnThisCorner() && potentiallyBetterConfig.corner(c.opposite()).hasMRRForFirstMessageOnOppositeCorner()) ||
            (corner(c).hasMRRForSecondMessageOnThisCorner() && potentiallyBetterConfig.corner(c.opposite()).hasMRRForSecondMessageOnOppositeCorner())) {
            return false;
        }
    }
    
    // At least one message on one corner must improve by going from opposite MRR to the MRR on its own corner
    bool improved_2 = false;
    for (auto& c : GRU::Corner::all) {
        if ((corner(c.opposite()).hasMRRForFirstMessageOnOppositeCorner() && potentiallyBetterConfig.corner(c).hasMRRForFirstMessageOnThisCorner()) ||
            (corner(c.opposite()).hasMRRForSecondMessageOnOppositeCorner() && potentiallyBetterConfig.corner(c).hasMRRForSecondMessageOnThisCorner())) {
            improved_2 = true;
            break;
        }
    }
    
    return improved_1 || improved_2;
}

bool GRU::Generic::Config::isFeasible() {
    // Cannot have corner bends and center sections
    for (auto& c : GRU::Corner::all) {
        if (corner(c).hasBend() && (horizontal || vertical)) {
            return false;
        }
    }
    
    // Cannot have corner bends on adjacent corners
    for (auto& cornerPair : GRU::Corner::adjacentPairs) {
        if (corner(cornerPair.first).hasBend() && corner(cornerPair.second).hasBend()) {
            return false;
        }
    }
    
    // Cannot have MRRs for opposite messages without both center sections
    for (auto& c : GRU::Corner::all) {
        if (corner(c).hasMRRForAMessageOnOppositeCorner() && !(horizontal && vertical)) {
            return false;
        }
    }
    
    // Cannot have opposite corners both with MRRs for the message on the opposite corner of each
    for (auto& c : GRU::Corner::all) {
        if (corner(c).hasMRRForAMessageOnOppositeCorner() && corner(c.opposite()).hasMRRForAMessageOnOppositeCorner()) {
            return false;
        }
    }
    
    // Cannot have opposite corners both with MRRs for the same message on a corner
    for (auto& c : GRU::Corner::all) {
        if (corner(c).hasMRRForFirstMessageOnThisCorner() && corner(c.opposite()).hasMRRForFirstMessageOnOppositeCorner()) {
            return false;
        }
        if (corner(c).hasMRRForSecondMessageOnThisCorner() && corner(c.opposite()).hasMRRForSecondMessageOnOppositeCorner()) {
            return false;
        }
    }
    
    return true;
}

void GRU::Generic::Config::print() {
    cout << "C  |   " << endl;
    cout << " " << cornerTL.print() << " " << vertical << " " << cornerTR.print() << " " << endl;
    cout << "   |   " << endl;
    cout << "-" << horizontal << "---" << horizontal << "-" << endl;
    cout << "   |   " << endl;
    cout << " " << cornerBL.print() << " " << vertical << " " << cornerBR.print() << " " << endl;
    cout << "   |   " << endl;
    cout << "       " << endl;
}

vector<GRU::Generic::Config> GRU::Generic::Config::generateAllFeasible() {
    // List all possible options for all 6 values
    vector<int> possibleOptions_horizontal = {0, 1};
    vector<int> possibleOptions_vertical = {0, 1};
    vector<int> possibleOptions_corner_tl = {0, 1, 2, 3, 4, 5};
    vector<int> possibleOptions_corner_tr = {0, 1, 2, 3, 4, 5};
    vector<int> possibleOptions_corner_bl = {0, 1, 2, 3, 4, 5};
    vector<int> possibleOptions_corner_br = {0, 1, 2, 3, 4, 5};
    
    vector<Config> allConfigs = {};
    
    // Generate all configs given the possible options and save the feasible ones
    for (auto& h : possibleOptions_horizontal) {
        for (auto& v : possibleOptions_vertical) {
            for (auto& tl : possibleOptions_corner_tl) {
                for (auto& tr : possibleOptions_corner_tr) {
                    for (auto& bl : possibleOptions_corner_bl) {
                        for (auto& br : possibleOptions_corner_br) {
                            Config config = Config(h, v, Corner(tl), Corner(tr), Corner(bl), Corner(br));
                            
                            if (config.isFeasible()) {
                                allConfigs.push_back(config);
                            }
                        }
                    }
                }
            }
        }
    }
    
    return allConfigs;
}

/*vector<GRU::Generic::Config> GRU::Generic::Config::generateAllFeasibleFilteredByEquivalentRotationsAndMirroring() {
    vector<Config> allConfigs = generateAllFeasible();
    
    // Remove all rotations of the original version and all rotations of the mirrored version
    for (int i = 0; i < allConfigs.size(); i++) {
        Config originalConfig = allConfigs[i];
        Config config = allConfigs[i];
        
        vector<Config> toRemove = {};
        
        config = config.rotateRight();
        if (config != originalConfig) { toRemove.push_back(config); }
        config = config.rotateRight();
        if (config != originalConfig) { toRemove.push_back(config); }
        config = config.rotateRight();
        if (config != originalConfig) { toRemove.push_back(config); }
        
        config = config.rotateRight();
        config = config.mirrorOnVerticalAxis();
        if (config != originalConfig) { toRemove.push_back(config); }
        config = config.rotateRight();
        if (config != originalConfig) { toRemove.push_back(config); }
        config = config.rotateRight();
        if (config != originalConfig) { toRemove.push_back(config); }
        config = config.rotateRight();
        if (config != originalConfig) { toRemove.push_back(config); }
        
        allConfigs.erase(remove_if(allConfigs.begin(), allConfigs.end(), [&](const auto& config) { return find(toRemove.begin(), toRemove.end(), config) != toRemove.end(); }), allConfigs.end());
    }
    
    return allConfigs;
}*/

bool GRU::Generic::Config::requiredByUsage(Usage usage) {
    
    if (horizontal) {
        bool required = false;
        
        if (usage.horizontal) {
            required = true;
        }
        else {
            for (auto& c : GRU::Corner::all) {
                if (usage.corner(c) >= 2) {
                    required = true;
                    break;
                }
            }
        }
        
        if (!required) {
            return false;
        }
    }
    
    if (vertical) {
        bool required = false;
        
        if (usage.vertical) {
            required = true;
        }
        else {
            for (auto& c : GRU::Corner::all) {
                if (usage.corner(c) >= 2) {
                    required = true;
                    break;
                }
            }
        }
        
        if (!required) {
            return false;
        }
    }
    
    for (auto& c : GRU::Corner::all) {
        bool required;
        
        if (corner(c).isEmpty()) {
            required = true;
        }
        else if (corner(c).hasBend()) {
            required = usage.corner(c) >= 1;
        }
        else if (corner(c).hasMRRForAMessageOnThisCorner()) {
            required = usage.corner(c) >= 1;
        }
        else if (corner(c).hasMRRForAMessageOnOppositeCorner()) {
            required = usage.corner(c.opposite()) >= 2;
        }
        else {
            FATAL("If-else statement reached impossible default option");
        }
        
        if (!required) {
            return false;
        }
    }
    
    return true;
    
}

string GRU::Generic::Config::Corner::print() {
    if (isEmpty()) {
        return " ";
    }
    else if (hasBend()) {
        return "b";
    }
    else if (hasMRRForFirstMessageOnThisCorner()) {
        return "r";
    }
    else if (hasMRRForSecondMessageOnThisCorner()) {
        return "R";
    }
    else if (hasMRRForFirstMessageOnOppositeCorner()) {
        return "o";
    }
    else if (hasMRRForSecondMessageOnOppositeCorner()) {
        return "O";
    }
    FATAL("If-else statement reached impossible default option");
}


int& GRU::Generic::Usage::corner(GRU::Corner c) {
    switch (c) {
        case GRU::Corner::TopLeft: return cornerTL;
        case GRU::Corner::TopRight: return cornerTR;
        case GRU::Corner::BottomLeft: return cornerBL;
        case GRU::Corner::BottomRight: return cornerBR;
        default: FATAL("Switch statement reached impossible default option");
    }
}

GRU::Generic::Usage GRU::Generic::Usage::rotateRight() {
    return Usage(vertical, horizontal, cornerBL, cornerTL, cornerBR, cornerTR);
}

GRU::Generic::Usage GRU::Generic::Usage::mirrorOnVerticalAxis() {
    return Usage(horizontal, vertical, cornerTR, cornerTL, cornerBR, cornerBL);
}

bool GRU::Generic::Usage::isFeasible() {
    if (cornerTL <= 1 && cornerBR <= 1 && horizontal == 0 && vertical == 0) {
        return true;
    }
    else if (cornerBL <= 1 && cornerTR <= 1 && horizontal == 0 && vertical == 0) {
        return true;
    }
    else if (cornerTL + cornerBR <= 2 && cornerTR + cornerBL <= 2) {
        return true;
    }
    else {
        return false;
    }
}

void GRU::Generic::Usage::print() {
    cout << "U  |   " << endl;
    cout << " " << cornerTL << " " << vertical << " " << cornerTR << " " << endl;
    cout << "   |   " << endl;
    cout << "-" << horizontal << "---" << horizontal << "-" << endl;
    cout << "   |   " << endl;
    cout << " " << cornerBL << " " << vertical << " " << cornerBR << " " << endl;
    cout << "   |   " << endl;
    cout << "       " << endl;
}

vector<GRU::Generic::Usage> GRU::Generic::Usage::generateAllFeasible() {
    // List all possible options for all 6 values
    vector<int> possibleOptions_horizontal = {0, 1};
    vector<int> possibleOptions_vertical = {0, 1};
    vector<int> possibleOptions_corner_tl = {0, 1, 2, 3};
    vector<int> possibleOptions_corner_tr = {0, 1, 2, 3};
    vector<int> possibleOptions_corner_bl = {0, 1, 2, 3};
    vector<int> possibleOptions_corner_br = {0, 1, 2, 3};
    // Note: last value in the list is always x+ (i.e. 1+, 3+)
    
    vector<Usage> allUsageRequirements = {};
    
    // Generate all usage requirements given the possible options and save the feasible ones
    for (auto& h : possibleOptions_horizontal) {
        for (auto& v : possibleOptions_vertical) {
            for (auto& tl : possibleOptions_corner_tl) {
                for (auto& tr : possibleOptions_corner_tr) {
                    for (auto& bl : possibleOptions_corner_bl) {
                        for (auto& br : possibleOptions_corner_br) {
                            Usage ur = Usage(h, v, tl, tr, bl, br);
                            
                            if (ur.isFeasible()) {
                                allUsageRequirements.push_back(ur);
                            }
                        }
                    }
                }
            }
        }
    }
    
    return allUsageRequirements;
}

/*vector<GRU::Generic::Usage> GRU::Generic::Usage::generateAllFeasibleFilteredByEquivalentRotationsAndMirroring() {
    vector<Usage> allConfigs = generateAllFeasible();
    
    // Remove all rotations of the original version and all rotations of the mirrored version
    for (int i = 0; i < allConfigs.size(); i++) {
        Usage originalConfig = allConfigs[i];
        Usage config = allConfigs[i];
        
        vector<Usage> toRemove = {};
        
        config = config.rotateRight();
        if (config != originalConfig) { toRemove.push_back(config); }
        config = config.rotateRight();
        if (config != originalConfig) { toRemove.push_back(config); }
        config = config.rotateRight();
        if (config != originalConfig) { toRemove.push_back(config); }
        
        config = config.rotateRight();
        config = config.mirrorOnVerticalAxis();
        if (config != originalConfig) { toRemove.push_back(config); }
        config = config.rotateRight();
        if (config != originalConfig) { toRemove.push_back(config); }
        config = config.rotateRight();
        if (config != originalConfig) { toRemove.push_back(config); }
        config = config.rotateRight();
        if (config != originalConfig) { toRemove.push_back(config); }
        
        allConfigs.erase(remove_if(allConfigs.begin(), allConfigs.end(), [&](const auto& config) { return find(toRemove.begin(), toRemove.end(), config) != toRemove.end(); }), allConfigs.end());
    }
    
    return allConfigs;
}*/

bool GRU::Generic::Usage::supportedByConfiguration(Config config) {
    
    if (horizontal && !config.horizontal) { return false; }
    if (vertical && !config.vertical) { return false; }
    
    for (auto& c : Corner::all) {
        int msgCount = corner(c);
        bool supported = false;
        
        if (msgCount == 0) {
            supported = true;
        }
        else if (msgCount == 1) {
            supported = config.corner(c).hasBend() || config.corner(c).hasMRRForFirstMessageOnThisCorner() || config.corner(c.opposite()).hasMRRForFirstMessageOnOppositeCorner();
        }
        else if (msgCount == 2) {
            supported = config.corner(c).hasBend() ||
            (config.corner(c).hasMRRForFirstMessageOnThisCorner() && config.corner(c.opposite()).hasMRRForSecondMessageOnOppositeCorner()) ||
            (config.corner(c).hasMRRForSecondMessageOnThisCorner() && config.corner(c.opposite()).hasMRRForFirstMessageOnOppositeCorner());
        }
        else if (msgCount == 3) {
            supported = config.corner(c).hasBend();
        }
        else {
            FATAL("If-else statement reached impossible default option");
        }
        
        if (!supported) {
            return false;
        }
    }
    
    return true;
}

std::vector<GRU::Generic::Config> GRU::Generic::Usage::supportiveConfigurations() {
    return usageToSupportiveConfigsMapping.get(*this);
}

int GRU::Generic::Usage::arrayIndex() const {
    return horizontal << 9 | vertical << 8 | cornerTL << 6 | cornerTR << 4 | cornerBL << 2 | cornerBR << 0;
}

void GRU::Generic::Config::countFeasible() {
    vector<Config> usedConfigs = {};
    
    auto cornersAlmostEqual = [&] (GRU::Generic::Config::Corner c1, GRU::Generic::Config::Corner c2) -> bool {
        return (c1.isEmpty() && c2.isEmpty()) || (c1.hasBend() && c2.hasBend()) || (c1.hasMRR() && c2.hasMRR());
    };
    
    for (auto& usage : Usage::generateAllFeasible()) {
        for (auto config : usageToSupportiveConfigsMapping.get(usage)) {
            
            bool found = false;
            for (auto c : usedConfigs) {
                
                if (c.horizontal == config.horizontal && c.vertical == config.vertical &&
                    cornersAlmostEqual(c.cornerTL, config.cornerTL) &&
                    cornersAlmostEqual(c.cornerTR, config.cornerTR) &&
                    cornersAlmostEqual(c.cornerBL, config.cornerBL) &&
                    cornersAlmostEqual(c.cornerBR, config.cornerBR)) {
                    
                    found = true;
                    break;
                }
            }
            
            if (!found) {
                usedConfigs.push_back(config);
            }
        }
    }
    
    cout << "Feasible config count: " << usedConfigs.size() << endl;
    
    for (auto c : usedConfigs) {
        c.print();
    }
}


void GRU::Generic::precalculateUsageToSupportiveConfigsMapping() {
    vector<Usage> allUsageReqs = Usage::generateAllFeasible();
    vector<Config> allConfigs = Config::generateAllFeasible();
    
    for (auto& usage : allUsageReqs) {
        vector<Config> possibilities = {};
        
        // List all sufficient and minimal configurations for each requirement
        for (auto& config : allConfigs) {
            if (usage.supportedByConfiguration(config) && config.requiredByUsage(usage)) {
                possibilities.push_back(config);
            }
        }
        
        // Remove clearly worse configurations
        optional<Config> configToRemove;
        do {
            configToRemove = nullopt;
            
            for (auto& c1 : possibilities) {
                for (auto& c2 : possibilities) {
                    if (c1.isHeuristicallyAbsorbedByConfiguration(c2)) {
                        configToRemove = c1;
                        
//                        cout << "--------" << endl;
//                        cout << "Configuration:" << endl;
//                        c1.print();
//                        cout << "is heuristically absorbed by:" << endl;
//                        c2.print();
//                        cout << "--------" << endl;
                        
                        break;
                    }
                }
                if (configToRemove.has_value()) { break; }
            }
            
            if (configToRemove.has_value()) {
                possibilities.erase(find(possibilities.begin(), possibilities.end(), configToRemove.value()));
            }
        } while (configToRemove.has_value());
        
        usageToSupportiveConfigsMapping.set(usage, possibilities);
        
        // Debug
        if (possibilities.empty()) {
            FATAL("PROBLEM!");
        }
        
        // Print
//        usage.print();
//        for (auto& config : possibilities) {
//            config.print();
//        }
//        cout << "-------------------------------------" << endl;
    }
}



