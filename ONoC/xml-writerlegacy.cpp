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

//void XML::WriterLegacy::write(const string& filePath) {
//    cout << "Writing XML file..." << endl;
//
//    XMLDocument doc;
//    XMLElement* root = doc.NewElement("root");
//    doc.InsertFirstChild(root);
//
//    XMLElement* currentNode = root;
//
//    if (structure) {
//        addXML(model, // LEGACY: not "model", "structure"
//               structure->dieSize.toXML(currentNode, "diesize");
//
//               for (auto& gru : structure->grus) { writeGRU(gru, currentNode); }
//               for (auto& ma : structure->modulatorArrays) { writeModulatorArray(ma, currentNode); }
//               for (auto& dma : structure->demodulatorArrays) { writeDemodulatorArray(dma, currentNode); }
//               for (auto& msg : structure->messages) { writeMessage(msg, currentNode); }
//               for (auto& rwg : structure->routerWaveguides) { writeRouterWaveguide(rwg, currentNode); }
//               for (auto& sp : structure->splitters) { writeSplitter(sp, currentNode); }
//               for (auto& pwg : structure->pdnWaveguides) { writePDNWaveguide(pwg, currentNode); }
//               for (auto& ls : structure->laserSources) { writeLaserSource(ls, currentNode); }
//               )
//    }
//
//    XMLError eResult = doc.SaveFile(filePath.c_str());
//    if (eResult != XML_SUCCESS) {
//        cerr << " -could not save XML file: " << eResult << endl;
//    }
//    else {
//        cout << " -done" << endl;
//    }
//}
//
//
//void XML::WriterLegacy::writeGRU(Structure::GRURef gru, XMLElement* currentNode) {
//    addXML(gru,
//           gruNode->SetAttribute("id", gru->id);
//
//           gru->coord.toXML(currentNode, "startingCoord"); // LEGACY: not "startingCoord", but "coord"
//
//           /*if (solution) {
//               addXML(solution,
//                      addXML(corners,
//                             int x;  // LEGACY: Should just save the state var directly
//                             x = (*solution)[gru].config.corner(GRU::Corner::TopLeft).rawValue();
//                             addXML(TL, TLNode->SetAttribute("state", x >= 0 ? x+1 : x));
//                             x = (*solution)[gru].config.corner(GRU::Corner::TopRight).rawValue();
//                             addXML(TR, TRNode->SetAttribute("state", x >= 0 ? x+1 : x));
//                             x = (*solution)[gru].config.corner(GRU::Corner::BottomLeft).rawValue();
//                             addXML(BL, BLNode->SetAttribute("state", x >= 0 ? x+1 : x));
//                             x = (*solution)[gru].config.corner(GRU::Corner::BottomRight).rawValue();
//                             addXML(BR, BRNode->SetAttribute("state", x >= 0 ? x+1 : x));
//                             )
//                      )
//           }*/
//           )
//}
//
//void XML::WriterLegacy::writeMessage(Structure::MessageRef msg, XMLElement* currentNode) {
//    addXML(message,
//           messageNode->SetAttribute("id", msg->id);
//
//           addXML(senders, // LEGACY: "modulatorArrays"
//                  for (auto& ma : msg->modulatorArrays) {
//                      addXML(endpoint, endpointNode->SetAttribute("id", ma->id)); // LEGACY: "modulatorArray"
//                  }
//                  )
//
//           addXML(receivers, // LEGACY: "demodulatorArrays"
//                  for (auto& dma : msg->demodulatorArrays) {
//                      addXML(endpoint, endpointNode->SetAttribute("id", dma->id + (int)structure->modulatorArrays.size())); // LEGACY: "demodulatorArray"
//                  }
//                  )
//
//           if (solution) {
//               addXML(solution,
//                      addXML(wavelength, wavelengthNode->SetText((*solution)[msg].wavelength().value() + 1)) // LEGACY: remove +1
//                      addXML(waveguides,
//                             for (auto& rwg : (*solution)[msg].path().routerWaveguides()) {
//                                 addXML(waveguide, waveguideNode->SetText(rwg->id));
//                             }
//                             )
//                      )
//           }
//           )
//}
//
//void XML::WriterLegacy::writeModulatorArray(Structure::ModulatorArrayRef ma, XMLElement* currentNode) {
//    addXML(endpoint, // LEGACY: "modulatorArray"
//           endpointNode->SetAttribute("id", ma->id);
//
//           ma->coord.toXML(endpointNode, "coord");
//
//           addXML(routerWaveguide, routerWaveguideNode->SetAttribute("id", ma->routerWaveguide->id))
//
//           if (ma->pdnWaveguide) {
//               addXML(pdnWaveguide, pdnWaveguideNode->SetAttribute("id", ma->pdnWaveguide->id))
//           }
//
//           )
//}
//
//void XML::WriterLegacy::writeDemodulatorArray(Structure::DemodulatorArrayRef dma, XMLElement* currentNode) {
//    addXML(endpoint, // LEGACY: "demodulatorArray"
//           endpointNode->SetAttribute("id", dma->id + (int)structure->modulatorArrays.size()); // LEGACY: remove +...size()
//
//           dma->coord.toXML(endpointNode, "coord");
//
//           addXML(routerWaveguide, routerWaveguideNode->SetAttribute("id", dma->routerWaveguide->id))
//           )
//}
//
//void XML::WriterLegacy::writeRouterWaveguide(Structure::RouterWaveguideRef rwg, XMLElement* currentNode) {
//    addXML(routerWaveguide,
//           routerWaveguideNode->SetAttribute("id", rwg->id);
//
//           addXML(length, lengthNode->SetText(rwg->length))
//           addXML(bendCount, bendCountNode->SetText(rwg->bendCount))
//           Coord::vectorToXML(routerWaveguideNode, "coords", rwg->coords);
//
//           addXML(pwgCrossings,
//                  for (auto& pwg : rwg->pdnWaveguideCrossings) {
//                      addXML(pdnWaveguide, pdnWaveguideNode->SetAttribute("id", pwg->id))
//                  }
//                  )
//
//           addXML(conns,
//                  addXML(gru,
//                         gruNode->SetAttribute("id", rwg->connGRU1().first->id);
//                         gruNode->SetAttribute("port", static_cast<int>(rwg->connGRU1().second));
//                         )
//
//                  if (rwg->connModulatorArray()) {
//                      addXML(endpoint, // LEGACY: "modulatorArray"
//                             endpointNode->SetAttribute("id", rwg->connModulatorArray()->id);
//                             )
//                  }
//                  else if (rwg->connDemodulatorArray()) {
//                      addXML(endpoint, // LEGACY: "demodulatorArray"
//                             endpointNode->SetAttribute("id", rwg->connDemodulatorArray() + (int)structure->modulatorArrays.size()); // LEGACY: remove +...size()
//                             )
//                  }
//                  else if (auto info = rwg->connGRU2()) {
//                      addXML(gru,
//                             gruNode->SetAttribute("id", info->first->id);
//                             gruNode->SetAttribute("port", static_cast<int>(info->second));
//                             )
//                  }
//                  else {
//                      FATAL("If statement reached impossible else option");
//                  }
//                  )
//
//           )
//}
//
//void XML::WriterLegacy::writePDNWaveguide(Structure::PDNWaveguideRef pwg, XMLElement* currentNode) {
//    addXML(pdnWaveguide,
//           pdnWaveguideNode->SetAttribute("id", pwg->id);
//
//           addXML(length, lengthNode->SetText(pwg->length))
//           addXML(bendCount, bendCountNode->SetText(pwg->bendCount))
//           Coord::vectorToXML(pdnWaveguideNode, "coords", pwg->coords);
//
//           addXML(rwgCrossings,
//                  for (auto& rwg : pwg->routerWaveguideCrossings) {
//                      addXML(routerWaveguide, routerWaveguideNode->SetAttribute("id", rwg->id))
//                  }
//                  )
//
//           if (pwg->laserSource) {
//               addXML(laserSource, laserSourceNode->SetAttribute("id", pwg->laserSource->id))
//           }
//           if (pwg->sourceSplitter) {
//               addXML(sourceSplitter, sourceSplitterNode->SetAttribute("id", pwg->sourceSplitter->id))
//           }
//           if (pwg->sinkSplitter) {
//               addXML(sinkSplitter, sinkSplitterNode->SetAttribute("id", pwg->sinkSplitter->id))
//           }
//           if (pwg->modulatorArray) {
//               addXML(endpoint, endpointNode->SetAttribute("id", pwg->modulatorArray->id)) // LEGACY: "modulatorArray"
//           }
//           )
//}
//
//void XML::WriterLegacy::writeSplitter(Structure::SplitterRef sp, XMLElement* currentNode) {
//    addXML(splitter,
//           splitterNode->SetAttribute("id", sp->id);
//
//           addXML(incomingPDNWaveguide, incomingPDNWaveguideNode->SetAttribute("id", sp->incomingPDNWaveguide->id))
//           addXML(outgoingPDNWaveguide1, outgoingPDNWaveguide1Node->SetAttribute("id", sp->outgoingPDNWaveguide1->id))
//           addXML(outgoingPDNWaveguide2, outgoingPDNWaveguide2Node->SetAttribute("id", sp->outgoingPDNWaveguide2->id))
//
//           sp->coord.toXML(splitterNode, "coord")
//           )
//}
//
//void XML::WriterLegacy::writeLaserSource(Structure::LaserSourceRef ls, XMLElement* currentNode) {
//    addXML(laserSource,
//           laserSourceNode->SetAttribute("id", ls->id);
//
//           addXML(outgoingPDNWaveguide, outgoingPDNWaveguideNode->SetAttribute("id", ls->outgoingPDNWaveguide->id))
//
//           ls->coord.toXML(laserSourceNode, "coord");
//           )
//}
//





