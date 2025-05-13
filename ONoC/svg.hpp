//
//  ONoC-SVG.hpp
//  psion-sa
//
//  Created by Alexandre on 30/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#ifndef ONoC_SVG_hpp
#define ONoC_SVG_hpp

#include "structure.hpp"
#include "solution.hpp"
#include "extra.hpp"
#include "xtalk.hpp"
#include "../libs/tinyxml2/tinyxml2.h"
#include <string>
#include <optional>
#include <functional>

namespace SVG {
    struct SizeValues {
        float GRUSize = Structure::GRU::size - 10; // Spacer (10) so the drawing looks nice. The real minimum size of a GRU is GRU::size (70um)
        float routerWaveguideWidth = 5;
        float messagePathWidth = routerWaveguideWidth / 2;
        float PDNWaveguideWidth = routerWaveguideWidth - 2;
        float waveguideBendRadius = Structure::GRU::size / 2;
        float MRRRadius = 10;
        float endpointRadius = 20;
        float laserSourceRadius = 100;
        float splitterRadius = 10;
        float splitterStrokeWidth = PDNWaveguideWidth + 3;
        float heatmapWaveguideWidth = 18;
    };
    
    struct ColorScheme {
        Color PDNWaveguideUsed = Color(255, 30, 30);
        Color PDNWaveguideUnused = Color(255, 190, 190);
        Color routerWaveguideUsed = Color::black();
        Color routerWaveguideUnused = Color(200, 200, 200);
        Color splitterFill = Color::white();
        Color splitterNotRequiredStroke = Color(255, 180, 180);
        Color splitterRequiredStroke = Color(255, 0, 0);
        Color laserSourceFill = Color(255, 0, 0);
        Color laserSourceStroke = Color::white();
        Color GRUBackgroundFill = Color::white();
        Color GRUBackgroundStroke = Color(200, 200, 200);
        Color dieBackgroundFill = Color::white();
        Color dieBackgroundStroke = Color::black();
        Color modulatorArrayBackgroundFill = Color::white();
        Color modulatorArrayBackgroundUsedStroke = Color::black();
        Color modulatorArrayBackgroundUnusedStroke = Color(200, 200, 200);
        Color demodulatorArrayBackgroundFill = Color::white();
        Color demodulatorArrayBackgroundUsedStroke = Color::black();
        Color demodulatorArrayBackgroundUnusedStroke = Color(200, 200, 200);
        std::function<Color(Xtalk::PowerType, double)> heatmapColor = [](Xtalk::PowerType powerType, double fraction) {
            return Color::fromHSV(powerType == Xtalk::PowerType::Signal ? 120 : 0, fraction, 1);
        };
    };
    
    struct Writer {
        StructurePtr structure = nullptr;
        SolutionPtr solution = nullptr;
        
        SizeValues sizeValues = {};
        ColorScheme colorScheme = {};
        
        struct HeatmapInfo {
            Xtalk::VertexOrdering ordering;
            Xtalk::TransferMatrix::Type matrixType;
            std::optional<Xtalk::ResultsMat> resultsByMessage;
            std::optional<Xtalk::ResultsMat> resultsByWavelength;
            std::optional<Xtalk::ResultsMat> resultsAnimation;
        };
        HeatmapInfo heatmapInfo;
        
        Writer(StructurePtr structure = nullptr, SolutionPtr solution = nullptr) : structure(structure), solution(solution) {};
        
        void write(const std::string& filePath);
        
    private:
        void writeEnergyHeatmap_0(tinyxml2::XMLElement* currentNode);
        void writeEnergyHeatmap_1(Wavelength wl, tinyxml2::XMLElement* currentNode);
        void writeEnergyHeatmap_2(Xtalk::ResultsMat values, Xtalk::PowerType powerType, bool drawDirections, tinyxml2::XMLElement* currentNode);
        void writeEnergyHeatmap_3(fixed_size_map<Structure::RouterWaveguideRef, double> values, fixed_size_map<Structure::RouterWaveguideRef, Structure::GRURef> directions, Xtalk::PowerType powerType, double maxValue, tinyxml2::XMLElement* currentNode);
        
        void writeGRU(Structure::GRURef gru, tinyxml2::XMLElement* currentNode);
        void writeMessage(Structure::MessageRef msg, tinyxml2::XMLElement* currentNode);
        void writeModulatorArray(Structure::ModulatorArrayRef ma, tinyxml2::XMLElement* currentNode);
        void writeDemodulatorArray(Structure::DemodulatorArrayRef dma, tinyxml2::XMLElement* currentNode);
        void writeRouterWaveguide(Structure::RouterWaveguideRef rwg, tinyxml2::XMLElement* currentNode);
        void writePDNWaveguide(Structure::PDNWaveguideRef pdnwg, tinyxml2::XMLElement* currentNode);
        void writeSplitter(Structure::SplitterRef sp, tinyxml2::XMLElement* currentNode);
        void writeLaserSource(Structure::LaserSourceRef ls, tinyxml2::XMLElement* currentNode);
        
        tinyxml2::XMLElement* createRoot(tinyxml2::XMLDocument* doc, double width, double height);
        tinyxml2::XMLElement* addGroup(tinyxml2::XMLElement* currentNode, const std::string& id);
        
        void drawRect(tinyxml2::XMLElement* currentNode, const std::string& id, double x, double y, double w, double h, double rx, double ry, Color fill, Color stroke, double stroke_width);
        void drawCircle(tinyxml2::XMLElement* currentNode, const std::string& id, double x, double y, double r, Color fill, Color stroke, double stroke_width);
        void drawText(tinyxml2::XMLElement* currentNode, const std::string& id, double x, double y, const std::string& text, Color fill = Color::black(), int font_size = 15, const std::string& font_family = "Courier New", const std::string& font_weight = "bold");
        void drawLine(tinyxml2::XMLElement* currentNode, const std::string& id, double x1, double y1, double x2, double y2, Color stroke, double stroke_width);
        void drawPolyline(tinyxml2::XMLElement* currentNode, const std::string& id, const std::vector<Coord>& points, Color stroke, double stroke_width);
        void drawPolygon(tinyxml2::XMLElement* currentNode, const std::string& id, const std::vector<Coord>& points, Color fill, Color stroke, double stroke_width);
        void drawPath(tinyxml2::XMLElement* currentNode, const std::string& id, const std::string& path, Color stroke, double stroke_width);
        void drawWaveguide(tinyxml2::XMLElement* currentNode, const std::string& id, std::vector<Coord> coords, double ends_coords_inset, Color stroke, double stroke_width);
        void drawGRUCornerBend(tinyxml2::XMLElement* currentNode, Structure::GRURef gru, GRU::Corner corner, Color color, double stroke_width);
        
        Color colorforWavelength(Wavelength wl);
    };
    
}

#endif /* ONoC_SVG_hpp */

