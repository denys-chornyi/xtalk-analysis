//
//  color.cpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#include "color.hpp"
#include <sstream>
#include <cmath>

Color Color::fromHSV(double h, double s, double v) {
    double p, q, t, fract;
    
    if (h == 360) { h = 0; }
    else { h /= 60; }
    fract = h - floor(h);
    
    v *= 255;
    p = v * (1 - s);
    q = v * (1 - s * fract);
    t = v * (1 - s * (1 - fract));
    
    if (0 <= h && h < 1) {
        return Color(v, t, p);
    }
    else if (1 <= h && h < 2) {
        return Color(q, v, p);
    }
    else if (2 <= h && h < 3) {
        return Color(p, v, t);
    }
    else if (3 <= h && h < 4) {
        return Color(p, q, v);
    }
    else if (4 <= h && h < 5) {
        return Color(t, p, v);
    }
    else if (5 <= h && h < 6) {
        return Color(v, p, q);
    }
    else {
        return Color::black();
    }
}

std::string Color::toString() const {
    std::stringstream ss;
    
    if (isTransparent) {
        ss << "none";
    }
    else {
        ss << "rgb(" << red << "," << green << "," << blue << ")";
    }
    
    return ss.str();
}
