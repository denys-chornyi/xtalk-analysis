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

void XML::Reader::read(const string& filePath) {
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
    ifXML(structure,
          structure = Structure::newEmpty();
          structure->dieSize = Size::fromXML(currentNode, "diesize");
          
          forXML(laserSource, readStructureLaserSource(laserSourceNode); )
          forXML(gru, readStructureGRU(gruNode); )
          forXML(modulatorArray, readStructureModulatorArray(modulatorArrayNode); )
          forXML(demodulatorArray, readStructureDemodulatorArray(demodulatorArrayNode); )
          forXML(message, readStructureMessage(messageNode); )
          forXML(routerWaveguide, readStructureRouterWaveguide(routerWaveguideNode); )
          forXML(splitter, readStructureSplitter(splitterNode); )
          forXML(pdnWaveguide, readStructurePDNWaveguide(pdnWaveguideNode); )
          
          // Setup crossings between PDN and router waveguides
          for (auto& info : rwgCrossings) {
              Structure::RouterWaveguideRef rwg = (*structure)[info.first];
              
              for (auto& pwgID : info.second) {
                  Structure::PDNWaveguideRef pwg = (*structure)[pwgID];
                  
                  rwg->pdnWaveguideCrossings.insert(pwg);
                  pwg->routerWaveguideCrossings.insert(rwg);
              }
          }
          
          for (auto& info : pwgCrossings) {
              Structure::PDNWaveguideRef pwg = (*structure)[info.first];
              
              for (auto& rwgID : info.second) {
                  Structure::RouterWaveguideRef rwg = (*structure)[rwgID];
                  
                  pwg->routerWaveguideCrossings.insert(rwg);
                  rwg->pdnWaveguideCrossings.insert(pwg);
              }
          }
          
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
    )

    // TODO: read solution
    ifXML(solution,
          solution = Solution::newEmpty(*structure);
          
          forXML(gru, readSolutionGRU(gruNode); )
          forXML(message, readSolutionMessage(messageNode); )
    )
    
    // TODO: read optimizer params
    
    cout << " -done" << endl;
}


void XML::Reader::readStructureLaserSource(XMLElement* currentNode) {
    Structure::LaserSourceRef ls = structure->addLaserSource();
    ls->coord = Coord::fromXML(currentNode, "coord");
}

void XML::Reader::readStructureGRU(XMLElement* currentNode) {
    Structure::GRURef gru = structure->addGRU();
    gru->coord = Coord::fromXML(currentNode, "coord");
}

void XML::Reader::readStructureModulatorArray(XMLElement* currentNode) {
    Structure::ModulatorArrayRef ma = structure->addModulatorArray();
    ma->coord = Coord::fromXML(currentNode, "coord");
}

void XML::Reader::readStructureDemodulatorArray(XMLElement* currentNode) {
    Structure::DemodulatorArrayRef dma = structure->addDemodulatorArray();
    dma->coord = Coord::fromXML(currentNode, "coord");
}

void XML::Reader::readStructureSplitter(XMLElement* currentNode) {
    Structure::SplitterRef sp = structure->addSplitter();
    sp->coord = Coord::fromXML(currentNode, "coord");
}

void XML::Reader::readStructureMessage(XMLElement* currentNode) {
    vector<ID::ModulatorArray> mas = {};
    vector<ID::DemodulatorArray> dmas = {};
    
    ifXML(modulatorArrays,
          forXML(modulatorArray,
                 int id;
                 modulatorArrayNode->QueryIntAttribute("id", &id);
                 mas.push_back(id);
                 )
          )
    
    ifXML(demodulatorArrays,
          forXML(demodulatorArray,
                 int id;
                 demodulatorArrayNode->QueryIntAttribute("id", &id);
                 dmas.push_back(id);
                 )
          )
    
    structure->addMessage(mas, dmas);
}

void XML::Reader::readStructureRouterWaveguide(XMLElement* currentNode) {
    optional<ID::GRU> gru_1 = nullopt;
    optional<ID::GRU> gru_2 = nullopt;
    optional<GRU::Port> gru_p_1 = nullopt;
    optional<GRU::Port> gru_p_2 = nullopt;
    optional<ID::ModulatorArray> ma = nullopt;
    optional<ID::DemodulatorArray> dma = nullopt;
    
    ifXML(conns,
          forXML(gru,
                 int id;
                 int port;
                 gruNode->QueryIntAttribute("id", &id);
                 gruNode->QueryIntAttribute("port", &port);
                 
                 if (!gru_1) {
                     gru_1 = id;
                     gru_p_1 = GRU::Port::rawValue(port);
                 }
                 else {
                     gru_2 = id;
                     gru_p_2 = GRU::Port::rawValue(port);
                 }
                 )
          
          ifXML(modulatorArray,
                int id;
                modulatorArrayNode->QueryIntAttribute("id", &id);
                ma = id;
                )
          
          ifXML(demodulatorArray,
                int id;
                demodulatorArrayNode->QueryIntAttribute("id", &id);
                dma = id;
                )
          )
    
    if (!gru_1) {
        FATAL("Incomplete RouterWaveguide specification when reading XML: RouterWaveguide with id = " << structure->routerWaveguides.size() << " does not have at least one GRU connected to it");
    }
    
    Structure::RouterWaveguideRef wg {};
    if (ma) {
        wg = structure->addRouterWaveguide(gru_1.value(), gru_p_1.value(), ma.value());
    }
    else if (dma) {
        wg = structure->addRouterWaveguide(gru_1.value(), gru_p_1.value(), dma.value());
    }
    else if (gru_2) {
        wg = structure->addRouterWaveguide(gru_1.value(), gru_p_1.value(), gru_2.value(), gru_p_2.value());
    }
    else {
        FATAL("Incomplete RouterWaveguide specification when reading XML: RouterWaveguide with id = " << structure->routerWaveguides.size() << " does not have a second connection besides one GRU");
    }
    
    currentNode->FirstChildElement("length")->QueryDoubleText(&wg->length);
    currentNode->FirstChildElement("bendCount")->QueryIntText(&wg->bendCount);
    
    rwgCrossings[wg->id] = {};
    ifXML(pwgCrossings,
          forXML(pdnWaveguide,
                 int id;
                 pdnWaveguideNode->QueryIntAttribute("id", &id);
                 rwgCrossings[wg].insert(id);
                 )
          )
    
    wg->coords = Coord::vectorFromXML(currentNode, "coords");
}

void XML::Reader::readStructurePDNWaveguide(XMLElement* currentNode) {
    optional<ID::LaserSource> laserSource {};
    optional<ID::Splitter> sourceSplitter {};
    optional<ID::Splitter> sinkSplitter {};
    optional<ID::ModulatorArray> modulatorArray {};
    
    ifXML(laserSource,
          int id;
          laserSourceNode->QueryIntAttribute("id", &id);
          laserSource = id;
          )
    
    ifXML(sourceSplitter,
          int id;
          sourceSplitterNode->QueryIntAttribute("id", &id);
          sourceSplitter = id;
          )
    
    ifXML(sinkSplitter,
          int id;
          sinkSplitterNode->QueryIntAttribute("id", &id);
          sinkSplitter = id;
          )
    
    ifXML(modulatorArray,
          int id;
          modulatorArrayNode->QueryIntAttribute("id", &id);
          modulatorArray = id;
          )
    
    Structure::PDNWaveguideRef wg {};
    if (sourceSplitter && sinkSplitter) {
        wg = structure->addPDNWaveguide(sourceSplitter.value(), sinkSplitter.value());
    }
    else if (sourceSplitter && modulatorArray) {
        wg = structure->addPDNWaveguide(sourceSplitter.value(), modulatorArray.value());
    }
    else if (laserSource && sinkSplitter) {
        wg = structure->addPDNWaveguide(laserSource.value(), sinkSplitter.value());
    }
    else {
        FATAL("Incomplete PDNWaveguide specification when reading XML for id = " << structure->pdnWaveguides.size());
    }
    
    currentNode->FirstChildElement("length")->QueryDoubleText(&wg->length);
    currentNode->FirstChildElement("bendCount")->QueryIntText(&wg->bendCount);
    
    pwgCrossings[wg->id] = {};
    ifXML(rwgCrossings,
          forXML(routerWaveguide,
                 int id;
                 routerWaveguideNode->QueryIntAttribute("id", &id);
                 pwgCrossings[wg].insert(id);
                 )
          )
    
    wg->coords = Coord::vectorFromXML(currentNode, "coords");
}


void XML::Reader::readSolutionGRU(XMLElement* currentNode) {
    int id;
    currentNode->QueryIntAttribute("id", &id);
    
    
    int TL = -2;
    int TR = -2;
    int BL = -2;
    int BR = -2;
    
    auto& gru = solution->grus[id];
    ifXML(configuration,
          configurationNode->FirstChildElement("centerCrossingH")->QueryBoolText(&gru.chosenConfiguration().centerCrossingH);
          configurationNode->FirstChildElement("centerCrossingV")->QueryBoolText(&gru.chosenConfiguration().centerCrossingV);
          
          ifXML(corners,
                cornersNode->FirstChildElement("TL")->QueryIntText(&TL);
                cornersNode->FirstChildElement("TR")->QueryIntText(&TR);
                cornersNode->FirstChildElement("BL")->QueryIntText(&BL);
                cornersNode->FirstChildElement("BR")->QueryIntText(&BR);
          )
    )
    
    gru.chosenConfiguration().corner(GRU::Corner::TopLeft) = GRU::Specialized::Config::Corner::rawValue(TL);
    gru.chosenConfiguration().corner(GRU::Corner::TopRight) = GRU::Specialized::Config::Corner::rawValue(TR);
    gru.chosenConfiguration().corner(GRU::Corner::BottomLeft) = GRU::Specialized::Config::Corner::rawValue(BL);
    gru.chosenConfiguration().corner(GRU::Corner::BottomRight) = GRU::Specialized::Config::Corner::rawValue(BR);
}

void XML::Reader::readSolutionMessage(XMLElement* currentNode) {
    int id;
    currentNode->QueryIntAttribute("id", &id);
    
    auto& msg = solution->messages[id];
    
    Wavelength wl;
    currentNode->FirstChildElement("wavelength")->QueryIntAttribute("id", &wl);
    msg.wavelength_var = wl;
    
    // TODO: temporary
    msg.usedRwgs = {};
    ifXML(waveguides,
          forXML(waveguide,
                 int id;
                 waveguideNode->QueryIntAttribute("id", &id);
                 msg.usedRwgs.insert(structure->routerWaveguides[id]);
                 )
          )

    msg.usedGRUs = {};
    ifXML(grus,
          forXML(gru,
                 int id;
                 gruNode->QueryIntAttribute("id", &id);
                 msg.usedGRUs.insert(structure->grus[id]);
                 )
          )
}


