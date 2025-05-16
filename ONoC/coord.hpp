//
//  coord.hpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#ifndef coord_hpp
#define coord_hpp

#include "../libs/tinyxml2/tinyxml2.h"
#include <string>
#include <cmath>
#include <vector>

struct Coord {
    double x, y; // (0,0) is top-left corner
    
    Coord() : x(0), y(0) {};
    Coord(double x, double y) : x(x), y(y) {};
    Coord(std::pair<double, double> p) : x(p.first), y(p.second) {};
    static Coord fromXML(tinyxml2::XMLElement* currentNode, const std::string& nodeName);
    void toXML(tinyxml2::XMLElement* currentNode, const std::string& nodeName);
    static std::vector<Coord> vectorFromXML(tinyxml2::XMLElement* currentNode, const std::string& nodeName);
    static void vectorToXML(tinyxml2::XMLElement* currentNode, const std::string& nodeName, std::vector<Coord> coords);
    Coord movedInDirection(Coord pointIndicatingDirection, double howMuch) const;
    double magnitude();
    
    inline Coord& operator+=(const Coord& rhs) {
        this->x += rhs.x;
        this->y += rhs.y;
        return *this;
    }
    
    inline Coord& operator-=(const Coord& rhs) {
        this->x -= rhs.x;
        this->y -= rhs.y;
        return *this;
    }
    
    inline Coord& operator*=(const double& rhs) {
        this->x *= rhs;
        this->y *= rhs;
        return *this;
    }
    
    inline Coord& operator/=(const double& rhs) {
        this->x /= rhs;
        this->y /= rhs;
        return *this;
    }
};

inline Coord operator+(Coord lhs, const Coord& rhs) {
    lhs += rhs;
    return lhs;
}
inline Coord operator-(Coord lhs, const Coord& rhs) {
    lhs -= rhs;
    return lhs;
}
inline Coord operator*(Coord lhs, const double& rhs) {
    lhs *= rhs;
    return lhs;
}
inline Coord operator/(Coord lhs, const double& rhs) {
    lhs /= rhs;
    return lhs;
}

inline bool operator==(const Coord& lhs, const Coord& rhs) { return lhs.x == rhs.x && lhs.y == rhs.y; }
inline bool operator!=(const Coord& lhs, const Coord& rhs) { return !(lhs == rhs); }
inline bool operator< (const Coord& lhs, const Coord& rhs) { if (lhs.x == rhs.x) { return lhs.y < rhs.y; } else { return lhs.x < rhs.x; } }
inline bool operator> (const Coord& lhs, const Coord& rhs) { return rhs < lhs; }
inline bool operator<=(const Coord& lhs, const Coord& rhs) { return !(lhs > rhs); }
inline bool operator>=(const Coord& lhs, const Coord& rhs) { return !(lhs < rhs); }

inline double manhattanDistance(const Coord& c1, const Coord& c2) {
    return abs(c1.x - c2.x) + abs(c1.y - c2.y);
}
inline double euclidianDistance(const Coord& c1, const Coord& c2) {
    return sqrt(pow(c1.x - c2.x, 2) + pow(c1.y - c2.y, 2));
}


#endif /* coord_hpp */
