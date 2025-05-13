//
//  ONoC-XML.hpp
//  psion-sa
//
//  Created by Alexandre on 30/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#ifndef ONoC_XML_hpp
#define ONoC_XML_hpp

#include "structure.hpp"
#include "solution.hpp"
#include "extra.hpp"
#include "../libs/tinyxml2/tinyxml2.h"
#include <string>
#include <optional>

namespace XML {
struct Reader {
    StructurePtr structure = nullptr;
    SolutionPtr solution = nullptr;
    // TODO: finish reading everything
    
    Reader() {};
    
    void read(const std::string& filePath);
    
private:
    void readStructureGRU(tinyxml2::XMLElement* currentNode);
    void readStructureMessage(tinyxml2::XMLElement* currentNode);
    void readStructureModulatorArray(tinyxml2::XMLElement* currentNode);
    void readStructureDemodulatorArray(tinyxml2::XMLElement* currentNode);
    void readStructureRouterWaveguide(tinyxml2::XMLElement* currentNode);
    void readStructurePDNWaveguide(tinyxml2::XMLElement* currentNode);
    void readStructureSplitter(tinyxml2::XMLElement* currentNode);
    void readStructureLaserSource(tinyxml2::XMLElement* currentNode);
    
    void readSolutionGRU(tinyxml2::XMLElement* currentNode);
    void readSolutionMessage(tinyxml2::XMLElement* currentNode);
    
    my_map<ID::RouterWaveguide, my_set<ID::PDNWaveguide>> rwgCrossings = {};
    my_map<ID::PDNWaveguide, my_set<ID::RouterWaveguide>> pwgCrossings = {};
};

struct ReaderLegacy {
    StructurePtr structure = nullptr;
    SolutionPtr solution = nullptr;
    // TODO: finish reading everything
    
    ReaderLegacy() {};
    
    void read(const std::string& filePath);
    
private:
    void readStructureGRU(tinyxml2::XMLElement* currentNode);
    void readStructureMessage(tinyxml2::XMLElement* currentNode);
    void readStructureEndpoint(tinyxml2::XMLElement* currentNode);
    void readStructureRouterWaveguide(tinyxml2::XMLElement* currentNode);
    void readStructurePDNWaveguide(tinyxml2::XMLElement* currentNode);
    void readStructureSplitter(tinyxml2::XMLElement* currentNode);
    void readStructureLaserSource(tinyxml2::XMLElement* currentNode);
    
    void readSolutionGRU(tinyxml2::XMLElement* currentNode);
    void readSolutionMessage(tinyxml2::XMLElement* currentNode);
    
    my_map<int, ID::ModulatorArray> endpointToModArrayMap = {};
    my_map<int, ID::DemodulatorArray> endpointToDemodArrayMap = {};
};

struct Writer {
    StructurePtr structure = nullptr;
    SolutionPtr solution = nullptr;
    //std::optional<Optimizer::OptimizationFunction> optimizationFunction = std::nullopt;
    //std::optional<Optimizer::MainOptimizationParams> optimizationSettings = std::nullopt;
    std::optional<TechParams> techParams = std::nullopt;
    //std::optional<Optimizer::FRouteParams> fRouteParameters = std::nullopt;
    
    Writer(StructurePtr structure = nullptr,
           SolutionPtr solution = nullptr,
           //std::optional<Optimizer::OptimizationFunction> optimizationFunction = std::nullopt,
           //std::optional<Optimizer::MainOptimizationParams> optimizationSettings = std::nullopt,
           //std::optional<Optimizer::FRouteParams> fRouteParameters = std::nullopt,
           std::optional<TechParams> techParams = std::nullopt
           ) :
    structure(structure), solution(solution),
    //optimizationFunction(optimizationFunction),
    //optimizationSettings(optimizationSettings),
    //fRouteParameters(fRouteParameters),
    techParams(techParams)
    {};
    
    Writer(//OptimizerPtr optimizer,
           StructurePtr structure = nullptr,
           SolutionPtr solution = nullptr) :
    structure(structure), solution(solution) {
        /*if (optimizer) {
         techParams = optimizer->techParams;
         optimizationSettings = optimizer->moParams;
         optimizationFunction = optimizer->optFunction;
         fRouteParameters = optimizer->frParams;
         }*/
    };
    
    void write(const std::string& filePath);
    
private:
    void writeGRU(Structure::GRURef gru, tinyxml2::XMLElement* currentNode);
    void writeMessage(Structure::MessageRef msg, tinyxml2::XMLElement* currentNode);
    void writeModulatorArray(Structure::ModulatorArrayRef ma, tinyxml2::XMLElement* currentNode);
    void writeDemodulatorArray(Structure::DemodulatorArrayRef dma, tinyxml2::XMLElement* currentNode);
    void writeRouterWaveguide(Structure::RouterWaveguideRef rwg, tinyxml2::XMLElement* currentNode);
    void writePDNWaveguide(Structure::PDNWaveguideRef pdnwg, tinyxml2::XMLElement* currentNode);
    void writeSplitter(Structure::SplitterRef sp, tinyxml2::XMLElement* currentNode);
    void writeLaserSource(Structure::LaserSourceRef ls, tinyxml2::XMLElement* currentNode);
    
    void writeGRU(Solution::GRURef gru, tinyxml2::XMLElement* currentNode);
    void writeMessage(Solution::MessageRef msg, tinyxml2::XMLElement* currentNode);
    void writeModulatorArray(Solution::ModulatorArrayRef ma, tinyxml2::XMLElement* currentNode);
    void writeDemodulatorArray(Solution::DemodulatorArrayRef dma, tinyxml2::XMLElement* currentNode);
    void writeRouterWaveguide(Solution::RouterWaveguideRef rwg, tinyxml2::XMLElement* currentNode);
    void writePDNWaveguide(Solution::PDNWaveguideRef pdnwg, tinyxml2::XMLElement* currentNode);
    void writeSplitter(Solution::SplitterRef sp, tinyxml2::XMLElement* currentNode);
    void writeLaserSource(Solution::LaserSourceRef ls, tinyxml2::XMLElement* currentNode);
    
    //void writeParams(Optimizer::OptimizationFunction p, tinyxml2::XMLElement* currentNode);
    //void writeParams(Optimizer::MainOptimizationParams p, tinyxml2::XMLElement* currentNode);
    void writeParams(TechParams p, tinyxml2::XMLElement* currentNode);
    //void writeParams(Optimizer::FRouteParams p, tinyxml2::XMLElement* currentNode);
};

struct WriterLegacy {
    StructurePtr structure = nullptr;
    SolutionPtr solution = nullptr;
    
    WriterLegacy(StructurePtr structure) : structure(structure) {};
    WriterLegacy(SolutionPtr solution) : solution(solution) {};
    WriterLegacy(StructurePtr structure, SolutionPtr solution) : structure(structure), solution(solution) {};
    
    void write(const std::string& filePath);
    
private:
    void writeGRU(Structure::GRURef gru, tinyxml2::XMLElement* currentNode);
    void writeMessage(Structure::MessageRef msg, tinyxml2::XMLElement* currentNode);
    void writeModulatorArray(Structure::ModulatorArrayRef ma, tinyxml2::XMLElement* currentNode);
    void writeDemodulatorArray(Structure::DemodulatorArrayRef dma, tinyxml2::XMLElement* currentNode);
    void writeRouterWaveguide(Structure::RouterWaveguideRef rwg, tinyxml2::XMLElement* currentNode);
    void writePDNWaveguide(Structure::PDNWaveguideRef pdnwg, tinyxml2::XMLElement* currentNode);
    void writeSplitter(Structure::SplitterRef sp, tinyxml2::XMLElement* currentNode);
    void writeLaserSource(Structure::LaserSourceRef ls, tinyxml2::XMLElement* currentNode);
};
}

#endif /* ONoC_XML_hpp */
