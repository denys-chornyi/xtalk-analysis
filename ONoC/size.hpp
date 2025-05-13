//
//  size.hpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#ifndef size_hpp
#define size_hpp

#include "../libs/tinyxml2/tinyxml2.h"
#include <string>

struct Size {
    double w, h;
    
    Size() : w(0), h(0) {};
    Size(double w, double h) : w(w), h(h) {};
    Size(std::pair<double, double> p) : w(p.first), h(p.second) {};
    static Size fromXML(tinyxml2::XMLElement* currentNode, const std::string& nodeName);
    void toXML(tinyxml2::XMLElement* currentNode, const std::string& nodeName);
    
    inline Size& operator+=(const Size& rhs) {
        this->w += rhs.w;
        this->h += rhs.h;
        return *this;
    }
    inline Size& operator-=(const Size& rhs) {
        this->w -= rhs.w;
        this->h -= rhs.h;
        return *this;
    }
    inline Size& operator*=(const double& rhs) {
        this->w *= rhs;
        this->h *= rhs;
        return *this;
    }
    inline Size& operator/=(const double& rhs) {
        this->w /= rhs;
        this->h /= rhs;
        return *this;
    }
    
    inline friend Size operator+(Size lhs, const Size& rhs) {
        lhs += rhs;
        return lhs;
    }
    inline friend Size operator-(Size lhs, const Size& rhs) {
        lhs -= rhs;
        return lhs;
    }
    inline friend Size operator*(Size lhs, const double& rhs) {
        lhs *= rhs;
        return lhs;
    }
    inline friend Size operator/(Size lhs, const double& rhs) {
        lhs /= rhs;
        return lhs;
    }
};

inline bool operator==(const Size& lhs, const Size& rhs) { return lhs.w == rhs.w && lhs.h == rhs.h; }
inline bool operator!=(const Size& lhs, const Size& rhs) { return !(lhs == rhs); }


#endif /* size_hpp */
