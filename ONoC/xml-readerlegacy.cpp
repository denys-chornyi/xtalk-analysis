//
//  ONoC-XML.cpp
//  psion-sa
//
//  Created by Alexandre on 30/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "xml.hpp"

using namespace std;
using namespace tinyxml2;

void XML::ReaderLegacy::read(const string& filePath) {
    cout << "Reading XML file..." << endl;

    XMLDocument doc;
    XMLError eResult = doc.LoadFile(filePath.c_str());
    if (eResult != XML_SUCCESS) {
        cerr << " -could not open XML file: " << eResult << endl;
        return;
    }
    
    XMLNode* root = doc.FirstChild();
    XMLNode* currentNode = root;
    
    // Read structure
    ifXML(model,
          structure = Structure::newEmpty();
          structure->dieSize = Size::fromXML(currentNode, "diesize");
          
          //forXML(laserSource, readStructureLaserSource(laserSourceNode); )
          forXML(gru, readStructureGRU(gruNode); )
          forXML(message, readStructureMessage(messageNode); )
          forXML(endpoint, readStructureEndpoint(endpointNode); )
          forXML(routerWaveguide, readStructureRouterWaveguide(routerWaveguideNode); )
          //forXML(splitter, readStructureSplitter(splitterNode); )
          //forXML(pdnWaveguide, readStructurePDNWaveguide(pdnWaveguideNode); )
          
          solution = Solution::newEmpty(*structure);
          
          forXML(message, readSolutionMessage(messageNode); )
          forXML(gru, readSolutionGRU(gruNode); )
          )
          
          // Check for inconsistencies or errors in the data
          for (auto& ls : structure->laserSources) {
              if (!ls.outgoingPDNWaveguide) {
                  FATAL("Laser source with id = " << ls.id << " is missing outgoingPDNWaveguide");
              }
          }
          for (auto& sp : structure->splitters) {
              if (!sp.incomingPDNWaveguide) {
                  FATAL("Splitter with id = " << sp.id << " is missing incomingPDNWaveguide");
              }
              if (!sp.outgoingPDNWaveguide1) {
                  FATAL("Splitter with id = " << sp.id << " is missing outgoingPDNWaveguide1");
              }
              if (!sp.outgoingPDNWaveguide2) {
                  FATAL("Splitter with id = " << sp.id << " is missing outgoingPDNWaveguide2");
              }
          }
          for (auto& pwg : structure->pdnWaveguides) {
              if (!((pwg.laserSource && pwg.sinkSplitter) ||
                    (pwg.sourceSplitter && pwg.sinkSplitter) ||
                    (pwg.sourceSplitter && pwg.modulatorArray))) {
                  FATAL("PDN waveguide with id = " << pwg.id << " is not connected to a valid pair of elements");
              }
          }
          for (auto& gru : structure->grus) {
              if (!gru.portIsConnected(GRU::Port::Top) &&
                  !gru.portIsConnected(GRU::Port::Bottom) &&
                  !gru.portIsConnected(GRU::Port::Left) &&
                  !gru.portIsConnected(GRU::Port::Right)) {
                  FATAL("GRU waveguide with id = " << gru.id << " is not connected to any router waveguides");
              }
          }
          for (auto& rwg : structure->routerWaveguides) {
              if (!rwg.connGRU1().first) {
                  FATAL("Router waveguide with id = " << rwg.id << " is not connected to one GRU");
              }
              if (!rwg.connGRU2().has_value() && rwg.connModulatorArray() && rwg.connDemodulatorArray()) {
                  FATAL("Router waveguide with id = " << rwg.id << " is not connected to a second element");
              }
          }
          for (auto& msg : structure->messages) {
              if (!msg.modulatorArrays.size()) {
                  FATAL("Message with id = " << msg.id << " is not assigned to any modulator array");
              }
              if (!msg.demodulatorArrays.size()) {
                  FATAL("Message with id = " << msg.id << " is not assigned to any demodulator array");
              }
          }
          for (auto& ma : structure->modulatorArrays) {
              if (!ma.routerWaveguide) {
                  FATAL("Modulator array with id = " << ma.id << " is not connected to any router waveguide");
              }
          }
          for (auto& dma : structure->demodulatorArrays) {
              if (!dma.routerWaveguide) {
                  FATAL("Demodulator array with id = " << dma.id << " is not connected to any router waveguide");
              }
          }
          
          // TODO: also make sure that all the information is consistent, i.e. if a splitter knows it's connected to a pdnwaveguide, the same pwg knows its connected to the splitter
    

    
    // TODO: read optimizer params

    TechParams::Loss loss{};
    TechParams::Xtalk xTalk{};
    TechParams::Other other{};
    // all settings used here are not used inside of xtalk, so they can be ignored
    ifXML(losses,
        // loss attributes
        lossesNode->FirstChildElement("propagation")->QueryDoubleText(&loss.propagationPerUnitLength);
        lossesNode->FirstChildElement("cross")->QueryDoubleText(&loss.crossing);
        lossesNode->FirstChildElement("drop")->QueryDoubleText(&loss.drop);
        lossesNode->FirstChildElement("bend")->QueryDoubleText(&loss.bending);
        lossesNode->FirstChildElement("through")->QueryDoubleText(&loss.through);

        // xtalk attributes
        lossesNode->FirstChildElement("crossingSideSpill")->QueryDoubleText(&xTalk.crossingSideSpill);
        lossesNode->FirstChildElement("crossingBackReflection")->QueryDoubleText(&xTalk.crossingBackReflection);
        lossesNode->FirstChildElement("ringOnStateSpill")->QueryDoubleText(&xTalk.ringOnStateSpill);
        lossesNode->FirstChildElement("ringOffStateDrop")->QueryDoubleText(&xTalk.ringOffStateDrop);
        lossesNode->FirstChildElement("opticalTerminatorBackReflection")->QueryDoubleText(&xTalk.opticalTerminatorBackReflection);

        // other attributes
        lossesNode->FirstChildElement("receiverSensitivity")->QueryDoubleText(&other.receiverSensitivity);
    );

    TechParams techParams{
        .loss = loss,
        .xtalk = xTalk,
        .other = other
    };
    solution->techParams = techParams;

    cout << " -done" << endl;
}


void XML::ReaderLegacy::readStructureLaserSource(XMLElement* currentNode) {
    /*Structure::LaserSourceRef ls = structure->addLaserSource();
    ls->coord = Coord::fromXML(currentNode, "coord");*/
}

void XML::ReaderLegacy::readStructureGRU(XMLElement* currentNode) {
    Structure::GRURef gru = structure->addGRU();
    
    ifXML(solution,
        if (currentNode->FirstChildElement("optimizedCoord")) {
            gru->coord = Coord::fromXML(currentNode, "optimizedCoord");
        }
    )
    else {
        gru->coord = Coord::fromXML(currentNode, "startingCoord");
    }
}

void XML::ReaderLegacy::readStructureEndpoint(XMLElement* currentNode) {
    int id;
    currentNode->QueryAttribute("id", &id);
    
    if (endpointToModArrayMap.count(id)) {
        structure->modulatorArrays[endpointToModArrayMap[id]].coord = Coord::fromXML(currentNode, "coord");
    }
    else if (endpointToDemodArrayMap.count(id)) {
        structure->demodulatorArrays[endpointToDemodArrayMap[id]].coord = Coord::fromXML(currentNode, "coord");
    }
    else {
        FATAL("YYY");
    }
}

void XML::ReaderLegacy::readStructureSplitter(XMLElement* currentNode) {
    /*Structure::SplitterRef sp = structure->addSplitter();
    sp->coord = Coord::fromXML(currentNode, "coord");*/
}

void XML::ReaderLegacy::readStructureMessage(XMLElement* currentNode) {
    vector<int> senderEPs = {};
    vector<int> receiverEPs = {};
    
    XMLElement* senders = currentNode->FirstChildElement("senders"); {
        XMLElement* currentNode = senders;
        forXML(endpoint,
               int id;
               endpointNode->QueryIntAttribute("id", &id);
               senderEPs.push_back(id);
               )
    }
    
    XMLElement* receivers = currentNode->FirstChildElement("receivers"); {
        XMLElement* currentNode = receivers;
        forXML(endpoint,
               int id;
               endpointNode->QueryIntAttribute("id", &id);
               receiverEPs.push_back(id);
               )
    }
    
    vector<ID::ModulatorArray> mas = {};
    
    for (int i : senderEPs) {
        if (!endpointToModArrayMap.count(i)) {
            int maxID = -1;
            for (auto& item : endpointToModArrayMap) {
                if (item.second > maxID) {
                    maxID = item.second;
                }
            }
            endpointToModArrayMap.insert({i, maxID + 1});
            structure->addModulatorArray();
        }
        
        mas.push_back(endpointToModArrayMap[i]);
    }
    
    vector<ID::DemodulatorArray> dmas = {};
    
    for (int i : receiverEPs) {
        if (!endpointToDemodArrayMap.count(i)) {
            int maxID = -1;
            for (auto& item : endpointToDemodArrayMap) {
                if (item.second > maxID) {
                    maxID = item.second;
                }
            }
            endpointToDemodArrayMap.insert({i, maxID + 1});
            structure->addDemodulatorArray();
        }
        
        dmas.push_back(endpointToDemodArrayMap[i]);
    }
    
    structure->addMessage(mas, dmas);
}

void XML::ReaderLegacy::readStructureRouterWaveguide(XMLElement* currentNode) {
    GRU::Port gru_p_1 = GRU::Port::Bottom, gru_p_2 = GRU::Port::Bottom;
    int gru_id_1 = -1, gru_id_2 = -1;
    int ep_id_1 = -1;
    
    int rwgID = -5;
    currentNode->QueryIntAttribute("id", &rwgID);

    
    ifXML(conns,
          ifXML(endpoint,
                endpointNode->QueryIntAttribute("id", &ep_id_1);
                )

          
          if (XMLElement* gru1 = connsNode->FirstChildElement("gru")) {
        gru1->QueryIntAttribute("id", &gru_id_1);
        gru1->QueryIntAttribute("port", (int*)(&gru_p_1));
        
        if (XMLElement* gru2 = gru1->NextSiblingElement("gru")) {
            gru2->QueryIntAttribute("id", &gru_id_2);
            gru2->QueryIntAttribute("port", (int*)(&gru_p_2));
        }
    }
          
          )
    
    Structure::RouterWaveguideRef wg;
    if (ep_id_1 >= 0) {
        if (endpointToModArrayMap.count(ep_id_1)) {
            wg = structure->addRouterWaveguide(gru_id_1, gru_p_1, endpointToModArrayMap[ep_id_1]);
        }
        else if (endpointToDemodArrayMap.count(ep_id_1)) {
            wg = structure->addRouterWaveguide(gru_id_1, gru_p_1, endpointToDemodArrayMap[ep_id_1]);
        }
        else {
            FATAL("XXX");
        }
    }
    else if (gru_id_2 >= 0) {
        wg = structure->addRouterWaveguide(gru_id_1, gru_p_1, gru_id_2, gru_p_2);
    }
    
    ifXML(solution,
          if (wg) {
        wg->coords = Coord::vectorFromXML(solutionNode, "coords");
            }
    )
}

void XML::ReaderLegacy::readStructurePDNWaveguide(XMLElement* currentNode) {
    // TODO: xxx
}


void XML::ReaderLegacy::readSolutionGRU(XMLElement* currentNode) {
    int id;
    currentNode->QueryIntAttribute("id", &id);
    
    
    int TL = -2;
    int TR = -2;
    int BL = -2;
    int BR = -2;

    bool horizontalWg = false;
    bool verticalWg = false;

    auto &gru = solution->grus[id];
    ifXML(solution,
          ifXML(corners,
              ifXML(TL, TLNode->QueryIntAttribute("state", &TL))
              ifXML(TR, TRNode->QueryIntAttribute("state", &TR))
              ifXML(BL, BLNode->QueryIntAttribute("state", &BL))
              ifXML(BR, BRNode->QueryIntAttribute("state", &BR))
          )
          ifXML(verticalWg, verticalWgNode->QueryBoolText(&verticalWg))
          ifXML(horizontalWg, horizontalWgNode->QueryBoolText(&horizontalWg))
    )


    if (TL == 0) { TL = -2; } else if (TL > 0) { TL--; }

    if (TR == 0) { TR = -2; } else if (TR > 0) { TR--; }

    if (BL == 0) { BL = -2; } else if (BL > 0) { BL--; }

    if (BR == 0) { BR = -2; } else if (BR > 0) { BR--; }

    gru.chosenConfiguration().corner(GRU::Corner::TopLeft) = GRU::Specialized::Config::Corner::rawValue(TL);
    gru.chosenConfiguration().corner(GRU::Corner::TopRight) = GRU::Specialized::Config::Corner::rawValue(TR);
    gru.chosenConfiguration().corner(GRU::Corner::BottomLeft) = GRU::Specialized::Config::Corner::rawValue(BL);
    gru.chosenConfiguration().corner(GRU::Corner::BottomRight) = GRU::Specialized::Config::Corner::rawValue(BR);
    
    
    Structure::GRURef ref = structure->grus[gru.id];
    gru.chosenConfiguration().centerCrossingH = horizontalWg;
    gru.chosenConfiguration().centerCrossingV = verticalWg;

    /*
    for (auto &msg: solution->messages) {
        if (contains(msg.usedGRUs, ref)) {
            if (contains(msg.usedRwgs, ref->waveguideForPort(::GRU::Port::Top)) &&
                contains(msg.usedRwgs, ref->waveguideForPort(::GRU::Port::Bottom))) {
                gru.chosenConfiguration().centerCrossingV = true;
            }

            if (contains(msg.usedRwgs, ref->waveguideForPort(::GRU::Port::Left)) &&
                contains(msg.usedRwgs, ref->waveguideForPort(::GRU::Port::Right))) {
                gru.chosenConfiguration().centerCrossingH = true;
            }


            for (auto corner: ::GRU::Corner::all) {
                if (contains(msg.usedRwgs, ref->waveguideForPort(corner.adjacentPorts().first)) &&
                    contains(msg.usedRwgs, ref->waveguideForPort(corner.adjacentPorts().second))) {
                    bool thisCorner =
                            gru.chosenConfiguration().corner(corner).isEmpty() ||
                            (gru.chosenConfiguration().corner(corner).hasMRR() && gru.chosenConfiguration().
                             corner(corner).MRRMessageID() != msg.wavelength());

                    bool otherCorner = (gru.chosenConfiguration().corner(corner.opposite()).hasMRR() && gru.
                                        chosenConfiguration().corner(corner.opposite()).MRRMessageID() == msg.
                                        wavelength());

                    if (thisCorner && otherCorner) {
                        gru.chosenConfiguration().centerCrossingH = true;
                        gru.chosenConfiguration().centerCrossingV = true;
                    }
                }
            }
        }
    }
    */
}

void XML::ReaderLegacy::readSolutionMessage(XMLElement* currentNode) {
    int id;
    currentNode->QueryIntAttribute("id", &id);
    
    auto& msg = solution->messages[id];
    
    
    
    ifXML(solution,
          ifXML(wavelength,
                int wl;
                wavelengthNode->QueryIntText(&wl);
                msg.wavelength_var = wl - 1;
                )

          msg.usedRwgs = {};

          ifXML(waveguides,
                vector<int> wgs = {};
                forXML(waveguide,
                       int wg;
                       waveguideNode->QueryIntText(&wg);
                       msg.usedRwgs.insert(structure->routerWaveguides[wg]);
                       )
                )
          
          
          msg.usedGRUs = {};
          
          for (auto& rwg : msg.usedRwgs) {
        msg.usedGRUs.insert(rwg->connGRU1().first);
        if (rwg->connGRU2().has_value()) {
            msg.usedGRUs.insert(rwg->connGRU2().value().first);
        }
    }
          )
}


