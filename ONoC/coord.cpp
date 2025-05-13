//
//  coord.cpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#include "coord.hpp"
#include "xmlmacros.hpp"
#include "../libs/tinyxml2/tinyxml2.h"
#include <vector>

using namespace std;
using namespace tinyxml2;

Coord Coord::movedInDirection(Coord pointIndicatingDirection, double howMuch) const {
    Coord direction = pointIndicatingDirection - *this;
    direction /= direction.magnitude();
    return *this + direction * howMuch;
}

double Coord::magnitude() { return sqrt(x*x + y*y); }

Coord Coord::fromXML(XMLElement* currentNode, const string& nodeName) {
    XMLElement* coord = currentNode->FirstChildElement(nodeName.c_str()); // Not using macro because of custom node name
    Coord c;
    coord->QueryDoubleAttribute("x", &c.x);
    coord->QueryDoubleAttribute("y", &c.y);
    return c;
}

vector<Coord> Coord::vectorFromXML(XMLElement* currentNode, const string& nodeName) {
    vector<Coord> v = {};
    
    if (XMLElement* coordsNode = currentNode->FirstChildElement(nodeName.c_str())) { // Not using macro because of custom node name
        XMLElement* currentNode = coordsNode;
        forXML(coord,
               Coord c;
               coordNode->QueryDoubleAttribute("x", &c.x);
               coordNode->QueryDoubleAttribute("y", &c.y);
               v.push_back(c);
               )
    }
    
    return v;
}


void Coord::toXML(XMLElement* currentNode, const string& nodeName) {
    XMLElement* coordNode = currentNode->GetDocument()->NewElement(nodeName.c_str()); // Not using macro because of custom node name
    coordNode->SetAttribute("x", x);
    coordNode->SetAttribute("y", y);
    currentNode->InsertEndChild(coordNode);
}

void Coord::vectorToXML(XMLElement* currentNode, const string& nodeName, vector<Coord> coords) {
    XMLElement* coordsNode = currentNode->GetDocument()->NewElement(nodeName.c_str()); // Not using macro because of custom node name
    for (auto& coord : coords) {
        coord.toXML(coordsNode, "coord");
    }
    currentNode->InsertEndChild(coordsNode);
}
