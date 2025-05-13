//
//  rfstack.h
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#ifndef rfstack_h
#define rfstack_h

#include <optional>
#include <functional>

using ReversingFunction = std::optional<std::function<void()>>;
inline void call(ReversingFunction rf) {
    if (rf.has_value()) {
        rf.value()();
    }
}

struct ReversingFunctionStack {
    void push(ReversingFunction rf) {
        if (rf.has_value()) {
            stack.push(rf.value());
        }
    }
    void revert() {
        while (!stack.empty()) {
            stack.top()();
            stack.pop();
        }
    }
    
private:
    std::stack<std::function<void()>> stack = {};
};

#endif /* rfstack_h */
