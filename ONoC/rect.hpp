//
//  rect.hpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#ifndef rect_hpp
#define rect_hpp

#include "coord.hpp"
#include "size.hpp"

struct Rect {
    double minX, minY;
    double maxX, maxY;
    
    Rect() : minX(0), minY(0), maxX(0), maxY(0) {};
    Rect(double minX, double minY, double maxX, double maxY) : minX(minX), minY(minY), maxX(maxX), maxY(maxY) {};
    Rect(Coord c1, Coord c2) : minX(std::min(c1.x, c2.x)), minY(std::min(c1.y, c2.y)), maxX(std::max(c1.x, c2.x)), maxY(std::max(c1.y, c2.y)) {};
    Rect(Coord c) : Rect(c, c) {};
    Rect(Coord c, Size s) : Rect(c, c + Coord(s.w, s.h)) {};
    
    inline Size size() { return Size(maxX - minX, maxY - minY); }
    inline bool overlapsWithRect(Rect r) {
        return !(minX > r.maxX || r.minX > maxX || minY > r.maxY || r.minY > maxY);
    }
};

inline bool operator==(const Rect& lhs, const Rect& rhs) { return (lhs.minX == rhs.minX && lhs.maxX == rhs.maxX && lhs.minY == rhs.minY && lhs.maxY == rhs.maxY); }
inline bool operator!=(const Rect& lhs, const Rect& rhs) { return !(lhs == rhs); }


#endif /* rect_hpp */
