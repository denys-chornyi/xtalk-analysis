//
//  xmlmacros.hpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#ifndef xmlmacros_h
#define xmlmacros_h

#define quoteMacro(x) #x
#define strMacro(x) quoteMacro(x)

// TODO: Use lambdas instead of macros?
#define ifXML(child, expr) \
if (XMLElement* child ## Node = currentNode->FirstChildElement(strMacro(child))) {\
XMLElement* currentNode = child ## Node;\
do { expr; } while(0); \
}

#define forXML(child, expr) \
for (XMLElement* child ## Node = currentNode->FirstChildElement(strMacro(child)); child ## Node; child ## Node = child ## Node->NextSiblingElement(strMacro(child))) {\
XMLElement* currentNode = child ## Node;\
do { expr; } while(0); \
}

#define addXML(child, expr) \
{\
XMLElement* child ## Node = currentNode->GetDocument()->NewElement(strMacro(child)); \
{ \
XMLElement* currentNode = child ## Node; \
do { expr; } while(0); \
} \
currentNode->InsertEndChild(child ## Node); \
}

#endif /* xmlmacros_h */
