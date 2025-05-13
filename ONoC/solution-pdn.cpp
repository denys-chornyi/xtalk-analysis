//
//  ONoC-Solution.cpp
//  psion-sa
//
//  Created by Alexandre on 31/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "solution.hpp"

using namespace std;

bool Solution::Splitter::isPassthrough() {
    bool requiresPowerDownstream1;
    if (structure[id].outgoingPDNWaveguide1->sinkSplitter) {
        requiresPowerDownstream1 = solution[structure[id].outgoingPDNWaveguide1->sinkSplitter].requiresPower();
    }
    else if (structure[id].outgoingPDNWaveguide1->modulatorArray) {
        requiresPowerDownstream1 = solution[structure[id].outgoingPDNWaveguide1->modulatorArray].requiresPower();
    }
    else {
        FATAL("An else statement was run which should be impossible to run");
    }

    if (!requiresPowerDownstream1) {
        return true;
    }

    bool requiresPowerDownstream2;
    if (structure[id].outgoingPDNWaveguide2->sinkSplitter) {
        requiresPowerDownstream2 = solution[structure[id].outgoingPDNWaveguide2->sinkSplitter].requiresPower();
    }
    else if (structure[id].outgoingPDNWaveguide2->modulatorArray) {
        requiresPowerDownstream2 = solution[structure[id].outgoingPDNWaveguide2->modulatorArray].requiresPower();
    }
    else {
        FATAL("An else statement was run which should be impossible to run");
    }

    if (!requiresPowerDownstream2) {
        return true;
    }

    return false;
}

bool Solution::Splitter::requiresPower() {
    bool requiresPowerDownstream1;
    if (structure[id].outgoingPDNWaveguide1->sinkSplitter) {
        requiresPowerDownstream1 = solution[structure[id].outgoingPDNWaveguide1->sinkSplitter].requiresPower();
    }
    else if (structure[id].outgoingPDNWaveguide1->modulatorArray) {
        requiresPowerDownstream1 = solution[structure[id].outgoingPDNWaveguide1->modulatorArray].requiresPower();
    }
    else {
        FATAL("An else statement was run which should be impossible to run");
    }

    if (requiresPowerDownstream1) {
        return true;
    }

    bool requiresPowerDownstream2;
    if (structure[id].outgoingPDNWaveguide2->sinkSplitter) {
        requiresPowerDownstream2 = solution[structure[id].outgoingPDNWaveguide2->sinkSplitter].requiresPower();
    }
    else if (structure[id].outgoingPDNWaveguide2->modulatorArray) {
        requiresPowerDownstream2 = solution[structure[id].outgoingPDNWaveguide2->modulatorArray].requiresPower();
    }
    else {
        FATAL("An else statement was run which should be impossible to run");
    }

    if (requiresPowerDownstream2) {
        return true;
    }

    return false;
}

double Solution::Splitter::insertionLossDownstream1(Wavelength wavelength) {
    if (structure[id].outgoingPDNWaveguide1->sinkSplitter) {
        return solution[structure[id].outgoingPDNWaveguide1->sinkSplitter].insertionLoss(wavelength);
    }
    else if (structure[id].outgoingPDNWaveguide1->modulatorArray) {
        return solution[structure[id].outgoingPDNWaveguide1->modulatorArray].insertionLoss(wavelength);
    }
    else {
        FATAL("An else statement was run which should be impossible to run");
    }
}

double Solution::Splitter::insertionLossDownstream2(Wavelength wavelength) {
    if (structure[id].outgoingPDNWaveguide2->sinkSplitter) {
        return solution[structure[id].outgoingPDNWaveguide2->sinkSplitter].insertionLoss(wavelength);
    }
    else if (structure[id].outgoingPDNWaveguide2->modulatorArray) {
        return solution[structure[id].outgoingPDNWaveguide2->modulatorArray].insertionLoss(wavelength);
    }
    else {
        FATAL("An else statement was run which should be impossible to run");
    }
}

double Solution::Splitter::insertionLoss(Wavelength wavelength) {
    // If one of the sides receives does not receive power on any wavelength, then the splitter can be "removed" and no extra insertion loss is paid for the other, active, branch
    bool required = !isPassthrough();

    double downstream1 = insertionLossDownstream1(wavelength);
    if (downstream1 > 0) {
        downstream1 += solution[structure[id].outgoingPDNWaveguide1].insertionLoss();
    }

    double downstream2 = insertionLossDownstream2(wavelength);
    if (downstream2 > 0) {
        downstream2 += solution[structure[id].outgoingPDNWaveguide2].insertionLoss();
    }

    // TODO: solve this without an optimizer reference
    /*auto maxFunc = optimizer.createCurrentMaxFunction();
    maxFunc->appendValue(downstream1);
    maxFunc->appendValue(downstream2);

    double result = maxFunc->calculateResult();
    if (result > 0 && required) {
        result += 10*log10(2) + solution.techParams.loss.splitter;
    }

    return result;*/
    return 0;
}


double Solution::LaserSource::insertionLoss(Wavelength wavelength) {
    return solution[structure[id].outgoingPDNWaveguide->sinkSplitter].insertionLoss(wavelength) + solution[structure[id].outgoingPDNWaveguide].insertionLoss();
}


