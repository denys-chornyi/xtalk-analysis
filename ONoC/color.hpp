//
//  color.hpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#ifndef color_h
#define color_h

#include <string>

struct Color {
    bool isTransparent;
    int red, green, blue;
    
    Color() : isTransparent(true), red(0), green(0), blue(0) {}
    Color(int r, int g, int b) : isTransparent(false), red(r), green(g), blue(b) {}
    static Color white() { return Color(255,255,255); }
    static Color black() { return Color(0,0,0); }
    static Color transparent() { return Color(); }
    static Color fromHSV(double h, double s, double v);
    std::string toString() const;
};

#endif /* color_h */
