//
//  rand.hpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#ifndef rand_hpp
#define rand_hpp

#include <random>
#include <set>
#include <unordered_set>

namespace Rand {

std::mt19937& generator();
bool boolean();
bool boolean(double probabilityOfTrue);
int integer(int inclusiveMin, int inclusiveMax);
double doubleRange(double min, double max);
double double01();
int choice(std::initializer_list<double> probabilities);
std::vector<int> integerSubsetInRange(int inclusiveMin, int inclusiveMax, int subsetSize);
template<typename T> void shuffle(std::vector<T>& vec);
template<typename T> T selection(const std::vector<T>& vec);
template<typename T> T selection(const std::unordered_set<T>& s);
template<typename T> T selection(const std::set<T>& s);

}

#endif /* rand_hpp */
