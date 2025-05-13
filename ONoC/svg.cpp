//
//  ONoC-SVG.cpp
//  psion-sa
//
//  Created by Alexandre on 30/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "svg.hpp"
#include <sstream>

using namespace std;
using namespace tinyxml2;

template<typename T>
std::string my_to_string(const T &n) {
    std::ostringstream oss;
    oss << n;
    string s =  oss.str();
    int dotpos = s.find_first_of('.');
    if(dotpos!=std::string::npos){
        int ipos = s.size()-1;
        while(s[ipos]=='0' && ipos>dotpos){
            --ipos;
        }
        s.erase ( ipos + 1, std::string::npos );
    }
    return s;
}

void SVG::Writer::write(const string& filePath) {
    cout << "Writing SVG file..." << endl;

    XMLDocument doc;
    XMLElement* root = createRoot(&doc, structure->dieSize.w, structure->dieSize.h);

    // Draw die
    drawRect(root, "die", 0, 0, structure->dieSize.w, structure->dieSize.h, 0, 0, colorScheme.dieBackgroundFill, colorScheme.dieBackgroundStroke, 5);

    // Create groups above die
    XMLElement* heatmapGroup = addGroup(root, "heatmap");
    XMLElement* routerGroup = addGroup(root, "router");
    XMLElement* pdnGroup = addGroup(root, "pdn");
    XMLElement* epsGroup = addGroup(root, "endpoints");
    
    // Draw heatmap
    if (heatmapInfo.resultsByWavelength.has_value() || heatmapInfo.resultsByMessage.has_value() || heatmapInfo.resultsAnimation.has_value()) {
        writeEnergyHeatmap_0(heatmapGroup);
    }
    
    // Draw router waveguides
    XMLElement* routerWgGroup = addGroup(routerGroup, "waveguides");
    for (auto& wg : structure->routerWaveguides) {
        writeRouterWaveguide(wg, routerWgGroup);
    }

    // Draw GRUs
    XMLElement* grusGroup = addGroup(routerGroup, "GRUs");
    for (auto& gru : structure->grus) {
        writeGRU(gru, addGroup(grusGroup, "gru_" + to_string(gru.id)));
    }

    // Draw messages
    if (solution) {
        XMLElement* msgsGroup = addGroup(routerGroup, "messages");
        for (Wavelength wl : solution->usedWavelengths().set()) {
            XMLElement* wlGroup = addGroup(msgsGroup, "wavelength_" + to_string(wl));

            for (auto& msg : solution->messages) {
                if (msg.wavelength() == wl) {
                    writeMessage((*structure)[msg], addGroup(wlGroup, "msg_" + to_string(msg.id)));
                }
            }
        }
    }

    // Draw pdn waveguides
    XMLElement* pdnWgGroup = addGroup(pdnGroup, "waveguides");
    for (auto& pwg : structure->pdnWaveguides) {
        writePDNWaveguide(pwg, pdnWgGroup);
    }

    // Draw splitters
    XMLElement* splittersGroup = addGroup(pdnGroup, "splitters");
    for (auto& sp : structure->splitters) {
        writeSplitter(sp, splittersGroup);
    }

    // Draw laser source
    for (auto& ls : structure->laserSources) {
        writeLaserSource(ls, pdnGroup);
    }

    // Draw modulator arrays
    for (auto& ma : structure->modulatorArrays) {
        writeModulatorArray(ma, addGroup(epsGroup, "modulatorArray_" + to_string(ma.id)));
    }
    // Draw modulator arrays
    for (auto& dma : structure->demodulatorArrays) {
        writeDemodulatorArray(dma, addGroup(epsGroup, "demodulatorArray_" + to_string(dma.id)));
    }

    // Save file
    XMLError eResult = doc.SaveFile(filePath.c_str());
    if (eResult != XML_SUCCESS) {
        cerr << " -could not save SVG file: " << eResult << endl;
    }
    else {
        cout << " -done" << endl;
    }
}

void SVG::Writer::writeEnergyHeatmap_0(XMLElement* currentNode) {
    if (heatmapInfo.resultsByWavelength.has_value() || heatmapInfo.resultsByMessage.has_value()) {
        for (Wavelength wl : solution->usedWavelengths().set()) {
            XMLElement* wlGroup = addGroup(currentNode, "wavelength_" + to_string(wl));
            writeEnergyHeatmap_1(wl, wlGroup);
        }
    }
    
    if (heatmapInfo.resultsByWavelength.has_value() || heatmapInfo.resultsByMessage.has_value()) {
        XMLElement* totalGroup = addGroup(currentNode, "total");
        
        auto values = [&]() {
            if (heatmapInfo.resultsByWavelength.has_value()) {
                return heatmapInfo.resultsByWavelength.value().rowwise().sum();
            }
            else if (heatmapInfo.resultsByMessage.has_value()) {
                return heatmapInfo.resultsByMessage.value().rowwise().sum();
            }
            else {
                FATAL("XXXX");
            }
        }();
        
        XMLElement* signalGroup = addGroup(totalGroup, "signal"); {
            writeEnergyHeatmap_2(values, Xtalk::PowerType::Signal, true, signalGroup);
        }
        
        XMLElement* noiseGroup = addGroup(totalGroup, "noise"); {
            writeEnergyHeatmap_2(values, Xtalk::PowerType::Noise, true, noiseGroup);
        }
    }
    
    if (heatmapInfo.resultsAnimation.has_value()) {
        XMLElement* animationGroup = addGroup(currentNode, "animation");
        
        XMLElement* simplifiedGroup = addGroup(animationGroup, "total_noise_only"); {
            for (int i = 0; i < heatmapInfo.resultsAnimation.value().cols(); i++) {
                XMLElement* frameGroup = addGroup(simplifiedGroup, "frame_" + to_string(i));
                writeEnergyHeatmap_2(heatmapInfo.resultsAnimation.value().col(i), Xtalk::PowerType::Noise, false, frameGroup);
            }
        }
        
        XMLElement* fullGroup = addGroup(animationGroup, "all_info"); {
            for (int i = 0; i < heatmapInfo.resultsAnimation.value().cols(); i++) {
                XMLElement* frameGroup = addGroup(fullGroup, "frame_" + to_string(i)); {
                    XMLElement* signalGroup = addGroup(frameGroup, "signal"); {
                        writeEnergyHeatmap_2(heatmapInfo.resultsAnimation.value().col(i), Xtalk::PowerType::Signal, true, signalGroup);
                    }
                    
                    XMLElement* noiseGroup = addGroup(frameGroup, "noise"); {
                        writeEnergyHeatmap_2(heatmapInfo.resultsAnimation.value().col(i), Xtalk::PowerType::Noise, true, noiseGroup);
                    }
                }
            }
        }
    }
}

void SVG::Writer::writeEnergyHeatmap_1(Wavelength wl, XMLElement* currentNode) {
    if (heatmapInfo.resultsByMessage.has_value()) {
        XMLElement* messagesGroup = addGroup(currentNode, "messages");
        
        for (auto& msg : solution->messages) {
            if (msg.wavelength() == wl) {
                XMLElement* msgGroup = addGroup(messagesGroup, "msg_" + to_string(msg.id)); {
                    XMLElement* signalGroup = addGroup(msgGroup, "signal"); {
                        writeEnergyHeatmap_2(heatmapInfo.resultsByMessage.value().col(msg.id), Xtalk::PowerType::Signal, true, signalGroup);
                    }
                    
                    XMLElement* noiseGroup = addGroup(msgGroup, "noise"); {
                        writeEnergyHeatmap_2(heatmapInfo.resultsByMessage.value().col(msg.id), Xtalk::PowerType::Noise, true, noiseGroup);
                    }
                }
            }
        }
    }
    
    if (heatmapInfo.resultsByWavelength.has_value() || heatmapInfo.resultsByMessage.has_value()) {
        XMLElement* totalGroup = addGroup(currentNode, "total");
        
        Xtalk::ResultsMat values;
        
        if (heatmapInfo.resultsByWavelength.has_value()) {
            values = heatmapInfo.resultsByWavelength.value().col(wl);
        }
        else if (heatmapInfo.resultsByMessage.has_value()) {
            values = heatmapInfo.resultsByMessage.value().col(0) * 0; // Trick to initialize with the correct size
            
            for (auto& msg : solution->messages) {
                if (msg.wavelength() == wl) {
                    values += heatmapInfo.resultsByMessage.value().col(msg.id);
                }
            }
        }
        else {
            FATAL("XXXX");
        }
        
        XMLElement* signalGroup = addGroup(totalGroup, "signal"); {
            writeEnergyHeatmap_2(values, Xtalk::PowerType::Signal, true, signalGroup);
        }
        
        XMLElement* noiseGroup = addGroup(totalGroup, "noise"); {
            writeEnergyHeatmap_2(values, Xtalk::PowerType::Noise, true, noiseGroup);
        }
    }
}

void SVG::Writer::writeEnergyHeatmap_2(Xtalk::ResultsMat values, Xtalk::PowerType powerType, bool drawDirections, XMLElement* currentNode) {
    auto& matrixType = heatmapInfo.matrixType;
    auto& ordering = heatmapInfo.ordering;
    
    auto valuesByWaveguide = fixed_size_map<Structure::RouterWaveguideRef, double>(structure->routerWaveguides.size());
    auto directions = fixed_size_map<Structure::RouterWaveguideRef, Structure::GRURef>(structure->routerWaveguides.size());
    
    // Calculate sum
    valuesByWaveguide.clear();
    directions.clear();
    
    for (auto& rwg : structure->routerWaveguides) {
        valuesByWaveguide.set(rwg, values(ordering.rwgIndex(rwg, matrixType, powerType, false)) + values(ordering.rwgIndex(rwg, matrixType, powerType, true)));
    }
    
    // Get max
    double max = numeric_limits<double>::lowest();
    for (auto& rwg : structure->routerWaveguides) {
        if (valuesByWaveguide.contains(rwg)) {
            double value = valuesByWaveguide.get(rwg);
            if (max < value) {
                max = value;
            }
        }
    }
    
    // Draw sum
    writeEnergyHeatmap_3(valuesByWaveguide, directions, powerType, max, drawDirections ? addGroup(currentNode, "sum") : currentNode);
    
    // Draw directions
    if (drawDirections) {
        // Direction 1
        valuesByWaveguide.clear();
        directions.clear();
        
        for (auto& rwg : structure->routerWaveguides) {
            valuesByWaveguide.set(rwg, values(ordering.rwgIndex(rwg, matrixType, powerType, false)));
            
            if (rwg.connGRU2().has_value()) {
                directions.set(rwg, rwg.connGRU2().value().first); // TODO: there is a bug here somewhere, one of the dir_1/dir_2 folders contains all mod/demod waveguides, whereas half of these waveguides should be in the other folder
            }
        }
        
        writeEnergyHeatmap_3(valuesByWaveguide, directions, powerType, max, addGroup(currentNode, "dir_1"));
                
        // Direction 2
        valuesByWaveguide.clear();
        directions.clear();
        
        for (auto& rwg : structure->routerWaveguides) {
            valuesByWaveguide.set(rwg, values(ordering.rwgIndex(rwg, matrixType, powerType, true)));
            
            directions.set(rwg, rwg.connGRU1().first);
        }
        
        writeEnergyHeatmap_3(valuesByWaveguide, directions, powerType, max, addGroup(currentNode, "dir_2"));
    }
}

void SVG::Writer::writeEnergyHeatmap_3(fixed_size_map<Structure::RouterWaveguideRef, double> values, fixed_size_map<Structure::RouterWaveguideRef, Structure::GRURef> directions, Xtalk::PowerType powerType, double maxValue, XMLElement* currentNode) {
    for (auto& rwg : structure->routerWaveguides) {
        if (values.contains(rwg)) {
            double value = values.get(rwg);
            if (value == 0) { continue; }
            
            auto color = colorScheme.heatmapColor(powerType, value / maxValue);
            
            drawWaveguide(currentNode, "wg_" + to_string(rwg.id) + " v=" + my_to_string(value), rwg.coords, sizeValues.GRUSize / 2, color, sizeValues.heatmapWaveguideWidth);
            
            if (directions.contains(rwg)) {
                auto gru = directions.get(rwg);
                
                auto centerPoint = gru->coord;
                auto portPoint = gru->coordForPort(gru->portForWaveguide(rwg).value());
                
                auto vectorPortToCenter = centerPoint - portPoint;
                auto vectorPerpendicular = Coord(vectorPortToCenter.y, -vectorPortToCenter.x);
                                
                auto points = vector<Coord>({
                    portPoint + vectorPortToCenter * 0.8,
                    portPoint - vectorPortToCenter * 0.05 + vectorPerpendicular * 0.5,
                    portPoint - vectorPortToCenter * 0.05 - vectorPerpendicular * 0.5,
                });
                drawPolygon(currentNode, "gru_" + to_string(gru.id), points, color, Color::transparent(), 0);
            }
        }
    }
}

void SVG::Writer::writeGRU(Structure::GRURef gru, XMLElement* currentNode) {
    int r = sizeValues.GRUSize / 2;
    Coord center = gru->coord;

    // Draw border
    drawRect(currentNode, "border", center.x - r, center.y - r, 2*r, 2*r, sizeValues.GRUSize / 7, sizeValues.GRUSize / 7, colorScheme.GRUBackgroundFill, colorScheme.GRUBackgroundStroke, 1);

    if (!solution) { return; }
    Solution::GRURef solGRU = (*solution)[gru];

    if (!solGRU->feasibleConfigurationCount()) { // GRUs will always be feasible, but still
        drawRect(currentNode, "infeasible", center.x - r, center.y - r, 2*r, 2*r, sizeValues.GRUSize / 7, sizeValues.GRUSize / 7, colorScheme.GRUBackgroundStroke, Color::transparent(), 0);
        return;
    }
    
    auto& config = solGRU->chosenConfiguration();
    
    // Draw port connections to center
    for (auto& port : GRU::Port::all) {
        Coord portPosition = gru->coordForPort(port);
        GRU::Corner corner1 = port.adjacentCorners().first;
        GRU::Corner corner2 = port.adjacentCorners().second;

        if (gru->portIsConnected(port) &&
            (*solution)[gru->waveguideForPort(port)].isUsed() &&
            !config.corner(corner1).hasBend() &&
            !config.corner(corner2).hasBend()) {
            drawLine(currentNode, "line",
                     portPosition.x,
                     portPosition.y,
                     (center.x * 2 + portPosition.x) / 3,
                     (center.y * 2 + portPosition.y) / 3,
                     colorScheme.routerWaveguideUsed,
                     sizeValues.routerWaveguideWidth);
        }
    }
    
    // Draw center crossing
    if (config.centerCrossingH) {
        drawLine(currentNode, "line",
                 (gru->coordForPort(GRU::Port::Left).x * 2 + center.x) / 3,
                 (gru->coordForPort(GRU::Port::Left).y * 2 + center.y) / 3,
                 (gru->coordForPort(GRU::Port::Right).x * 2 + center.x) / 3,
                 (gru->coordForPort(GRU::Port::Right).y * 2 + center.y) / 3,
                 colorScheme.routerWaveguideUsed,
                 sizeValues.routerWaveguideWidth);
    }
    
    if (config.centerCrossingV) {
        drawLine(currentNode, "line",
                 (gru->coordForPort(GRU::Port::Top).x * 2 + center.x) / 3,
                 (gru->coordForPort(GRU::Port::Top).y * 2 + center.y) / 3,
                 (gru->coordForPort(GRU::Port::Bottom).x * 2 + center.x) / 3,
                 (gru->coordForPort(GRU::Port::Bottom).y * 2 + center.y) / 3,
                 colorScheme.routerWaveguideUsed,
                 sizeValues.routerWaveguideWidth);
    }
    
    // Draw MRRs and corner bends
    for (auto& c : GRU::Corner::all) {
        if (config.corner(c).hasBend()) {
            drawGRUCornerBend(currentNode, gru, c, colorScheme.routerWaveguideUsed, sizeValues.routerWaveguideWidth);
        }
        else if (config.corner(c).hasMRR()) {
            Coord p1 = gru->coordForPort(c.adjacentPorts().first);
            Coord p2 = gru->coordForPort(c.adjacentPorts().second);
            drawCircle(currentNode,
                       "mrr_" + to_string(c),
                       (p1.x + p2.x) / 2,
                       (p1.y + p2.y) / 2,
                       sizeValues.MRRRadius,
                       //colorforWavelength((*solution)[config.corner(c).MRRMessageID()].wavelength().value()), // TODO: temporary
                       colorforWavelength(config.corner(c).MRRMessageID()), // TODO: temporary
                       Color::transparent(),
                       0);
        }
    }
    
    if (solution) {
        for (auto& corner : GRU::Corner::all) {
            auto p1 = corner.adjacentPorts().first;
            auto p2 = corner.adjacentPorts().second;

            if (solGRU->costs.count(p1 * 1000 + p2)) {
                Coord c1 = gru->coordForPort(p1);
                Coord c2 = gru->coordForPort(p2);

                auto cost = my_to_string(solGRU->costs[p1 * 1000 + p2]);
                drawText(currentNode, cost, (c1.x + c2.x) / 2, (c1.y + c2.y) / 2, cost);
            }
        }

        auto p1 = GRU::Port::Left;
        auto p2 = GRU::Port::Right;
        if (solGRU->costs.count(p1 * 1000 + p2)) {
            Coord c2 = gru->coordForPort(GRU::Port::Left);
            auto cost = my_to_string(solGRU->costs[p1 * 1000 + p2]);
            drawText(currentNode, cost, (gru->coord.x + c2.x) / 2, (gru->coord.y + c2.y) / 2, cost);
        }

        p1 = GRU::Port::Top;
        p2 = GRU::Port::Bottom;
        if (solGRU->costs.count(p1 * 1000 + p2)) {
            Coord c2 = gru->coordForPort(GRU::Port::Bottom);
            auto cost = my_to_string(solGRU->costs[p1 * 1000 + p2]);
            drawText(currentNode, cost, (gru->coord.x + c2.x) / 2, (gru->coord.y + c2.y) / 2, cost);
        }
    }
}

void SVG::Writer::writeMessage(Structure::MessageRef msg, XMLElement* currentNode) {
    if (!solution) { return; }

    Solution::MessageRef solMsg = (*solution)[msg];
    Color color = colorforWavelength(solMsg->wavelength().value());

    // Draw waveguides
    for (auto& rwg : solMsg->usedRwgs) { // TODO: temporary (should be path_var.routerWaveguides() )
        drawWaveguide(currentNode, "wg_" + to_string(rwg->id), rwg->coords, sizeValues.GRUSize / 2, color, sizeValues.messagePathWidth);
    }

    // Draw path inside GRUs
    for (auto& structGRU : solMsg->usedGRUs) { // TODO: temporary (should be path_var.GRUs() )
        Solution::GRURef gru = (*solution)[structGRU];
        
        if (gru->feasibleConfigurationCount()) {
            GRU::InternalPath path = gru->internalPathOfMessage(msg);

            switch (path.option) {
                case GRU::InternalPath::Horizontal: {
                    Coord p1, p2;
                    p1 = structGRU->coordForPort(GRU::Port::Left);
                    p2 = structGRU->coordForPort(GRU::Port::Right);
                    drawLine(currentNode, "line", p1.x, p1.y, p2.x, p2.y, color, sizeValues.messagePathWidth);
                } break;

                case GRU::InternalPath::Vertical: {
                    Coord p1, p2;
                    p1 = structGRU->coordForPort(GRU::Port::Top);
                    p2 = structGRU->coordForPort(GRU::Port::Bottom);
                    drawLine(currentNode, "line", p1.x, p1.y, p2.x, p2.y, color, sizeValues.messagePathWidth);
                } break;

                case GRU::InternalPath::DirectMRR:
                case GRU::InternalPath::CornerBend: {
                    drawGRUCornerBend(currentNode, structGRU, path.corner.value(), color, sizeValues.messagePathWidth);
                } break;

                case GRU::InternalPath::OppositeMRR: {
                    GRU::Corner entryExitCorner = path.corner.value();
                    GRU::Corner ringCorner = entryExitCorner.opposite();

                    Coord pEntry, pExit;
                    Coord pAfterEntry, pBeforeExit;

                    pAfterEntry = structGRU->coordForPort(ringCorner.adjacentPorts().first);
                    pBeforeExit = structGRU->coordForPort(ringCorner.adjacentPorts().second);

                    pEntry = structGRU->coordForPort(ringCorner.adjacentPorts().first.opposite());
                    pExit = structGRU->coordForPort(ringCorner.adjacentPorts().second.opposite());

                    stringstream ss;
                    ss << "M" << pEntry.x << "," << pEntry.y << " ";
                    ss << "L" << (pEntry.x + 3 * pAfterEntry.x) / 4 << "," << (pEntry.y + 3 * pAfterEntry.y) / 4 << " ";
                    ss << "A" << (Structure::GRU::size / 2 / 2 - 2) << "," << (Structure::GRU::size / 2 / 2 - 2) << " 0 1," << ((ringCorner == GRU::Corner::TopLeft || ringCorner == GRU::Corner::BottomRight) ? "0" : "1") << " ";
                    ss << (pExit.x + 3 * pBeforeExit.x) / 4 << "," << (pExit.y + 3 * pBeforeExit.y) / 4 << " ";
                    ss << "L" << pExit.x << "," << pExit.y << " ";
                    drawPath(currentNode, "path", ss.str(), color, sizeValues.messagePathWidth);
                } break;

                case GRU::InternalPath::NotInside:
                    break;

                default: FATAL("Switch statement reached impossible default option");
            }
        }
    }
}

void SVG::Writer::writeModulatorArray(Structure::ModulatorArrayRef ma, XMLElement* currentNode) {
    double x = ma->coord.x;
    double y = ma->coord.y;
    bool used = solution ? (*solution)[ma].messagesSent().size() : true;
    drawPolygon(currentNode, "polygon", {{x-sizeValues.endpointRadius, y}, {x, y-sizeValues.endpointRadius}, {x+sizeValues.endpointRadius, y}, {x, y+sizeValues.endpointRadius}},
                colorScheme.modulatorArrayBackgroundFill, used ? colorScheme.modulatorArrayBackgroundUsedStroke : colorScheme.modulatorArrayBackgroundUnusedStroke, 3);
    drawText(currentNode, "label", x-6, y+4, to_string(ma->id));
}

void SVG::Writer::writeDemodulatorArray(Structure::DemodulatorArrayRef dma, XMLElement* currentNode) {
    double x = dma->coord.x;
    double y = dma->coord.y;
    bool used = solution ? (*solution)[dma].receivesMessages() : true;
    drawPolygon(currentNode, "polygon", {{x-sizeValues.endpointRadius, y}, {x, y-sizeValues.endpointRadius}, {x+sizeValues.endpointRadius, y}, {x, y+sizeValues.endpointRadius}},
                colorScheme.demodulatorArrayBackgroundFill, used ? colorScheme.demodulatorArrayBackgroundUsedStroke : colorScheme.demodulatorArrayBackgroundUnusedStroke, 3);
    drawText(currentNode, "label", x-6, y+4, to_string(dma->id));
}

void SVG::Writer::writeRouterWaveguide(Structure::RouterWaveguideRef rwg, XMLElement* currentNode) {
    bool used = solution ? (*solution)[rwg].isUsed() : true;
    drawWaveguide(currentNode, "wg_" + to_string(rwg->id), rwg->coords, sizeValues.GRUSize / 2, used ? colorScheme.routerWaveguideUsed : colorScheme.routerWaveguideUnused, sizeValues.routerWaveguideWidth);
}

void SVG::Writer::writePDNWaveguide(Structure::PDNWaveguideRef pwg, XMLElement* currentNode) {
    bool used = solution ? (*solution)[pwg].isUsed() : true;
    drawWaveguide(currentNode, "pdnwg_" + to_string(pwg->id), pwg->coords, 0, used ? colorScheme.PDNWaveguideUsed : colorScheme.PDNWaveguideUnused, sizeValues.PDNWaveguideWidth);
}

void SVG::Writer::writeSplitter(Structure::SplitterRef sp, XMLElement* currentNode) {
    bool passthrough = solution ? (*solution)[sp].isPassthrough() : false;
    drawCircle(currentNode, "splitter_" + to_string(sp->id), sp->coord.x, sp->coord.y, sizeValues.splitterRadius, colorScheme.splitterFill,
               passthrough ? colorScheme.splitterNotRequiredStroke : colorScheme.splitterRequiredStroke, sizeValues.splitterStrokeWidth);
}

void SVG::Writer::writeLaserSource(Structure::LaserSourceRef ls, XMLElement* currentNode) {
    double x = ls->coord.x;
    double y = ls->coord.y;
    drawPolygon(currentNode, "laserSource_" + to_string(ls->id),
                {{x-sizeValues.laserSourceRadius, y}, {x, y-sizeValues.laserSourceRadius}, {x+sizeValues.laserSourceRadius, y}, {x, y+sizeValues.laserSourceRadius}},
                colorScheme.laserSourceFill, colorScheme.laserSourceStroke, 3);
}


XMLElement* SVG::Writer::createRoot(XMLDocument* doc, double width, double height) {
    XMLElement* root = doc->NewElement("svg");
    root->SetAttribute("width", width);
    root->SetAttribute("height", height);
    root->SetAttribute("xmlns", "http://www.w3.org/2000/svg");
    root->SetAttribute("version", "1.1");
    doc->InsertFirstChild(root);
    return root;
}

XMLElement* SVG::Writer::addGroup(XMLElement* currentNode, const string& id) {
    XMLElement* group;
    addXML(g,
           gNode->SetAttribute("id", id.c_str());
           group = gNode;
           )
    return group;
}


void SVG::Writer::drawRect(XMLElement* currentNode, const string& id, double x, double y, double w, double h, double rx, double ry, Color fill, Color stroke, double stroke_width) {
    addXML(rect,
           rectNode->SetAttribute("id", id.c_str());
           rectNode->SetAttribute("x", x);
           rectNode->SetAttribute("y", y);
           rectNode->SetAttribute("width", w);
           rectNode->SetAttribute("height", h);
           rectNode->SetAttribute("rx", rx);
           rectNode->SetAttribute("ry", ry);
           rectNode->SetAttribute("fill", fill.toString().c_str());
           rectNode->SetAttribute("stroke", stroke.toString().c_str());
           rectNode->SetAttribute("stroke-width", stroke_width);
           )
}

void SVG::Writer::drawCircle(XMLElement* currentNode, const string& id, double x, double y, double r, Color fill, Color stroke, double stroke_width) {
    addXML(circle,
           circleNode->SetAttribute("id", id.c_str());
           circleNode->SetAttribute("cx", x);
           circleNode->SetAttribute("cy", y);
           circleNode->SetAttribute("r", r);
           circleNode->SetAttribute("fill", fill.toString().c_str());
           circleNode->SetAttribute("stroke", stroke.toString().c_str());
           circleNode->SetAttribute("stroke-width", stroke_width);
           )
}

void SVG::Writer::drawText(XMLElement* currentNode, const string& id, double x, double y, const string& text, Color fill, int font_size, const string& font_family, const string& font_weight) {
    addXML(text,
           textNode->SetAttribute("id", id.c_str());
           textNode->SetAttribute("x", x);
           textNode->SetAttribute("y", y);
           textNode->SetAttribute("font-size", font_size);
           textNode->SetAttribute("font-family", font_family.c_str());
           textNode->SetAttribute("font-weight", font_weight.c_str());
           textNode->SetAttribute("fill", fill.toString().c_str());
           textNode->SetText(text.c_str());
           )
}

void SVG::Writer::drawLine(XMLElement* currentNode, const string& id, double x1, double y1, double x2, double y2, Color stroke, double stroke_width) {
    addXML(line,
           lineNode->SetAttribute("id", id.c_str());
           lineNode->SetAttribute("x1", x1);
           lineNode->SetAttribute("y1", y1);
           lineNode->SetAttribute("x2", x2);
           lineNode->SetAttribute("y2", y2);
           lineNode->SetAttribute("stroke", stroke.toString().c_str());
           lineNode->SetAttribute("stroke-width", stroke_width);
           lineNode->SetAttribute("stroke-linecap", "round");
           )
}

void SVG::Writer::drawPolyline(XMLElement* currentNode, const string& id, const vector<Coord>& points, Color stroke, double stroke_width) {
    stringstream sbuf;
    for (auto& p : points) {
        sbuf << p.x << "," << p.y << " ";
    }

    addXML(polyline,
           polylineNode->SetAttribute("id", id.c_str());
           polylineNode->SetAttribute("fill", "none");
           polylineNode->SetAttribute("stroke", stroke.toString().c_str());
           polylineNode->SetAttribute("stroke-width", stroke_width);
           polylineNode->SetAttribute("stroke-linecap", "round");
           polylineNode->SetAttribute("points", sbuf.str().c_str());
           )
}

void SVG::Writer::drawPolygon(XMLElement* currentNode, const string& id, const vector<Coord>& points, Color fill, Color stroke, double stroke_width) {
    stringstream sbuf;
    for (auto& p : points) {
        sbuf << p.x << "," << p.y << " ";
    }

    addXML(polygon,
           polygonNode->SetAttribute("id", id.c_str());
           polygonNode->SetAttribute("fill", fill.toString().c_str());
           polygonNode->SetAttribute("stroke", stroke.toString().c_str());
           polygonNode->SetAttribute("stroke-width", stroke_width);
           polygonNode->SetAttribute("points", sbuf.str().c_str());
           )
}

void SVG::Writer::drawPath(XMLElement* currentNode, const string& id, const string& path, Color stroke, double stroke_width) {
    addXML(path,
           pathNode->SetAttribute("id", id.c_str());
           pathNode->SetAttribute("fill", "none");
           pathNode->SetAttribute("stroke", stroke.toString().c_str());
           pathNode->SetAttribute("stroke-width", stroke_width);
           pathNode->SetAttribute("stroke-linecap", "round");
           pathNode->SetAttribute("d", path.c_str());
           )
}

void SVG::Writer::drawWaveguide(XMLElement* currentNode, const string& id, vector<Coord> coords, double ends_coords_inset, Color stroke, double stroke_width) {
    // Define path info stream
    stringstream ss;

    // Start at correct point
    coords[0] = coords[0].movedInDirection(coords[1], ends_coords_inset);
    ss << "M" << coords[0].x << "," << coords[0].y << " ";

    // Draw bends in between, if any exist
    for (int i = 1; i < coords.size() - 1; i++) {
        Coord last = coords[i - 1];
        Coord center = coords[i];
        Coord next = coords[i + 1];

        Coord centerLast = center.movedInDirection(last, sizeValues.waveguideBendRadius);
        Coord centerNext = center.movedInDirection(next, sizeValues.waveguideBendRadius);

        ss << "L" << centerLast.x << "," << centerLast.y << " ";
        ss << "Q" << center.x << "," << center.y << " ";
        ss << centerNext.x << "," << centerNext.y << " ";
    }

    // End at correct point
    long lastIndex = coords.size() - 1;
    coords[lastIndex] = coords[lastIndex].movedInDirection(coords[lastIndex - 1], ends_coords_inset);
    ss << "L" << coords[lastIndex].x << "," << coords[lastIndex].y << " ";

    drawPath(currentNode, id, ss.str(), stroke, stroke_width);
}

void SVG::Writer::drawGRUCornerBend(XMLElement* currentNode, Structure::GRURef gru, GRU::Corner corner, Color color, double stroke_width) {
    Coord p1 = gru->coordForPort(corner.adjacentPorts().first);
    Coord p2 = gru->coordForPort(corner.adjacentPorts().second);

    stringstream ss;
    ss << "M" << p1.x << "," << p1.y << " Q" << gru->coord.x << "," << gru->coord.y << " " << p2.x << "," << p2.y;
    drawPath(currentNode, "cb_" + to_string(corner), ss.str(), color, stroke_width);
}


Color SVG::Writer::colorforWavelength(Wavelength wl) {
    if (!solution) { return Color::black(); }

    long idx = distance(solution->usedWavelengths().set().begin(), find(solution->usedWavelengths().set().begin(), solution->usedWavelengths().set().end(), wl));
    double h = ((double)idx) / (double)solution->usedWavelengths().count() * 360.0;
    return Color::fromHSV(h, 1, 1);
}

