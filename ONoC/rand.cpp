//
//  rand.cpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#include "rand.hpp"
#include <thread>
#include <algorithm>

using namespace std;

namespace Rand {

mt19937& generator() {
    // See more info here: https://stackoverflow.com/questions/21237905/how-do-i-generate-thread-safe-uniform-random-numbers
    static thread_local mt19937 gen;
    static thread_local bool init = false;
    if (!init) {
        hash<thread::id> hasher;
        gen = mt19937((unsigned int)(time(nullptr) + clock() + hasher(this_thread::get_id())));
        init = true;
    }
    
    return gen;
}

int integer(int inclusiveMin, int inclusiveMax) {
    return uniform_int_distribution<int>(inclusiveMin,inclusiveMax)(generator());
}

double doubleRange(double min, double max) {
    return uniform_real_distribution<double>(min, max)(generator());
}

double double01() {
    return doubleRange(0,1);
}

bool boolean() {
    return boolean(0.5);
}

bool boolean(double probabilityOfTrue) {
    return double01() <= probabilityOfTrue;
}

int choice(initializer_list<double> probabilities) {
    double r = Rand::double01();
    
    int i = 0;
    for (auto& p : probabilities) {
        if (r <= p) { break; }
        i++;
        r -= p;
    }
    
    return i;
}

vector<int> integerSubsetInRange(int inclusiveMin, int inclusiveMax, int subsetSize) {
    vector<int> values(inclusiveMax - inclusiveMin + 1);
    iota(values.begin(), values.end(), 0);
    Rand::shuffle(values);
    return vector<int>(values.begin(), values.begin() + subsetSize);
}

template<typename T> void shuffle(std::vector<T>& vec) {
    std::shuffle(vec.begin(), vec.end(), generator());
}

template<typename T> T selection(const std::vector<T>& vec) {
    return vec[integer(0, (int)vec.size() - 1)];
}

template<typename T> T selection(const std::unordered_set<T>& s) {
    auto it = s.begin();
    std::advance(it, integer(0, (int)s.size() - 1));
    return *it;
}

template<typename T> T selection(const std::set<T>& s) {
    auto it = s.begin();
    std::advance(it, integer(0, (int)s.size() - 1));
    return *it;
}

}

