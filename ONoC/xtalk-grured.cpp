//
//  ONoC-Optimizer.cpp
//  psion-sa
//
//  Created by Alexandre on 31/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "xtalk.hpp"

using namespace std;

const string Xtalk::GRUReducer::varName_matrix = "lambda_matrix";
const string Xtalk::GRUReducer::varName_ringWl_TL = "lambda_topLeft";
const string Xtalk::GRUReducer::varName_ringWl_TR = "lambda_topRight";
const string Xtalk::GRUReducer::varName_ringWl_BL = "lambda_bottomLeft";
const string Xtalk::GRUReducer::varName_ringWl_BR = "lambda_bottomRight";

my_map<Xtalk::TransferMatrix::Type, my_map<Xtalk::GRUReducer::GRUConfigBasic, Xtalk::GRUReducer::SimplifiedSymbMatrix>> Xtalk::GRUReducer::precalculatedMatrices;

void Xtalk::GRUReducer::precalculateReducedGRUMatrices(TechParams techParams, bool useLongFunctionNames) {
    vector<TransferMatrix::Type> matrixTypes = {TransferMatrix::Type::SignalOnly, TransferMatrix::Type::FirstOrderNoise, TransferMatrix::Type::InfiniteOrderNoise};
    auto allFeasibleConfigs = GRUConfigBasic::allFeasible();
    
    for (auto& type : matrixTypes) {
        for (auto& config : allFeasibleConfigs) {
            auto fullMatrix = fullSymbolicMatrixForConfig(config, type, techParams, useLongFunctionNames);
            auto simplifiedMatrix = simplifyFullSymbolicMatrix(fullMatrix);
            
            //cout << "--------------" << endl;
            //cout << "type = " << type.rawValue() << endl;
            //config.print();
            //simplifiedMatrix.print();
            
            precalculatedMatrices[type][config] = simplifiedMatrix;
        }
    }
}

Xtalk::GRUReducer::FullSymbMatrix Xtalk::GRUReducer::fullSymbolicMatrixForConfig(GRUConfigBasic config, TransferMatrix::Type matrixType, TechParams techParams, bool useLongFunctionNames) {
    
    // Get all loss and crosstalk parameters
    double bendLossFactor = Xtalk::dbToFactor(-techParams.loss.bending);
    double dropLossFactor = Xtalk::dbToFactor(-techParams.loss.drop);
    double crossLossFactor = Xtalk::dbToFactor(-techParams.loss.crossing);
    double throughLossFactor = Xtalk::dbToFactor(-techParams.loss.through);
    
    double crossingSideSpillXtalkFactor = Xtalk::dbToFactor(-techParams.xtalk.crossingSideSpill);
    double crossingBackReflectionXtalkFactor = Xtalk::dbToFactor(-techParams.xtalk.crossingBackReflection);
    double ringOnStateSpillXtalkFactor = Xtalk::dbToFactor(-techParams.xtalk.ringOnStateSpill);
    double ringOffStateDropXtalkFactor = Xtalk::dbToFactor(-techParams.xtalk.ringOffStateDrop);
    double opticalTerminatorBackReflectionXtalkFactor = Xtalk::dbToFactor(-techParams.xtalk.opticalTerminatorBackReflection);
    
    // Define symbolic matrix
    Symbolic::Matrix<fullMatrixSize, fullMatrixSize> fullMatrix;
    
    auto addCoeff = [&](Vertex from, Vertex to, Symbolic::ExprPtr value) {
        int columnIndex = from.fullMatrixIndex();
        int rowIndex = to.fullMatrixIndex();
        fullMatrix.v(rowIndex, columnIndex) = fullMatrix.v(rowIndex, columnIndex) + value;
    };
    
    // Define symbolic variables
    Symbolic::Variable matrixWl (varName_matrix);
    
    static_size_map<GRU::Corner, Symbolic::Variable, 4> ringWls;
    ringWls.set(GRU::Corner::TopLeft, Symbolic::Variable(varName_ringWl_TL));
    ringWls.set(GRU::Corner::TopRight, Symbolic::Variable(varName_ringWl_TR));
    ringWls.set(GRU::Corner::BottomLeft, Symbolic::Variable(varName_ringWl_BL));
    ringWls.set(GRU::Corner::BottomRight, Symbolic::Variable(varName_ringWl_BR));
    
    // Fill the matrix with zeros
    for (int i = 0; i < fullMatrixSize; i++) {
        for (int j = 0; j < fullMatrixSize; j++) {
            fullMatrix.v(i,j) = Symbolic::z();
        }
    }
    
    auto longFunctionNameSwitch = [&] (string description) -> string { return useLongFunctionNames ? description : "f"; };
    auto& fd = longFunctionNameSwitch;
    
    // Populate matrix values
    for (auto& port : GRU::Port::all) {
        
        // Define relevant GRU config data
        auto corner1 = port.adjacentCorners().first;
        auto corner1Var = ringWls.get(corner1);
        bool corner1HasRing = config.rings.contains(corner1);
        bool corner1HasBend = config.bends.contains(corner1);

        auto corner2 = port.adjacentCorners().second;
        auto corner2Var = ringWls.get(corner2);
        bool corner2HasRing = config.rings.contains(corner2);
        bool corner2HasBend = config.bends.contains(corner2);
        
        bool hasCenterConnection = config.hasCenterConnection(port);
        bool hasCenterCrossing = config.hasCenterCrossing(port);
        bool hasWaveguideTerminator = config.hasWaveguideTerminator(port);
        
        // Define loss path
        auto setLossPath = [&] (PowerType startAndEndVerticesPowerType) {
            string s = (startAndEndVerticesPowerType == PowerType::Signal ? "signal" : "noise");
            
            /* Outer compound vertex, direction towards center */ {
                Vertex from = Vertex::fullMatrix(port, false, startAndEndVerticesPowerType, true);
                
                /* Going to inner in front, direction towards center */ {
                    Vertex to = Vertex::fullMatrix(port, true, startAndEndVerticesPowerType, true);
                    
                    if (!corner1HasRing && !corner2HasRing) {
                        addCoeff(from, to, Symbolic::c(1));
                    }
                    else {
                        double coeff = 1;
                        if (corner1HasRing) { coeff *= throughLossFactor; }
                        if (corner2HasRing) { coeff *= throughLossFactor; }
                        
                        addCoeff(from, to, Symbolic::f([=] (auto& sl) {
                            if (corner1HasRing && sl.at(corner1Var) == sl.at(matrixWl)) { return 0.0; }
                            if (corner2HasRing && sl.at(corner2Var) == sl.at(matrixWl)) { return 0.0; }
                            return coeff;
                        }, fd("[a; type: loss; start: " + s + "; port: " + port.name() + "; path: outer to inner; reason: through if != wl]")));
                    }
                }
                
                /* Going to outer side 1, direction away from center */ {
                    Vertex to = Vertex::fullMatrix(port.turningAroundCorner(corner1), false, startAndEndVerticesPowerType, false);
                    
                    if (corner1HasRing) {
                        addCoeff(from, to, Symbolic::f([=] (auto& sl) {
                            if (sl.at(corner1Var) == sl.at(matrixWl)) { return dropLossFactor; }
                            return 0.0;
                        }, fd("[b; type: loss; start: " + s + "; port: " + port.name() + "; path: outer to outer side 1; reason: drop if == wl]")));
                    }
                }
                
                /* Going to outer side 2, direction away from center */ {
                    Vertex to = Vertex::fullMatrix(port.turningAroundCorner(corner2), false, startAndEndVerticesPowerType, false);
                    
                    if (corner2HasRing) {
                        addCoeff(from, to, Symbolic::f([=] (auto& sl) {
                            if (sl.at(corner2Var) == sl.at(matrixWl)) { return dropLossFactor; }
                            return 0.0;
                        }, fd("[c; type: loss; start: " + s + "; port: " + port.name() + "; path: outer to outer side 2; reason: drop if == wl]")));
                    }
                }
            }
            
            /* Outer compound vertex, direction away from center */ {
                Vertex from = Vertex::fullMatrix(port, false, startAndEndVerticesPowerType, false);

                // None
            }
            
            /* Inner compound vertex, direction towards center */ {
                Vertex from = Vertex::fullMatrix(port, true, startAndEndVerticesPowerType, true);
                
                /* Going to inner in front, direction away from center */ {
                    Vertex to = Vertex::fullMatrix(port.opposite(), true, startAndEndVerticesPowerType, false);
                    
                    if (hasCenterConnection) {
                        if (hasCenterCrossing) {
                            addCoeff(from, to, Symbolic::c(crossLossFactor));
                        }
                        else {
                            addCoeff(from, to, Symbolic::c(1));
                        }
                    }
                }
                
                /* Going to inner side 1, direction away from center */ {
                    Vertex to = Vertex::fullMatrix(port.turningAroundCorner(corner1), true, startAndEndVerticesPowerType, false);
                    
                    if (corner1HasBend) {
                        addCoeff(from, to, Symbolic::c(bendLossFactor));
                    }
                }
                
                /* Going to inner side 2, direction away from center */ {
                    Vertex to = Vertex::fullMatrix(port.turningAroundCorner(corner2), true, startAndEndVerticesPowerType, false);
                    
                    if (corner2HasBend) {
                        addCoeff(from, to, Symbolic::c(bendLossFactor));
                    }
                }
                
                /* Going to same inner, direction away from center */ {
                    Vertex to = Vertex::fullMatrix(port, true, startAndEndVerticesPowerType, false);

                    // None
                }
            }
            
            /* Inner compound vertex, direction away from center */ {
                Vertex from = Vertex::fullMatrix(port, true, startAndEndVerticesPowerType, false);
                
                /* Going to outer, direction away from center */ {
                    Vertex to = Vertex::fullMatrix(port, false, startAndEndVerticesPowerType, false);
                    
                    if (!corner1HasRing && !corner2HasRing) {
                        addCoeff(from, to, Symbolic::c(1));
                    }
                    else {
                        double coeff = 1;
                        if (corner1HasRing) { coeff *= throughLossFactor; }
                        if (corner2HasRing) { coeff *= throughLossFactor; }
                        
                        addCoeff(from, to, Symbolic::f([=] (auto& sl) {
                            if (corner1HasRing && sl.at(corner1Var) == sl.at(matrixWl)) { return 0.0; }
                            if (corner2HasRing && sl.at(corner2Var) == sl.at(matrixWl)) { return 0.0; }
                            return coeff;
                        }, fd("[d; type: loss; start: " + s + "; port: " + port.name() + "; path: inner to outer; reason: through if != wl]")));
                    }
                }
                
                /* Going to inner side 1, direction towards center */ {
                    Vertex to = Vertex::fullMatrix(port.turningAroundCorner(corner1), true, startAndEndVerticesPowerType, true);
                    
                    if (corner1HasRing) {
                        addCoeff(from, to, Symbolic::f([=] (auto& sl) {
                            if (sl.at(corner1Var) == sl.at(matrixWl)) { return dropLossFactor; }
                            return 0.0;
                        }, fd("[e; type: loss; start: " + s + "; port: " + port.name() + "; path: inner to inner side 1; reason: drop if == wl]")));
                    }
                }
                
                /* Going to inner side 2, direction towards center */ {
                    Vertex to = Vertex::fullMatrix(port.turningAroundCorner(corner2), true, startAndEndVerticesPowerType, true);
                    
                    if (corner2HasRing) {
                        addCoeff(from, to, Symbolic::f([=] (auto& sl) {
                            if (sl.at(corner2Var) == sl.at(matrixWl)) { return dropLossFactor; }
                            return 0.0;
                        }, fd("[f; type: loss; start: " + s + "; port: " + port.name() + "; path: inner to inner side 2; reason: drop if == wl]")));
                    }
                }
            }
        };
        
        // Define xtalk path
        auto setXtalkPath = [&] (PowerType startVertexPowerType) {
            string s = (startVertexPowerType == PowerType::Signal ? "signal" : "noise");
            
            /* Outer compound vertex, direction towards center */ {
                Vertex from = Vertex::fullMatrix(port, false, startVertexPowerType, true);
                
                /* Going to inner in front, direction towards center */ {
                    Vertex to = Vertex::fullMatrix(port, true, PowerType::Noise, true);
                    
                    if (corner1HasRing || corner2HasRing) {
                        addCoeff(from, to, Symbolic::f([=] (auto& sl) {
                            if (corner1HasRing && sl.at(corner1Var) == sl.at(matrixWl)) { return ringOnStateSpillXtalkFactor; }
                            if (corner2HasRing && sl.at(corner2Var) == sl.at(matrixWl)) { return ringOnStateSpillXtalkFactor; }
                            return 0.0;
                        }, fd("[g; type: noise; start: " + s + "; port: " + port.name() + "; path: outer to inner; reason: mrr on state spill if == wl]")));
                    }
                }
                
                /* Going to outer side 1, direction away from center */ {
                    Vertex to = Vertex::fullMatrix(port.turningAroundCorner(corner1), false, PowerType::Noise, false);
                    
                    if (corner1HasRing) {
                        addCoeff(from, to, Symbolic::f([=] (auto& sl) {
                            if (sl.at(corner1Var) != sl.at(matrixWl)) { return ringOffStateDropXtalkFactor; }
                            return 0.0;
                        }, fd("[h; type: noise; start: " + s + "; port: " + port.name() + "; path: outer to outer side 1; reason: mrr off state drop if != wl]")));
                    }
                }
                
                /* Going to outer side 2, direction away from center */ {
                    Vertex to = Vertex::fullMatrix(port.turningAroundCorner(corner2), false, PowerType::Noise, false);
                    
                    if (corner2HasRing) {
                        addCoeff(from, to, Symbolic::f([=] (auto& sl) {
                            if (sl.at(corner2Var) != sl.at(matrixWl)) { return ringOffStateDropXtalkFactor; }
                            return 0.0;
                        }, fd("[i; type: noise; start: " + s + "; port: " + port.name() + "; path: outer to outer side 2; reason: mrr off state drop if != wl]")));
                    }
                }
            }
            
            /* Outer compound vertex, direction away from center */ {
                Vertex from = Vertex::fullMatrix(port, false, startVertexPowerType, false);
                
                // None
            }
                        
            /* Inner compound vertex, direction towards center */ {
                Vertex from = Vertex::fullMatrix(port, true, startVertexPowerType, true);
                
                /* Going to inner in front, direction away from center */ {
                    Vertex to = Vertex::fullMatrix(port.opposite(), true, PowerType::Noise, false);
                    
                    // None
                }
                
                /* Going to inner side 1, direction away from center */ {
                    Vertex to = Vertex::fullMatrix(port.turningAroundCorner(corner1), true, PowerType::Noise, false);
                    
                    if (hasCenterConnection && hasCenterCrossing) {
                        addCoeff(from, to, Symbolic::c(crossingSideSpillXtalkFactor));
                    }
                }
                
                /* Going to inner side 2, direction away from center */ {
                    Vertex to = Vertex::fullMatrix(port.turningAroundCorner(corner2), true, PowerType::Noise, false);
                    
                    if (hasCenterConnection && hasCenterCrossing) {
                        addCoeff(from, to, Symbolic::c(crossingSideSpillXtalkFactor));
                    }
                }
                
                /* Going to same inner, direction away from center */ {
                    Vertex to = Vertex::fullMatrix(port, true, PowerType::Noise, false);
                    
                    if (hasCenterConnection && hasCenterCrossing) {
                        addCoeff(from, to, Symbolic::c(crossingBackReflectionXtalkFactor));
                    }
                    else if (hasWaveguideTerminator) {
                        addCoeff(from, to, Symbolic::c(opticalTerminatorBackReflectionXtalkFactor));
                    }
                }
            }
                        
            /* Inner compound vertex, direction away from center */ {
                Vertex from = Vertex::fullMatrix(port, true, startVertexPowerType, false);
                
                /* Going to outer, direction away from center */ {
                    Vertex to = Vertex::fullMatrix(port, false, PowerType::Noise, false);
                    
                    if (corner1HasRing || corner2HasRing) {
                        addCoeff(from, to, Symbolic::f([=] (auto& sl) {
                            if (corner1HasRing && sl.at(corner1Var) == sl.at(matrixWl)) { return ringOnStateSpillXtalkFactor; }
                            if (corner2HasRing && sl.at(corner2Var) == sl.at(matrixWl)) { return ringOnStateSpillXtalkFactor; }
                            return 0.0;
                        }, fd("[j; type: noise; start: " + s + "; port: " + port.name() + "; path: inner to outer; reason: mrr on state spill if == wl]")));
                    }
                }
                
                /* Going to inner side 1, direction towards center */ {
                    Vertex to = Vertex::fullMatrix(port.turningAroundCorner(corner1), true, PowerType::Noise, true);
                    
                    if (corner1HasRing) {
                        addCoeff(from, to, Symbolic::f([=] (auto& sl) {
                            if (sl.at(corner1Var) != sl.at(matrixWl)) { return ringOffStateDropXtalkFactor; }
                            return 0.0;
                        }, fd("[k; type: noise; start: " + s + "; port: " + port.name() + "; path: inner to inner side 1; reason: mrr off state drop if != wl]")));
                    }
                }
                
                /* Going to inner side 2, direction towards center */ {
                    Vertex to = Vertex::fullMatrix(port.turningAroundCorner(corner2), true, PowerType::Noise, true);
                    
                    if (corner2HasRing) {
                        addCoeff(from, to, Symbolic::f([=] (auto& sl) {
                            if (sl.at(corner2Var) != sl.at(matrixWl)) { return ringOffStateDropXtalkFactor; }
                            return 0.0;
                        }, fd("[l; type: noise; start: " + s + "; port: " + port.name() + "; path: inner to inner side 2; reason: mrr off state drop if != wl]")));
                    }
                }
            }
        };
        
        // Fill in the signal->loss->signal values
        if (1) {
            setLossPath(PowerType::Signal);
        }
        
        // Fill in the signal->xtalk->noise values
        if (matrixType.hasNoise()) {
            setXtalkPath(PowerType::Signal);
        }
        
        // Fill in the noise->loss->noise values
        if (matrixType.hasNoise()) {
            setLossPath(PowerType::Noise);
        }
        
        // Fill in the noise->xtalk->noise values
        if (matrixType == TransferMatrix::Type::InfiniteOrderNoise) {
            setXtalkPath(PowerType::Noise);
        }
    }
    
    return fullMatrix;
}

Xtalk::GRUReducer::SimplifiedSymbMatrix Xtalk::GRUReducer::simplifyFullSymbolicMatrix(FullSymbMatrix fullMatrix) {
    
    // Simplify full matrix (only the inner GRU vertices)
    for (auto& port : GRU::Port::all) {
        for (int pt = 0; pt < 2; pt++) {
            for (int ditc = 0; ditc < 2; ditc++) {
                PowerType powerType = (pt == 0) ? PowerType::Signal : PowerType::Noise;
                bool directionIsTowardsCenter = (ditc == 0) ? true : false;
                
                // Get vertex
                Vertex vertexToEliminate = Vertex::fullMatrix(port, true, powerType, directionIsTowardsCenter);
                
                // Get vertex indices
                int rowIndex = vertexToEliminate.fullMatrixIndex();
                int columnIndex = vertexToEliminate.fullMatrixIndex();
                
                // Perform elimination calculations
                for (int i = 0; i < fullMatrixSize; i++) {
                    if (i == rowIndex) { continue; }
                    
                    for (int j = 0; j < fullMatrixSize; j++) {
                        if (j == columnIndex) { continue; }
                        
                        fullMatrix.v(i,j) = fullMatrix.v(i,j) + fullMatrix.v(i,columnIndex) * fullMatrix.v(rowIndex,j) / (1 - fullMatrix.v(rowIndex,columnIndex));
                    }
                }
                
                // Set vertex row to zeros
                for (int j = 0; j < fullMatrixSize; j++) {
                    fullMatrix.v(rowIndex,j) = Symbolic::z();
                }
                
                // Set vertex column to zeros
                for (int i = 0; i < fullMatrixSize; i++) {
                    fullMatrix.v(i,columnIndex) = Symbolic::z();
                }
            }
        }
    }
    
    // Create new simplified matrix
    Symbolic::Matrix<simplifiedMatrixSize, simplifiedMatrixSize> simplifiedMatrix;
    
    // Get all outer vertices
    vector<Vertex> outerVertices = {};
    for (auto& port : GRU::Port::all) {
        for (int pt = 0; pt < 2; pt++) {
            for (int ditc = 0; ditc < 2; ditc++) {
                PowerType powerType = (pt == 0) ? PowerType::Signal : PowerType::Noise;
                bool directionIsTowardsCenter = (ditc == 0) ? true : false;
                
                outerVertices.push_back(Vertex::fullMatrix(port, false, powerType, directionIsTowardsCenter));
            }
        }
    }
    
    // Simplify & copy coeffs between outer vertices to simplified matrix
    for (auto& from : outerVertices) {
        for (auto& to : outerVertices) {
            Symbolic::ExprPtr expr = fullMatrix.v(to.fullMatrixIndex(), from.fullMatrixIndex());
            expr->simplify();
            
            simplifiedMatrix.v(to.simplifiedMatrixIndex(), from.simplifiedMatrixIndex()) = expr;
        }
    }
    
    return simplifiedMatrix;
}

Symbolic::SubstitutionList Xtalk::GRUReducer::wavelengthSubList(Wavelength matrixWl, optional<Wavelength> topLeftWl, optional<Wavelength> topRightWl, optional<Wavelength> bottomLeftWl, optional<Wavelength> bottomRightWl) {
    Symbolic::SubstitutionList sl = {};
    
    sl.insert({varName_matrix, matrixWl});
    if (topLeftWl.has_value()) { sl.insert({varName_ringWl_TL, topLeftWl.value()}); }
    if (topRightWl.has_value()) { sl.insert({varName_ringWl_TR, topRightWl.value()}); }
    if (bottomLeftWl.has_value()) { sl.insert({varName_ringWl_BL, bottomLeftWl.value()}); }
    if (bottomRightWl.has_value()) { sl.insert({varName_ringWl_BR, bottomRightWl.value()}); }
    
    return sl;
}

double Xtalk::GRUReducer::evaluateFactor(GRUConfigBasic& config, TransferMatrix::Type matrixType, Xtalk::GRUReducer::Vertex from, Xtalk::GRUReducer::Vertex to, Symbolic::SubstitutionList& wlValues) {
    return precalculatedMatrices[matrixType][config].v(to.simplifiedMatrixIndex(), from.simplifiedMatrixIndex())->eval(wlValues);
}


vector<Xtalk::GRUReducer::GRUConfigBasic> Xtalk::GRUReducer::GRUConfigBasic::allFeasible() {
    unordered_set<GRUConfigBasic> allSet = {};
    
    for (auto config : GRU::Generic::Config::generateAllFeasible()) {
        allSet.insert(GRUConfigBasic::from(config));
    }
    
    return vector<GRUConfigBasic>(allSet.begin(), allSet.end());
}

void Xtalk::GRUReducer::GRUConfigBasic::print() {
    auto printCorner = [&](GRU::Corner c){
        if (rings.contains(c)) {
            return "r";
        }
        else if (bends.contains(c)) {
            return "b";
        }
        else {
            return " ";
        }
    };
    
    cout << "C  |   " << endl;
    cout << " " << printCorner(GRU::Corner::TopLeft) << " " << vertical << " " << printCorner(GRU::Corner::TopRight) << " " << endl;
    cout << "   |   " << endl;
    cout << "-" << horizontal << "---" << horizontal << "-" << endl;
    cout << "   |   " << endl;
    cout << " " << printCorner(GRU::Corner::BottomLeft) << " " << vertical << " " << printCorner(GRU::Corner::BottomRight) << " " << endl;
    cout << "   |   " << endl;
    cout << "       " << endl;
}

bool Xtalk::GRUReducer::GRUConfigBasic::hasOuterConnection(GRU::Port port) {
    if (rings.contains(port.adjacentCorners().first)) { return true; }
    if (rings.contains(port.adjacentCorners().second)) { return true; }
    if (bends.contains(port.adjacentCorners().first)) { return true; }
    if (bends.contains(port.adjacentCorners().second)) { return true; }
    
    if ((port == GRU::Port::Left || port == GRU::Port::Right) && horizontal) { return true; }
    if ((port == GRU::Port::Top || port == GRU::Port::Bottom) && vertical) { return true; }
    
    return false;
}

bool Xtalk::GRUReducer::GRUConfigBasic::hasCenterConnection(GRU::Port port) {
    if (port == GRU::Port::Top || port == GRU::Port::Bottom) {
        return vertical;
    }
    else {
        return horizontal;
    }
}

bool Xtalk::GRUReducer::GRUConfigBasic::hasCenterCrossing(GRU::Port port) {
    if (port == GRU::Port::Top || port == GRU::Port::Bottom) {
        return horizontal;
    }
    else {
        return vertical;
    }
}

bool Xtalk::GRUReducer::GRUConfigBasic::hasWaveguideTerminator(GRU::Port port) {
    auto c1 = port.adjacentCorners().first;
    auto c2 = port.adjacentCorners().second;
    
    return (rings.contains(c1) || rings.contains(c2)) && !bends.contains(c1) && !bends.contains(c2) && !hasCenterConnection(port);
}

Xtalk::GRUReducer::GRUConfigBasic Xtalk::GRUReducer::GRUConfigBasic::from(GRU::Generic::Config config) {
    GRUConfigBasic configBasic;
    configBasic.horizontal = config.horizontal;
    configBasic.vertical = config.vertical;
    
    for (auto& corner : GRU::Corner::all) {
        if (config.corner(corner).hasMRR()) { configBasic.rings.insert(corner); }
        if (config.corner(corner).hasBend()) { configBasic.bends.insert(corner); }
    }
    
    return configBasic;
}

Xtalk::GRUReducer::GRUConfigBasic Xtalk::GRUReducer::GRUConfigBasic::from(GRU::Specialized::Config config) {
    GRUConfigBasic configBasic;
    configBasic.horizontal = config.centerCrossingH;
    configBasic.vertical = config.centerCrossingV;
    
    for (auto& corner : GRU::Corner::all) {
        if (config.corner(corner).hasMRR()) { configBasic.rings.insert(corner); }
        if (config.corner(corner).hasBend()) { configBasic.bends.insert(corner); }
    }
    
    return configBasic;
}

int Xtalk::GRUReducer::GRUConfigBasic::hash() const {
    int hash = vertical << 1 | horizontal << 0;
    
    int i = 2;
    for (auto& corner : GRU::Corner::all) {
        hash |= rings.contains(corner) << i;
        i++;
    }
    for (auto& corner : GRU::Corner::all) {
        hash |= bends.contains(corner) << i;
        i++;
    }
    
    return hash;
}


int Xtalk::GRUReducer::Vertex::fullMatrixIndex() {
    int portIndex = gruPort.arrayIndex();
    int locIndex = (locationIsInner == true);
    int powerIndex = (powerType == PowerType::Noise);
    int dirIndex = (directionIsTowardsCenter == true);
    
    return portIndex << 3 | locIndex << 2 | powerIndex << 1 | dirIndex << 0;
}

int Xtalk::GRUReducer::Vertex::simplifiedMatrixIndex() {
    if (locationIsInner) {
        FATAL("Calling simplifiedMatrixIndex for a vertex that does not exist in a simplified matrix");
    }
    
    int portIndex = gruPort.arrayIndex();
    //int locIndex = (locationIsInner == true);
    int powerIndex = (powerType == PowerType::Noise);
    int dirIndex = (directionIsTowardsCenter == true);
    
    return portIndex << 2 | powerIndex << 1 | dirIndex << 0;
}


