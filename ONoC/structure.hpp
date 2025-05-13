//
//  ONoC-Structure.hpp
//  psion-sa
//
//  Created by Alexandre on 30/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#ifndef ONoC_Structure_hpp
#define ONoC_Structure_hpp

#include "id.hpp"
#include "gru.hpp"
#include "extra.hpp"
#include <optional>
#include <vector>


using Wavelength = int;


struct Structure;
using StructurePtr = std::shared_ptr<Structure>;

struct Structure {
    struct GRU;
    struct Message;
    struct Splitter;
    struct LaserSource;
    struct PDNWaveguide;
    struct ModulatorArray;
    struct RouterWaveguide;
    struct DemodulatorArray;
        
    using GRURef = Ref<Structure, GRU, ID::GRU>;
    using MessageRef = Ref<Structure, Message, ID::Message>;
    using SplitterRef = Ref<Structure, Splitter, ID::Splitter>;
    using LaserSourceRef = Ref<Structure, LaserSource, ID::LaserSource>;
    using PDNWaveguideRef = Ref<Structure, PDNWaveguide, ID::PDNWaveguide>;
    using ModulatorArrayRef = Ref<Structure, ModulatorArray, ID::ModulatorArray>;
    using RouterWaveguideRef = Ref<Structure, RouterWaveguide, ID::RouterWaveguide>;
    using DemodulatorArrayRef = Ref<Structure, DemodulatorArray, ID::DemodulatorArray>;
    
    template<typename Ref>
    struct Base {
        using ID = typename Ref::ID;
        Base(ID id, Structure& structure) : id(id), structure(structure) {};
        const ID id;
        Structure& structure;
        inline operator ID() { return id; }
        inline operator Ref() { return {structure, id}; }
    };
    
    struct LaserSource: public Base<LaserSourceRef> {
        using Base::Base;
        
        Coord coord = {};
        PDNWaveguideRef outgoingPDNWaveguide = {};
    };
    
    struct Splitter: public Base<SplitterRef> {
        using Base::Base;

        PDNWaveguideRef incomingPDNWaveguide = {};
        PDNWaveguideRef outgoingPDNWaveguide1 = {};
        PDNWaveguideRef outgoingPDNWaveguide2 = {};
        Coord coord = {};
    };
    
    struct PDNWaveguide: public Base<PDNWaveguideRef> {
        using Base::Base;

        double length = 0;
        int bendCount = 0;
        LaserSourceRef laserSource = {};
        SplitterRef sourceSplitter = {};
        SplitterRef sinkSplitter = {};
        ModulatorArrayRef modulatorArray = {};
        std::vector<Coord> coords = {};
        my_set<RouterWaveguideRef> routerWaveguideCrossings = {};
    };
    
    struct GRU: public Base<GRURef> {
        using Base::Base;
        
        static double size; // Width/height in um
        Coord coord = {};
        
        static RouterWaveguideRef waveguideConnectedToGRUs(const GRURef gru1, const GRURef gru2);
        std::optional<::GRU::Port> portForWaveguide(const RouterWaveguideRef wg) const;
        std::optional<::GRU::Port> portForGRU(const GRURef gru) const;
        bool portIsConnected(::GRU::Port port) const;
        RouterWaveguideRef waveguideForPort(::GRU::Port port) const;
        GRURef GRUForPort(::GRU::Port port) const;
        ModulatorArrayRef modulatorArrayForPort(::GRU::Port port) const;
        DemodulatorArrayRef demodulatorArrayForPort(::GRU::Port port) const;
        Coord coordForPort(::GRU::Port port) const;
        void setWaveguideForPort(::GRU::Port port, RouterWaveguideRef wg);
    
    private:
        RouterWaveguideRef waveguideTop = {};
        RouterWaveguideRef waveguideBottom = {};
        RouterWaveguideRef waveguideLeft = {};
        RouterWaveguideRef waveguideRight = {};
    };
    
    struct RouterWaveguide: public Base<RouterWaveguideRef> {
        RouterWaveguide(ID id, Structure& structure, GRURef gru1, ::GRU::Port gru1Port, GRURef gru2, ::GRU::Port gru2Port) : Base(id, structure), gru1(gru1), gru1Port(gru1Port), gru2(gru2), gru2Port(gru2Port) {};
        RouterWaveguide(ID id, Structure& structure, GRURef gru1, ::GRU::Port gru1Port, ModulatorArrayRef modulatorArray) : Base(id, structure), gru1(gru1), gru1Port(gru1Port), modulatorArray(modulatorArray) {};
        RouterWaveguide(ID id, Structure& structure, GRURef gru1, ::GRU::Port gru1Port, DemodulatorArrayRef demodulatorArray) : Base(id, structure), gru1(gru1), gru1Port(gru1Port), demodulatorArray(demodulatorArray) {};
        
        double length = 0;
        int bendCount = 0;
        std::vector<Coord> coords = {};
        my_set<PDNWaveguideRef> pdnWaveguideCrossings = {};
        
        static GRURef GRUConnectedToWaveguides(const RouterWaveguideRef rwg1, const RouterWaveguideRef rwg2);
        std::pair<GRURef, ::GRU::Port> connGRU1() const;
        std::optional<std::pair<GRURef, ::GRU::Port>> connGRU2() const;
        ModulatorArrayRef connModulatorArray() const;
        DemodulatorArrayRef connDemodulatorArray() const;
        bool isConnectedToGRU(const GRURef gru) const;
        GRURef otherGRU(const GRURef gru) const;
        
    private:
        GRURef gru1 = {};
        ::GRU::Port gru1Port;
        GRURef gru2 = {};
        std::optional<::GRU::Port> gru2Port = std::nullopt;
        ModulatorArrayRef modulatorArray = {};
        DemodulatorArrayRef demodulatorArray = {};
    };

    struct ModulatorArray: public Base<ModulatorArrayRef> {
        using Base::Base;

        std::vector<MessageRef> attachedMessages = {};
        RouterWaveguideRef routerWaveguide = {};
        PDNWaveguideRef pdnWaveguide = {};
        Coord coord = {};
    };
    
    struct DemodulatorArray: public Base<DemodulatorArrayRef> {
        using Base::Base;
        
        std::vector<MessageRef> attachedMessages = {};
        RouterWaveguideRef routerWaveguide = {};
        Coord coord = {};
    };
    
    struct Message: public Base<MessageRef> {
        using Base::Base;

        std::vector<ModulatorArrayRef> modulatorArrays = {};
        std::vector<DemodulatorArrayRef> demodulatorArrays = {};
        
        inline double pathLengthEstimate() const {
            return manhattanDistance(modulatorArrays[0]->coord, demodulatorArrays[0]->coord);
        }
        inline double endpointCongestionEstimate() const {
            return modulatorArrays[0]->attachedMessages.size() + demodulatorArrays[0]->attachedMessages.size();
        }
    };
    
    Structure(const Structure &) = delete;
    Structure & operator=(const Structure &) = delete;
    Structure(Structure &&) = delete;
    Structure & operator=(Structure &&) = delete;
    
    static StructurePtr newEmpty() { return std::shared_ptr<Structure>(new Structure()); };
    
    Size dieSize = Size();
    
    // Note: for these functions, the elements referenced by their ID must have been created already
    GRU& addGRU();
    Splitter& addSplitter();
    ModulatorArray& addModulatorArray();
    DemodulatorArray& addDemodulatorArray();
    LaserSource& addLaserSource();
    Message& addMessage(ID::ModulatorArray fromModulatorArray, ID::DemodulatorArray toDemodulatorArray);
    Message& addMessage(const std::vector<ID::ModulatorArray>& fromModulatorArrays, const std::vector<ID::DemodulatorArray>& toDemodulatorArrays);
    RouterWaveguide& addRouterWaveguide(ID::GRU gru, ::GRU::Port gruPort, ID::ModulatorArray modulatorArray);
    RouterWaveguide& addRouterWaveguide(ID::GRU gru, ::GRU::Port gruPort, ID::DemodulatorArray demodulatorArray);
    RouterWaveguide& addRouterWaveguide(ID::GRU gru1, ::GRU::Port gru1Port, ID::GRU gru2, ::GRU::Port gru2Port);
    PDNWaveguide& addPDNWaveguide(ID::LaserSource laserSource, ID::Splitter sinkSplitter);
    PDNWaveguide& addPDNWaveguide(ID::Splitter sourceSplitter, ID::Splitter sinkSplitter);
    PDNWaveguide& addPDNWaveguide(ID::Splitter sourceSplitter, ID::ModulatorArray modulatorArray);
    
    inline GRU& operator[](ID::GRU id) { return grus[id]; }
    inline Message& operator[](ID::Message id) { return messages[id]; }
    inline Splitter& operator[](ID::Splitter id) { return splitters[id]; }
    inline LaserSource& operator[](ID::LaserSource id) { return laserSources[id]; }
    inline PDNWaveguide& operator[](ID::PDNWaveguide id) { return pdnWaveguides[id]; }
    inline ModulatorArray& operator[](ID::ModulatorArray id) { return modulatorArrays[id]; }
    inline RouterWaveguide& operator[](ID::RouterWaveguide id) { return routerWaveguides[id]; }
    inline DemodulatorArray& operator[](ID::DemodulatorArray id) { return demodulatorArrays[id]; }
    
    inline const GRU& operator[](ID::GRU id) const { return grus[id]; }
    inline const Message& operator[](ID::Message id) const { return messages[id]; }
    inline const Splitter& operator[](ID::Splitter id) const { return splitters[id]; }
    inline const LaserSource& operator[](ID::LaserSource id) const { return laserSources[id]; }
    inline const PDNWaveguide& operator[](ID::PDNWaveguide id) const { return pdnWaveguides[id]; }
    inline const ModulatorArray& operator[](ID::ModulatorArray id) const { return modulatorArrays[id]; }
    inline const RouterWaveguide& operator[](ID::RouterWaveguide id) const { return routerWaveguides[id]; }
    inline const DemodulatorArray& operator[](ID::DemodulatorArray id) const { return demodulatorArrays[id]; }
    
    int maxWavelengthCount() const { return (int)messages.size(); }
    
    // TODO: make private, add const vector<X>& functions
    std::vector<GRU> grus = {};
    std::vector<Message> messages = {};
    std::vector<Splitter> splitters = {};
    std::vector<LaserSource> laserSources = {};
    std::vector<PDNWaveguide> pdnWaveguides = {};
    std::vector<ModulatorArray> modulatorArrays = {};
    std::vector<RouterWaveguide> routerWaveguides = {};
    std::vector<DemodulatorArray> demodulatorArrays = {};
    
private:
    Structure() {};
    
    
};

#endif /* ONoC_Structure_hpp */
