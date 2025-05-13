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

//void XML::Writer::write(const string& filePath) {
//    cout << "Writing XML file..." << endl;
//
//    XMLDocument doc;
//    XMLElement* root = doc.NewElement("root");
//    doc.InsertFirstChild(root);
//
//    XMLElement* currentNode = root;
//
//    if (structure) {
//        addXML(structure,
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
//    if (solution) {
//        addXML(solution,
//               /*addXML(usedWavelengths,
//                      for (Wavelength wl : solution->usedWavelengths) {
//                          addXML(wavelength, wavelengthNode->SetAttribute("id", wl))
//                      }
//                      )*/
//
//               /*addXML(cost,
//                      addXML(optimizationFunctionValue, optimizationFunctionValueNode->SetText(solution->cost.optimizationFunctionValue))
//                      // TODO: finish these values whenever Cost struct is stabilized
//                      )*/
//
//               for (auto& gru : solution->grus) { writeGRU(gru, currentNode); }
//               for (auto& ma : solution->modulatorArrays) { writeModulatorArray(ma, currentNode); }
//               for (auto& dma : solution->demodulatorArrays) { writeDemodulatorArray(dma, currentNode); }
//               for (auto& msg : solution->messages) { writeMessage(msg, currentNode); }
//               for (auto& rwg : solution->routerWaveguides) { writeRouterWaveguide(rwg, currentNode); }
//               for (auto& sp : solution->splitters) { writeSplitter(sp, currentNode); }
//               for (auto& pwg : solution->pdnWaveguides) { writePDNWaveguide(pwg, currentNode); }
//               for (auto& ls : solution->laserSources) { writeLaserSource(ls, currentNode); }
//               )
//    }
//
//    if (optimizationFunction || optimizationSettings || techParams || fRouteParameters) {
//        addXML(optimizer,
//               if (optimizationFunction) {
//                   writeParams(optimizationFunction.value(), currentNode);
//               }
//               if (optimizationSettings) {
//                   writeParams(optimizationSettings.value(), currentNode);
//               }
//               if (techParams) {
//                   writeParams(techParams.value(), currentNode);
//               }
//               if (fRouteParameters) {
//                   writeParams(fRouteParameters.value(), currentNode);
//               }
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
//void XML::Writer::writeGRU(Structure::GRURef gru, XMLElement* currentNode) {
//    addXML(gru,
//           gruNode->SetAttribute("id", gru->id);
//
//           gru->coord.toXML(currentNode, "coord");
//           )
//}
//
//void XML::Writer::writeMessage(Structure::MessageRef msg, XMLElement* currentNode) {
//    addXML(message,
//           messageNode->SetAttribute("id", msg->id);
//
//           addXML(modulatorArrays,
//                  for (auto& ma : msg->modulatorArrays) {
//                      addXML(modulatorArray, modulatorArrayNode->SetAttribute("id", ma->id));
//                  }
//                  )
//           addXML(demodulatorArrays,
//                  for (auto& dma : msg->demodulatorArrays) {
//                      addXML(demodulatorArray, demodulatorArrayNode->SetAttribute("id", dma->id));
//                  }
//                  )
//           )
//}
//
//void XML::Writer::writeModulatorArray(Structure::ModulatorArrayRef ma, XMLElement* currentNode) {
//    addXML(modulatorArray,
//           modulatorArrayNode->SetAttribute("id", ma->id);
//
//           addXML(routerWaveguide, routerWaveguideNode->SetAttribute("id", ma->routerWaveguide->id))
//
//           if (ma->pdnWaveguide) {
//               addXML(pdnWaveguide, pdnWaveguideNode->SetAttribute("id", ma->pdnWaveguide->id))
//           }
//
//           ma->coord.toXML(modulatorArrayNode, "coord");
//           )
//}
//
//void XML::Writer::writeDemodulatorArray(Structure::DemodulatorArrayRef dma, XMLElement* currentNode) {
//    addXML(demodulatorArray,
//           demodulatorArrayNode->SetAttribute("id", dma->id);
//
//           addXML(routerWaveguide, routerWaveguideNode->SetAttribute("id", dma->routerWaveguide->id))
//
//           dma->coord.toXML(demodulatorArrayNode, "coord");
//           )
//}
//
//void XML::Writer::writeRouterWaveguide(Structure::RouterWaveguideRef rwg, XMLElement* currentNode) {
//    addXML(routerWaveguide,
//           routerWaveguideNode->SetAttribute("id", rwg->id);
//
//           addXML(conns,
//                  addXML(gru,
//                         gruNode->SetAttribute("id", rwg->connGRU1().first->id);
//                         gruNode->SetAttribute("port", static_cast<int>(rwg->connGRU1().second));
//                         )
//
//                  if (rwg->connModulatorArray()) {
//                      addXML(modulatorArray,
//                             modulatorArrayNode->SetAttribute("id", rwg->connModulatorArray()->id);
//                             )
//                  }
//                  else if (rwg->connDemodulatorArray()) {
//                      addXML(demodulatorArray,
//                             demodulatorArrayNode->SetAttribute("id", rwg->connDemodulatorArray()->id);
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
//           addXML(length, lengthNode->SetText(rwg->length))
//           addXML(bendCount, bendCountNode->SetText(rwg->bendCount))
//           Coord::vectorToXML(routerWaveguideNode, "coords", rwg->coords);
//
//           addXML(pwgCrossings,
//                  for (auto& pwg : rwg->pdnWaveguideCrossings) {
//                      addXML(pdnWaveguide, pdnWaveguideNode->SetAttribute("id", pwg->id))
//                  }
//                  )
//           )
//}
//
//void XML::Writer::writePDNWaveguide(Structure::PDNWaveguideRef pwg, XMLElement* currentNode) {
//    addXML(pdnWaveguide,
//           pdnWaveguideNode->SetAttribute("id", pwg->id);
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
//               addXML(modulatorArray, modulatorArrayNode->SetAttribute("id", pwg->modulatorArray->id))
//           }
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
//           )
//}
//
//void XML::Writer::writeSplitter(Structure::SplitterRef sp, XMLElement* currentNode) {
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
//void XML::Writer::writeLaserSource(Structure::LaserSourceRef ls, XMLElement* currentNode) {
//    addXML(laserSource,
//           laserSourceNode->SetAttribute("id", ls->id);
//
//           addXML(outgoingPDNWaveguide, outgoingPDNWaveguideNode->SetAttribute("id", ls->outgoingPDNWaveguide->id))
//
//           ls->coord.toXML(laserSourceNode, "coord");
//           )
//}
//
//
//void XML::Writer::writeGRU(Solution::GRURef gru, XMLElement* currentNode) {
//    addXML(gru,
//           gruNode->SetAttribute("id", gru->id);
//
//           /*addXML(feasible, feasibleNode->SetText(gru->hasFeasibleConfiguration))
//           addXML(configuration,
//                  addXML(centerCrossingH, centerCrossingHNode->SetText(gru->config.centerCrossingH));
//                  addXML(centerCrossingV, centerCrossingVNode->SetText(gru->config.centerCrossingV));
//                  addXML(corners,
//                         addXML(TL, TLNode->SetText(gru->config.corner(GRU::Corner::TopLeft).rawValue()));
//                         addXML(TR, TRNode->SetText(gru->config.corner(GRU::Corner::TopRight).rawValue()));
//                         addXML(BL, BLNode->SetText(gru->config.corner(GRU::Corner::BottomLeft).rawValue()));
//                         addXML(BR, BRNode->SetText(gru->config.corner(GRU::Corner::BottomRight).rawValue()));
//                         )
//                  )
//           addXML(messagesUsingGRU,
//                  for (auto& msg : gru->messagesUsingGRU) {
//                      addXML(message, messageNode->SetAttribute("id", msg->id));
//                  }
//                  )*/ // TODO: changed
//           )
//}
//
//void XML::Writer::writeMessage(Solution::MessageRef msg, XMLElement* currentNode) {
//    addXML(message,
//           messageNode->SetAttribute("id", msg->id);
//
//           addXML(wavelength, wavelengthNode->SetAttribute("id", msg->wavelength().value()))
//           addXML(waveguides,
//                  for (auto& rwg : msg->path().routerWaveguides()) {
//                      addXML(waveguide, waveguideNode->SetAttribute("id", rwg->id));
//                  }
//                  )
//           addXML(grus,
//                  for (auto& gru : msg->path().GRUs()) {
//                      addXML(gru, gruNode->SetAttribute("id", gru->id));
//                  }
//                  )
//           )
//}
//
//void XML::Writer::writeModulatorArray(Solution::ModulatorArrayRef ma, XMLElement* currentNode) {
//    addXML(modulatorArray,
//           modulatorArrayNode->SetAttribute("id", ma->id);
//
//           addXML(messagesSent,
//                  for (auto& msg : ma->messagesSent()) {
//                      addXML(message, messageNode->SetAttribute("id", msg->id));
//                  }
//                  )
//
//           //if (solution->cost.isFeasible()) {
///*               addXML(insertionLossPerWavelength,
//                      const auto vector = ma->insertionLossPerWavelength();
//                      for (int i = 0; i < vector.size(); i++) {
//                          auto& info = vector[i];
//                          if (info.first) {
//                              addXML(wavelength,
//                                     wavelengthNode->SetAttribute("id", i);
//                                     wavelengthNode->SetText(info.first);
//                                     );
//                          }
//                      }
//                      )*/
//           //} // TODO: changed
//           )
//}
//
//void XML::Writer::writeDemodulatorArray(Solution::DemodulatorArrayRef dma, XMLElement* currentNode) {
//    addXML(demodulatorArray,
//           demodulatorArrayNode->SetAttribute("id", dma->id);
//
//           addXML(messagesReceived,
//                  for (auto& msg : dma->messagesReceived()) {
//                      addXML(message, messageNode->SetAttribute("id", msg->id));
//                  }
//                  )
//           )
//}
//
//void XML::Writer::writeRouterWaveguide(Solution::RouterWaveguideRef rwg, XMLElement* currentNode) {
//    addXML(routerWaveguide,
//           routerWaveguideNode->SetAttribute("id", rwg->id);
//
//           //addXML(feasible, feasibleNode->SetText(rwg->isFeasible())) // TODO: changed
//           /*addXML(messagesUsingWaveguide,
//                  for (auto& msg : rwg->messagesUsingWaveguide) {
//                      addXML(message, messageNode->SetAttribute("id", msg->id));
//                  }
//                  )*/
//           )
//}
//
//void XML::Writer::writePDNWaveguide(Solution::PDNWaveguideRef pwg, XMLElement* currentNode) {
//    addXML(pdnWaveguide,
//           pdnWaveguideNode->SetAttribute("id", pwg->id);
//
//           addXML(used, usedNode->SetText(pwg->isUsed()))
//           )
//}
//
//void XML::Writer::writeSplitter(Solution::SplitterRef sp, XMLElement* currentNode) {
//    addXML(splitter,
//           splitterNode->SetAttribute("id", sp->id);
//
//           //if (solution->cost.isFeasible()) {
///*               addXML(required, requiredNode->SetText(sp->isRequired()))
//               addXML(insertionLossPerWavelength,
//                      const auto vector = sp->insertionLossPerWavelength();
//                      for (int i = 0; i < vector.size(); i++) {
//                          auto& info = vector[i];
//                          if (info.first) {
//                              addXML(wavelength,
//                                     wavelengthNode->SetAttribute("id", i);
//                                     wavelengthNode->SetText(info.first);
//                                     );
//                          }
//                      }
//                      )*/
//           //} // TODO: changed
//           )
//}
//
//void XML::Writer::writeLaserSource(Solution::LaserSourceRef ls, XMLElement* currentNode) {
//    addXML(laserSource,
//           laserSourceNode->SetAttribute("id", ls->id);
//
//           //if (solution->cost.isFeasible()) {
///*               addXML(insertionLossPerWavelength,
//                      const auto vector = ls->insertionLossPerWavelength();
//                      for (int i = 0; i < vector.size(); i++) {
//                          auto& info = vector[i];
//                          if (info.first) {
//                              addXML(wavelength,
//                                     wavelengthNode->SetAttribute("id", i);
//                                     wavelengthNode->SetText(info.first);
//                                     );
//                          }
//                      }
//                      )*/
//           //} // TODO: changed
//           )
//}
//
//
//void XML::Writer::writeParams(Optimizer::OptimizationFunction p, XMLElement* currentNode) {
//    addXML(optimizationFunction,
//           addXML(power_electric_MRRThermalTuning, currentNode->SetText(p.power_electric_MRRThermalTuning))
//           addXML(power_electric_modulatorArrays, currentNode->SetText(p.power_electric_modulatorArrays))
//           addXML(power_electric_demodulatorArrays, currentNode->SetText(p.power_electric_demodulatorArrays))
//           addXML(power_optic_onChip_powerPerWavelength, currentNode->SetText(p.power_optic_onChip_powerPerWavelength))
//           addXML(power_optic_onChip_powerPerSource, currentNode->SetText(p.power_optic_onChip_powerPerSource))
//           addXML(power_optic_offChip_powerPerWavelength, currentNode->SetText(p.power_optic_offChip_powerPerWavelength))
//           addXML(power_optic_offChip_powerPerSource, currentNode->SetText(p.power_optic_offChip_powerPerSource))
//           )
//}
//
//void XML::Writer::writeParams(Optimizer::MainOptimizationParams p, XMLElement* currentNode) {
//    addXML(settings,
//           addXML(maxIterations, currentNode->SetText(p.maxIterations))
//           addXML(autosaveDelayInIterations, currentNode->SetText(p.autosaveDelayInIterations))
//           addXML(stdoutUpdateRateInSeconds, currentNode->SetText(p.stdoutUpdateRateInSeconds))
//           addXML(stdoutUpdateRateInIterations, currentNode->SetText(p.stdoutUpdateRateInIterations))
//           addXML(logProgressToExternalFile, currentNode->SetText(p.logProgressToExternalFile))
//           addXML(externalLogFilePath, currentNode->SetText(p.externalLogFilePath.c_str()))
//           addXML(xmlFilePath, currentNode->SetText(p.xmlFilePath.c_str()))
//           addXML(svgFilePath, currentNode->SetText(p.svgFilePath.c_str()))
//           )
//}
//
//void XML::Writer::writeParams(Optimizer::TechParams p, XMLElement* currentNode) {
//    addXML(lossValues, // TODO: organize this
//           addXML(propagationPerUnitLength, currentNode->SetText(p.loss.propagationPerUnitLength))
//           addXML(crossing, currentNode->SetText(p.loss.crossing))
//           addXML(drop, currentNode->SetText(p.loss.drop))
//           addXML(bending, currentNode->SetText(p.loss.bending))
//           addXML(through, currentNode->SetText(p.loss.through))
//           addXML(splitter, currentNode->SetText(p.loss.splitter))
//           addXML(modulator, currentNode->SetText(p.loss.modulator))
//           addXML(demodulator, currentNode->SetText(p.loss.demodulator))
//
//           addXML(laserEfficiency, currentNode->SetText(p.other.laserEfficiency))
//           addXML(couplingEfficiency, currentNode->SetText(p.other.couplingEfficiency))
//           addXML(receiverSensitivity, currentNode->SetText(p.other.receiverSensitivity))
//           addXML(thermalTuningPowerPerMRR, currentNode->SetText(p.other.thermalTuningPowerPerMRR))
//           addXML(modulatorPowerPerWavelength, currentNode->SetText(p.other.modulatorPowerPerWavelength))
//           addXML(demodulatorPowerPerWavelength, currentNode->SetText(p.other.demodulatorPowerPerWavelength))
//           )
//}
//
//void XML::Writer::writeParams(Optimizer::FRouteParams p, XMLElement* currentNode) {
//    /*addXML(simulatedAnnealingParameters,
//           addXML(tempScheduleIterationCount, currentNode->SetText(p.tempScheduleIterationCount))
//           addXML(tempScheduleMultiplier, currentNode->SetText(p.tempScheduleMultiplier))
//           addXML(averageDeltaValueOptFunc, currentNode->SetText(p.averageDeltaValueOptFunc))
//           addXML(averageDeltaValueSectionCount, currentNode->SetText(p.averageDeltaValueSectionCount))
//           addXML(bottleneckMessageDetectionFuzzyDelta, currentNode->SetText(p.bottleneckMessageDetectionFuzzyDelta))
//           addXML(pChooseBottleneckMessage, currentNode->SetText(p.pChooseBottleneckMessage))
//           addXML(pChooseBottleneckMessageRelated, currentNode->SetText(p.pChooseBottleneckMessageRelated))
//           addXML(pMoveChangeMessageWavelength, currentNode->SetText(p.pMoveChangeMessageWavelength))
//           addXML(pMoveChangeMessagePath, currentNode->SetText(p.pMoveChangeMessagePath))
//           addXML(pMoveChangeMessagePath_move, currentNode->SetText(p.pMoveChangeMessagePath_move))
//           addXML(pMoveChangeMessagePath_create, currentNode->SetText(p.pMoveChangeMessagePath_create))
//           addXML(pMoveChangeMessagePath_remove, currentNode->SetText(p.pMoveChangeMessagePath_remove))
//           )*/
//}
//





