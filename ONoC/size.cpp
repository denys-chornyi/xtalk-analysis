//
//  size.cpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#include "size.hpp"
#include "xmlmacros.hpp"
#include "../libs/tinyxml2/tinyxml2.h"

using namespace std;
using namespace tinyxml2;

Size Size::fromXML(XMLElement* currentNode, const string& nodeName) {
    XMLElement* size = currentNode->FirstChildElement(nodeName.c_str()); // Not using macro because of custom node name
    
    Size s;
    size->QueryDoubleAttribute("w", &s.w);
    size->QueryDoubleAttribute("h", &s.h);
    return s;
}

void Size::toXML(XMLElement* currentNode, const string& nodeName) {
    XMLElement* coordNode = currentNode->GetDocument()->NewElement(nodeName.c_str()); // Not using macro because of custom node name
    coordNode->SetAttribute("w", w);
    coordNode->SetAttribute("h", h);
    currentNode->InsertEndChild(coordNode);
}
