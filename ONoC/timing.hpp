//
//  timing.hpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#ifndef timing_hpp
#define timing_hpp

#include <chrono>
#include <stack>
#include <iostream>

namespace Timing {
    static thread_local std::stack<std::chrono::time_point<std::chrono::system_clock>> stack;

    inline void start() {
        auto now = std::chrono::system_clock::now();
        stack.push(now);
    }
    
    inline long long end() {
        auto end = std::chrono::system_clock::now();
        auto start = stack.top();
        stack.pop();
        
        return std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    }
    
    inline long long end(std::string msg) {
        auto duration = end();
        std::cout << msg << " (us) = " << duration << std::endl;
        return duration;
    }
    
    template<typename T>
    inline long long end(std::string msg, T value) {
        auto duration = end();
        std::cout << msg << " " << value << " (us) = " << duration << std::endl;
        return duration;
    }
};

#endif /* timing_hpp */
