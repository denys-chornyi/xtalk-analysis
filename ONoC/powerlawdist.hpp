//
//  powerlawdist.hpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#ifndef powerlawdist_hpp
#define powerlawdist_hpp

#include <vector>

struct PowerLawDistribution {
    PowerLawDistribution() {} // TODO: this should not be used, find another option?
    static PowerLawDistribution createAndPrecalculate(int minSize, int maxSize, double powerLawParameter);
    int drawRandomIndex(int size);
    
private:
    int minSize;
    int maxSize;
    double powerLawParameter;
    std::vector<std::vector<double>> cumulativeDistributions = {};
    
    PowerLawDistribution(int minSize, int maxSize, double powerLawParameter) : minSize(minSize), maxSize(maxSize), powerLawParameter(powerLawParameter) {}
    void precalculate();
    std::vector<double>& cumulativeDistributionForSize(int size);
    double proportionalityTerm(int k_zeroIndexed);
};

#endif /* powerlawdist_hpp */
