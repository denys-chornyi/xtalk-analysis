//
//  ONoC-Optimizer.cpp
//  psion-sa
//
//  Created by Alexandre on 31/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "xtalk.hpp"
#include "svg.hpp"
#include <vector>
#include <fstream>

using namespace std;

void
Xtalk::calculate(StructurePtr structure, SolutionPtr solution, TransferMatrix::Type matrixType,
                 string totalsResultFile, string resultsFile) {

    using ChosenSolver = Xtalk::Solver::BiCGSTAB;
    auto ordering = Xtalk::VertexOrdering::CuthillMcKee(structure);

    TechParams techParams = solution->techParams;
    
    double totalInputPower = 0;
    double totalOutputSignalPower = 0;
    double totalOutputNoisePower = 0;
    
    
    // TODO: this will probably be available in the solution struct, but for now it's here since solution.cpp is incomplete
    auto messagesPerWavelength = fixed_size_map<Wavelength, vector<Structure::MessageRef>>(structure->maxWavelengthCount(), {});
    for (auto& msg : solution->messages) {
        messagesPerWavelength.get(msg.wavelength().value()).push_back((*structure)[msg]);
    }
    
    
    // Build matrices
    auto matrices = vector<Xtalk::TransferMatrix>(); // TODO: Should be fixed_size_map, but problems with move constructors & operators
    for (Wavelength wl = 0; wl < structure->maxWavelengthCount(); wl++) {
        matrices.emplace_back(Xtalk::TransferMatrix(matrixType, structure, techParams, ordering, wl));
        
        if (solution->usedWavelengths().wavelengthIsUsed(wl)) {
            matrices[wl].build(solution);
            cout << matrices[wl].size() << endl;
            
            //cout << "Built matrix wl = " << wl << " #NZ = " << matrices[wl].matrix.m.nonZeros() << endl;
            //matrices[wl].matrix.saveToMatlab("transferMatrix_" + to_string(wl) + ".txt");
        }
    }
    
    // Prepare solvers
    auto solvers = vector<ChosenSolver>(structure->maxWavelengthCount()); // TODO: Should be fixed_size_map, but problems with move constructors & operators
    for (Wavelength wl = 0; wl < structure->maxWavelengthCount(); wl++) {
        if (solution->usedWavelengths().wavelengthIsUsed(wl)) {
            solvers[wl].prepare(matrices[wl].matrix);
        }
    }
    
    // Calculate insertion loss
    auto messageIloss = fixed_size_map<Structure::MessageRef, double>(structure->messages.size());
    for (Wavelength wl : solution->usedWavelengths().set()) {
        //cout << "Calculating iloss for wl = " << wl << endl;
        
        auto b = Xtalk::Vector(matrices[wl].size());
        for (auto& msg : messagesPerWavelength.get(wl)) {
            b.setValue(ordering.modulatorIndex(msg->modulatorArrays[0], matrixType, Xtalk::PowerType::Signal), 1);
        }
        
        Timing::start();
        auto x = solvers[wl].solve(b);
        Timing::end("solving");
        
        for (auto& msg : messagesPerWavelength.get(wl)) {                        
            double iloss = -Xtalk::factorTodB(x.getValue(ordering.demodulatorIndex(msg->demodulatorArrays[0], matrixType, Xtalk::PowerType::Signal)));
            messageIloss.set(msg, iloss);
        }
        
        //b.saveToMatlab("bVector_iloss_" + to_string(wl) + ".txt");
        //x.saveToMatlab("xVector_iloss_" + to_string(wl) + ".txt");
    }
    
    // Calculate noise per wavelength
    auto resultsByWavelength = ResultsMat((int)structure->routerWaveguides.size() * matrixType.vertexCountPerCompoundVertex(), structure->maxWavelengthCount());
    for (Wavelength wl : solution->usedWavelengths().set()) {
        //cout << "Calculating noise for wl = " << wl << endl;
        
        auto b = Xtalk::Vector(matrices[wl].size());
        for (auto& msg : messagesPerWavelength.get(wl)) {
            double inputPower = pow(10, (messageIloss.get(msg) + techParams.other.receiverSensitivity) / 10);
            b.setValue(ordering.modulatorIndex(msg->modulatorArrays[0], matrixType, Xtalk::PowerType::Signal), inputPower);
        }
        
        Timing::start();
        auto x = solvers[wl].solve(b);
        Timing::end("solving");

        resultsByWavelength.col(wl) = x.v;
        
        //b.saveToMatlab("bVector_noise_" + to_string(wl) + ".txt");
        //x.saveToMatlab("xVector_noise_" + to_string(wl) + ".txt");
    }
    
    // Calculate noise per message
    auto resultsByMessage = ResultsMat((int)structure->routerWaveguides.size() * matrixType.vertexCountPerCompoundVertex(), structure->messages.size());
    for (auto& msg : structure->messages) {
        //cout << "Calculating noise for msg = " << msg.id << endl;
        
        auto wl = (*solution)[msg].wavelength().value();
        
        auto b = Xtalk::Vector(matrices[wl].size());
        double inputPower = pow(10, (messageIloss.get(msg) + techParams.other.receiverSensitivity) / 10);
        b.setValue(ordering.modulatorIndex(msg.modulatorArrays[0], matrixType, Xtalk::PowerType::Signal), inputPower);
                
        auto x = solvers[wl].solve(b);
        
        resultsByMessage.col(msg.id) = x.v;
        
        
        totalInputPower += inputPower;
        
        //b.saveToMatlab("bVector_noise_" + to_string(msg.id) + ".txt");
        //x.saveToMatlab("xVector_noise_" + to_string(msg.id) + ".txt");
    }
    
    // Calculate SNR
    auto totalSNRPerMessage = fixed_size_map<Structure::MessageRef, double>(structure->messages.size());
    auto sameWavelengthSNRPerMessage = fixed_size_map<Structure::MessageRef, double>(structure->messages.size());
    auto otherWavelengthsSNRPerMessage = fixed_size_map<Structure::MessageRef, double>(structure->messages.size());

    for (auto& msg : structure->messages) {
        auto& dma = msg.demodulatorArrays[0];
        Wavelength wl = (*solution)[msg].wavelength().value();
        
        double outputSignalPower = resultsByWavelength.coeffRef(ordering.demodulatorIndex(dma, matrixType, Xtalk::PowerType::Signal), wl);
        
        double sameWavelengthOutputNoisePower = resultsByWavelength.coeffRef(ordering.demodulatorIndex(dma, matrixType, Xtalk::PowerType::Noise), wl);
        double sameWavelengthSNR = factorTodB(outputSignalPower / sameWavelengthOutputNoisePower);
        sameWavelengthSNRPerMessage.set(msg, sameWavelengthSNR);
        
        double otherWavelengthsOutputNoisePower = 0;
        for (Wavelength otherWl : solution->usedWavelengths().set()) {
            if (otherWl == wl) { continue; }
            
            double attenuationFactor =  dbToFactor(-techParams.xtalk.ringOffStateDrop);
            otherWavelengthsOutputNoisePower += resultsByWavelength.coeffRef(ordering.demodulatorIndex(dma, matrixType, Xtalk::PowerType::Noise), wl) * attenuationFactor;
        }
        
        double otherWavelengthsSNR = factorTodB(outputSignalPower / otherWavelengthsOutputNoisePower);
        otherWavelengthsSNRPerMessage.set(msg, otherWavelengthsSNR);
        
        double totalOutputNoisePower = sameWavelengthOutputNoisePower + otherWavelengthsOutputNoisePower;
        double totalSNR = factorTodB(outputSignalPower / totalOutputNoisePower);
        totalSNRPerMessage.set(msg, totalSNR);
        
        
        totalOutputSignalPower += outputSignalPower;
    }
    
    
    for (Wavelength wl : solution->usedWavelengths().set()) {
        for (auto& dma : structure->demodulatorArrays) {
            totalOutputNoisePower += resultsByWavelength.coeffRef(ordering.demodulatorIndex(dma, matrixType, Xtalk::PowerType::Noise), wl);
        }
    }

    
    
    // Calculate message path animation
//    int frameCount = 50;
//    auto msg = structure->messages[2];
//
//    auto wl = (*solution)[msg].wavelength().value();
//
//    auto b = Xtalk::Vector(matrices[wl].size());
//    double inputPower = pow(10, (messageIloss.get(msg) + techParams.other.receiverSensitivity) / 10);
//    b.setValue(ordering.modulatorIndex(msg.modulatorArrays[0], matrixType, Xtalk::PowerType::Signal), inputPower);
//
//    ResultsMat resultsAnimation = ResultsMat((int)structure->routerWaveguides.size() * matrixType.vertexCountPerCompoundVertex(), frameCount);
//
//    ResultsMat identity = matrices[wl].matrix.m;
//    identity.setIdentity();
//
//    ResultsMat transferMatrix = identity - matrices[wl].matrix.m;
//
//    ResultsMat currentResult = b.v;
//    currentResult.setZero();
//
//    for (int i = 0; i < frameCount; i++) {
//        ResultsMat intermediate = transferMatrix * currentResult;
//        currentResult = intermediate + b.v;
//        resultsAnimation.col(i) = currentResult;
//    }
    





//    SVG::Writer svg = SVG::Writer(structure, solution);
//    svg.heatmapInfo.ordering = ordering;
//    svg.heatmapInfo.matrixType = matrixType;
//    svg.heatmapInfo.resultsByMessage = resultsByMessage;
//    svg.heatmapInfo.resultsByWavelength = resultsByWavelength;
//    svg.heatmapInfo.resultsAnimation = resultsAnimation;
//    svg.write("solution.svg");
    
    
    
    
    for (auto& msg : structure->messages) {
        cout << "msg.id = " << msg.id << "\tsame wl snr = " << sameWavelengthSNRPerMessage.get(msg) << "\tother wls snr = " << otherWavelengthsSNRPerMessage.get(msg) << "\ttotal snr = " << totalSNRPerMessage.get(msg) << endl;
    }
    
    
    cout << "totals:" << endl;
    cout << totalInputPower << endl;
    cout << totalOutputSignalPower << endl;
    cout << totalOutputNoisePower << endl;

    ofstream totals_file;
    totals_file.open(totalsResultFile);
    totals_file << "{\"totalInputPower\": " << totalInputPower << ", \"totalOutputSignalPower\": "
                << totalOutputSignalPower << ", \"totalOutputNoisePower\": " << totalOutputNoisePower << "}" << endl;
    totals_file.close();

    ofstream file;
    file.open(resultsFile);
    file << "messageId,sameWavelengthSNR,otherWavelengthSNR,totalSNR" << endl;
    for (auto &msg: structure->messages) {
        file << msg.id << "," << sameWavelengthSNRPerMessage.get(msg) << "," << otherWavelengthsSNRPerMessage.get(msg)
             << "," << totalSNRPerMessage.get(msg) << endl;
    }
    file.close();


    // Note: this measures ALL sources of xtalk, namely
    // 1) this message to itself (through 2+ order xtalk)
    // 2) other messages on this wavelength to this message
    // 3) other messages on other wavelengths to this message
    // 1 and 2 are sources on the wavelength of the message, 3 is on other wavelengths
    
    // Note: as long as the messages are sending power exactly balancing their iloss, then outputSignalPower will always be the same value
    // This is not always true if the PDN is present on a design
    // Also, outputXtalkPower is always the same value for each demodulator given the condition above
    // So, the ratio outputXtalkPower / outputSignalPower is constant per demodulator in these conditions
}


