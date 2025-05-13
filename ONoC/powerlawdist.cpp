//
//  powerlawdist.cpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#include "powerlawdist.hpp"
#include "rand.hpp"

using namespace std;

PowerLawDistribution PowerLawDistribution::createAndPrecalculate(int minSize, int maxSize, double powerLawParameter) {
    PowerLawDistribution pld = PowerLawDistribution(minSize, maxSize, powerLawParameter);
    pld.precalculate();
    return pld;
}

int PowerLawDistribution::drawRandomIndex(int size) {
    auto& cpld = cumulativeDistributionForSize(size);
    double value = Rand::double01();
    
    int index = 0;
    while (!(value <= cpld[index])) { index++; }
    return index;
}

void PowerLawDistribution::precalculate() {
    for (int size = minSize; size <= maxSize; size++) {
        cumulativeDistributions.push_back({});
        
        vector<double>& cumulativeDist = cumulativeDistributionForSize(size);
        cumulativeDist.reserve(size);
        
        double sum = 0;
        
        // Get the discrete Probability Density Function (non-normalized) and its sum
        for (int i = 0; i < size; i++) {
            double term = proportionalityTerm(i);
            cumulativeDist.push_back(term);
            sum += term;
        }
        
        // Normalize the PDF
        for (int i = 0; i < size; i++) {
            cumulativeDist[i] /= sum;
        }
        
        // Calculate the discrete Cumulative Distribution Function
        double sumSoFar = 0;
        for (int i = 0; i < size; i++) {
            sumSoFar += cumulativeDist[i];
            cumulativeDist[i] = sumSoFar;
        }
        cumulativeDist[size - 1] = 1; // Make sure that even with round-off errors the cumulative distribution ends in 1
    }
}

vector<double>& PowerLawDistribution::cumulativeDistributionForSize(int size) {
    return cumulativeDistributions[size - minSize];
}

double PowerLawDistribution::proportionalityTerm(int k_zeroIndexed) {
    int k = k_zeroIndexed + 1;
    
    // TODO: which is better?
    
    // tau-EO
    return pow(k, -powerLawParameter);
    
    // MEO-EE
    //return exp(-powerLawParameter * k);
}


