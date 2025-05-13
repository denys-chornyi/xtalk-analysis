//
//  ONoC-Solution.hpp
//  psion-sa
//
//  Created by Alexandre on 31/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#ifndef ONoC_Solution_hpp
#define ONoC_Solution_hpp

#include "id.hpp"
#include "structure.hpp"
#include "extra.hpp"
#include <optional>
#include <vector>

struct Structure;

struct Solution;
using SolutionPtr = std::shared_ptr<Solution>;

struct Solution {
    struct GRU;
    struct Message;
    struct Splitter;
    struct LaserSource;
    struct PDNWaveguide;
    struct ModulatorArray;
    struct RouterWaveguide;
    struct DemodulatorArray;

    using GRURef = Ref<Solution, GRU, ID::GRU>;
    using MessageRef = Ref<Solution, Message, ID::Message>;
    using SplitterRef = Ref<Solution, Splitter, ID::Splitter>;
    using LaserSourceRef = Ref<Solution, LaserSource, ID::LaserSource>;
    using PDNWaveguideRef = Ref<Solution, PDNWaveguide, ID::PDNWaveguide>;
    using ModulatorArrayRef = Ref<Solution, ModulatorArray, ID::ModulatorArray>;
    using RouterWaveguideRef = Ref<Solution, RouterWaveguide, ID::RouterWaveguide>;
    using DemodulatorArrayRef = Ref<Solution, DemodulatorArray, ID::DemodulatorArray>;
    
    template<typename Ref>
    struct Base {
        Base(typename Ref::ID id, Solution& solution, Structure& structure) : id(id), solution(solution), structure(structure) {};
        const typename Ref::ID id;
        Solution& solution;
        Structure& structure;
        inline operator typename Ref::ID() { return id; }
        inline operator Ref() { return {solution, id}; }
    };
    
    // TODO: create "Copyable" superclass for all these items?
    
    
    // TODO: replace with counted_set<Wavelength>
    struct WavelengthUsageCounter {
        WavelengthUsageCounter(int maxWavelengthCount) {
            usageCount = std::vector<int>(maxWavelengthCount, 0);
            usageSet = {};
        }
        
        WavelengthUsageCounter() {}
        
        inline void incrementUsage(Wavelength wl) {
            usageCount[wl]++;
            if (usageCount[wl] == 1) {
                usageSet.insert(wl);
            }
        }
        inline void decrementUsage(Wavelength wl) {
            usageCount[wl]--;
            if (usageCount[wl] == 0) {
                usageSet.erase(wl);
            }
        }
        inline bool wavelengthIsUsed(Wavelength wl) const { return usageCount[wl] > 0; }
        inline const my_set<Wavelength>& set() const { return usageSet; }
        inline int count() const { return (int)usageSet.size(); }
        
    private:
        std::vector<int> usageCount;
        my_set<Wavelength> usageSet;
    };
    
    struct LaserSource: public Base<LaserSourceRef> {
        using Base::Base;
        
        LaserSource copy(Solution& newSolution) const;
        double insertionLoss(Wavelength wavelength); // TODO: test this new insertion loss calculation code for the PDN
    };
    
    struct Splitter: public Base<SplitterRef> {
        using Base::Base;

        Splitter copy(Solution& newSolution) const;
        bool isPassthrough();
        bool requiresPower();
        double insertionLoss(Wavelength wavelength);
        
    private:
        double insertionLossDownstream1(Wavelength wavelength);
        double insertionLossDownstream2(Wavelength wavelength);
    };
    
    struct PDNWaveguide: public Base<PDNWaveguideRef> {
        using Base::Base;
        
        PDNWaveguide copy(Solution& newSolution) const;
        bool isUsed();
        double insertionLoss();
    };
    
    struct RouterWaveguide: public Base<RouterWaveguideRef> {
        RouterWaveguide(ID::RouterWaveguide id, Solution& solution, Structure& structure);

        RouterWaveguide copy(Solution& newSolution) const;
        
        bool isUsed() { return messages.size(); }
        int messageCount() { return (int)messages.size(); }
        double insertionLoss();
        const WavelengthUsageCounter& wavelengthsUsed() { return wavelengths; }
        const my_set<Structure::MessageRef>& messagesUsingWaveguide() { return messages; }
        void addMessage(const Structure::MessageRef msg);
        void removeMessage(const Structure::MessageRef msg);
        void changeWavelengthOfMessage(const Structure::MessageRef msg, std::optional<Wavelength> oldWwavelength, std::optional<Wavelength> newWavelength);
        
    private:
        WavelengthUsageCounter wavelengths;
        my_set<Structure::MessageRef> messages;
    };
    
    struct ModulatorArray: public Base<ModulatorArrayRef> {
        ModulatorArray(ID::ModulatorArray id, Solution& solution, Structure& structure);
        
        ModulatorArray copy(Solution& newSolution) const;
        
        bool requiresPower();
        double powerConsumption();
        std::vector<Structure::MessageRef> messagesSent();
        double insertionLoss(Wavelength wl);
        void changeWavelengthOfMessage(const Structure::MessageRef msg, std::optional<Wavelength> oldWwavelength, std::optional<Wavelength> newWavelength);
        
    private:
        fixed_size_map<Wavelength, Structure::MessageRef> messageForWavelength;
    };
    
    struct DemodulatorArray: public Base<DemodulatorArrayRef> {
        using Base::Base;
        
        DemodulatorArray copy(Solution& newSolution) const;
        
        bool receivesMessages();
        double powerConsumption();
        std::vector<Structure::MessageRef> messagesReceived();
    };
    
    struct GRU: public Base<GRURef> {
        using Base::Base;
        
        
        
        // TODO: temporary
        my_map<int, double> costs;
        
        
        GRU copy(Solution& newSolution) const;
        
        bool canRouteMessageBetweenPorts(::GRU::Port p1, ::GRU::Port p2, std::optional<Wavelength> usingWavelength);
        void addMessageBetweenPorts(const Structure::MessageRef msg, ::GRU::Port p1, ::GRU::Port p2);
        void removeMessage(const Structure::MessageRef msg);
        void determineFeasibleConfigurations();
        const my_set<Structure::MessageRef>& messagesUsingGRU() { return messagesUsingGRU_var; }
        ReversingFunction removeFromSolution();
        int chosenConfigurationIndex() { return chosenConfigurationIndex_var; }
        void setChosenConfigurationIndex(int index);
        inline int feasibleConfigurationCount() const { return (int)feasibleConfigurations.size(); }
        inline ::GRU::Specialized::Config& chosenConfiguration() { return feasibleConfigurations[chosenConfigurationIndex_var]; }
        std::optional<std::pair<::GRU::Port, ::GRU::Port>> portsUsedByMessage(const Structure::MessageRef msg);
        ::GRU::InternalPath internalPathOfMessage(const Structure::MessageRef msg);
        double internalInsertionLossOfMessage(const Structure::MessageRef msg);
        
    private:        
        ::GRU::Specialized::Usage usage = {};
        my_set<Structure::MessageRef> messagesUsingGRU_var;
        bool isRemovedFromSolution = false;
        int chosenConfigurationIndex_var;
        std::vector<::GRU::Specialized::Config> feasibleConfigurations;
    };
    
    struct Message: public Base<MessageRef> {
        Message(ID::Message id, Solution& solution, Structure& structure);
        
        struct Path {
            friend Message;
            
            using Node = std::pair<Structure::GRURef, ::GRU::Port>;
            
            const std::vector<Node>& nodes() const { return nodes_var; }
            const std::set<Structure::GRURef>& GRUs() const { return setGRUs; }
            inline bool containsGRU(const Structure::GRURef gru) const {
                if (!gru) { return false; }
                return contains(setGRUs, gru);
            }
            const std::set<Structure::RouterWaveguideRef>& routerWaveguides() const { return setRwgs; }
            inline bool containsRouterWaveguide(const Structure::RouterWaveguideRef rwg) const {
                if (!rwg) { return false; }
                return contains(setRwgs, rwg);
            }
            bool isEmpty() const { return nodes_var.empty(); }
            
        private:
            std::vector<Node> nodes_var;
            std::set<Structure::GRURef> setGRUs;
            std::set<Structure::RouterWaveguideRef> setRwgs;

            // These functions to be used by the owner message only
            Path() {} // TODO: this should not be used, find another option?
            Path(int GRUCount, int rwgCount);
            
            void clear();
            inline void insertNode(Path::Node node, int indexOfNodeAfterInsertion) {
                nodes_var.insert(nodes_var.begin() + indexOfNodeAfterInsertion, node);
            }
            inline void removeNodes(int exclusiveStartIndex, int exclusiveEndIndex) {
                nodes_var.erase(nodes_var.begin() + exclusiveStartIndex + 1, nodes_var.begin() + exclusiveEndIndex);
            }
            inline void appendGRU(const Structure::GRURef gru) {
                if (containsGRU(gru)) { FATAL("Trying to add a GRU to a path that already has that GRU"); }
                setGRUs.insert(gru);
            }
            inline void appendRouterWaveguide(const Structure::RouterWaveguideRef rwg) {
                if (containsRouterWaveguide(rwg)) { FATAL("Trying to add a router waveguide to a path that already has that waveguide"); }
                setRwgs.insert(rwg);
            }
            inline void removeGRU(const Structure::GRURef gru) {
                if (!containsGRU(gru)) { FATAL("Trying to remove a GRU from a path that doesn't have that GRU"); }
                setGRUs.erase(gru);
            }
            inline void removeRouterWaveguide(const Structure::RouterWaveguideRef rwg) {
                if (!containsRouterWaveguide(rwg)) { FATAL("Trying to remove a router waveguide from a path that doesn't have that waveguide"); }
                setRwgs.erase(rwg);
            }
        };
        
        Message copy(Solution& newSolution) const;
        
        double extraInsertionLoss = 0; // TODO: should be private

        const Path& path() const { return path_var; }
        const std::optional<Wavelength>& wavelength() const { return wavelength_var; }
        double insertionLoss();
        
        ReversingFunction removeFromSolution(); // TODO: should we split this? removePath and removeWavelength? That way we can calculate the impact of each separately, then directing whether we should change path or wavelength
        
        void clearPath();
        void setCompletePath(Path newPath);
        void clearPathBetweenNodeIndices(int exclusiveStartIndex, int exclusiveEndIndex);
        void insertNodeAtPathIndex(Path::Node node, int indexOfNodeAfterInsertion);
        void clearWavelength() { return setWavelength(std::nullopt); }
        void setWavelength(std::optional<Wavelength> newWavelength);
        void invalidateInsertionLossCache();
        ReversingFunction setExtraInsertionLoss(double iloss);
        ReversingFunction setExtraPathSection(Path::Node n1, Path::Node n2);
        ReversingFunction temporarilyRemoveRouterWaveguideFromPath(const Structure::RouterWaveguideRef rwg);
        ReversingFunction temporarilyRemoveGRUFromPath(const Structure::GRURef gru);
        
        // TODO: make private
        std::optional<Wavelength> wavelength_var = std::nullopt; // Goes from 0 to number_of_messages-1
        
        
        
        // TODO: temporary
        std::set<Structure::GRURef> usedGRUs;
        std::set<Structure::RouterWaveguideRef> usedRwgs;
        
    private:
        Path path_var = {};
        
        std::optional<double> cache_insertionLoss = std::nullopt;
        
        std::optional<std::pair<Path::Node, Path::Node>> extraPathSection = std::nullopt;
    };
    
    Solution(const Solution &) = delete;
    Solution & operator=(const Solution &) = delete;
    Solution(Solution &&) = delete;
    Solution & operator=(Solution &&) = delete;
    
    static SolutionPtr newEmpty(Structure& structure);
    SolutionPtr newCopy() const;
    
    Structure& structure;
    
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
    
    
    // TODO: make private, add const vector<X>& functions
    std::vector<GRU> grus = {};
    std::vector<Message> messages = {};
    std::vector<Splitter> splitters = {};
    std::vector<LaserSource> laserSources = {};
    std::vector<PDNWaveguide> pdnWaveguides = {};
    std::vector<ModulatorArray> modulatorArrays = {};
    std::vector<RouterWaveguide> routerWaveguides = {};
    std::vector<DemodulatorArray> demodulatorArrays = {};
    
    
    

    
    const WavelengthUsageCounter& usedWavelengths() { return usedWavelengths_var; }
    void changeWavelengthOfMessage(const Structure::MessageRef msg, std::optional<Wavelength> oldWwavelength, std::optional<Wavelength> newWavelength); // To be used by Message only
    
    
    
    
    std::optional<double> objectiveFunctionValue;
    void invalidateObjectiveFunctionValue() {
        std::optional<double> val = objectiveFunctionValue;
        
        objectiveFunctionValue = std::nullopt;
    }
    
    
    TechParams techParams; // TODO: no optimizer references in the solution, just have a reference to a techparams struct (ALSO, MAKE THIS A REFERENCE??)
    
    WavelengthUsageCounter usedWavelengths_var; // TODO: should be private
    
private:
    Solution(Structure& structure);
    
};

#endif /* ONoC_Solution_hpp */
