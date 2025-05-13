//
//  gru.hpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#ifndef gru_hpp
#define gru_hpp

#include "id.hpp"
#include "extra.hpp"
#include <optional>
#include <vector>
#include <string>
#include <array>

namespace GRU {

struct Corner;

struct Port {
    enum Enum { Top = 1, Right = 2, Bottom = 3, Left = 4 };
    static const std::array<Port, 4> all;
    constexpr Port() : value(Enum(0)) {};
    constexpr Port(Enum v) : value(v) {};
    operator Enum() const { return value; }
    static Port rawValue(int v) { return Port(v); }
    inline int rawValue() const { return value; }
    int arrayIndex() const; // Guarantees that the indices start at zero and are continuous
    
    std::string name() const;
    Port opposite() const;
    Port turningAroundCorner(Corner c) const;
    std::pair<Port, Port> adjacentPorts() const;
    std::pair<Corner, Corner> adjacentCorners() const;
    
private:
    Port(int v) : value(Enum(v)) {};
    Enum value;
};

struct Corner {
    enum Enum { TopLeft = 1, TopRight = 2, BottomLeft = 3, BottomRight = 4 };
    static const std::array<Corner, 4> all;
    constexpr Corner() : value(Enum(0)) {};
    constexpr Corner(Enum v) : value(v) {};
    operator Enum() const { return value; }
    static Corner rawValue(int v) { return Corner(v); }
    inline int rawValue() const { return value; }
    int arrayIndex() const; // Guarantees that the indices start at zero and are continuous
    
    static const std::array<std::pair<Corner, Corner>, 4> adjacentPairs;
    
    static std::optional<Corner> betweenPorts(const Port p1, const Port p2);
    Corner opposite() const;
    std::pair<Port, Port> adjacentPorts() const;
    std::pair<Corner, Corner> adjacentCorners() const;
    
private:
    Corner(int v) : value(Enum(v)) {};
    Enum value;
};

struct InternalPath {
    enum Option {
        NotInside = 1,
        Horizontal, Vertical,
        CornerBend, DirectMRR, OppositeMRR
    };
    
    static InternalPath notInside() { return InternalPath(NotInside, std::nullopt); };
    static InternalPath horizontal() { return InternalPath(Horizontal, std::nullopt); };
    static InternalPath vertical() { return InternalPath(Vertical, std::nullopt); };
    static InternalPath cornerBend(GRU::Corner corner) { return InternalPath(CornerBend, corner); };
    static InternalPath directMRR(GRU::Corner corner) { return InternalPath(DirectMRR, corner); };
    static InternalPath oppositeMRR(GRU::Corner corner) { return InternalPath(OppositeMRR, corner); };
    
    Option option;
    std::optional<GRU::Corner> corner;
    
private:
    InternalPath(Option option, std::optional<GRU::Corner> corner) : option(option), corner(corner) {};
};

namespace Generic {

struct Usage;

struct Config {
    struct Corner {
        friend Config;
        
        static Corner empty() { return Corner(0); }
        static Corner bend() { return Corner(1); }
        static Corner MRRForFirstMessageOnThisCorner() { return Corner(2); }
        static Corner MRRForSecondMessageOnThisCorner() { return Corner(3); }
        static Corner MRRForFirstMessageOnOppositeCorner() { return Corner(4); }
        static Corner MRRForSecondMessageOnOppositeCorner() { return Corner(5); }
        
        bool isEmpty() const { return state == 0; }
        bool hasBend() const { return state == 1; }
        bool hasMRRForFirstMessageOnThisCorner() const { return state == 2; }
        bool hasMRRForSecondMessageOnThisCorner() const { return state == 3; }
        bool hasMRRForFirstMessageOnOppositeCorner() const { return state == 4; }
        bool hasMRRForSecondMessageOnOppositeCorner() const { return state == 5; }
        bool hasMRRForAMessageOnThisCorner() const { return hasMRRForFirstMessageOnThisCorner() || hasMRRForSecondMessageOnThisCorner(); }
        bool hasMRRForAMessageOnOppositeCorner() const { return hasMRRForFirstMessageOnOppositeCorner() || hasMRRForSecondMessageOnOppositeCorner(); }
        bool hasMRR() const { return hasMRRForAMessageOnThisCorner() || hasMRRForAMessageOnOppositeCorner(); }
        
        std::string print();
        
        operator int() const { return state; }
        
    private:
        Corner(int state) : state(state) {};
        int state;
    };
    
    bool horizontal, vertical;
    Corner cornerTL, cornerTR, cornerBL, cornerBR;
    
    Config(int horizontal, int vertical, int cornerTL, int cornerTR, int cornerBL, int cornerBR) : horizontal(horizontal), vertical(vertical), cornerTL(cornerTL), cornerTR(cornerTR), cornerBL(cornerBL), cornerBR(cornerBR) {}
    Corner& corner(GRU::Corner c);
    Config rotateRight();
    Config mirrorOnVerticalAxis();
    bool isHeuristicallyAbsorbedByConfiguration(Config potentiallyBetterConfig);
    bool isFeasible();
    void print();
    bool requiredByUsage(Usage usage);
    
    static std::vector<Config> generateAllFeasible();
    static void countFeasible();
    //static std::vector<Config> generateAllFeasibleFilteredByEquivalentRotationsAndMirroring();
};

inline bool operator==(const Config& lhs, const Config& rhs) { return lhs.horizontal == rhs.horizontal && lhs.vertical == rhs.vertical && lhs.cornerTL == rhs.cornerTL && lhs.cornerTR == rhs.cornerTR && lhs.cornerBL == rhs.cornerBL && lhs.cornerBR == rhs.cornerBR; }
inline bool operator!=(const Config& lhs, const Config& rhs) { return !(lhs == rhs); }

struct Usage {
    int horizontal, vertical, cornerTL, cornerTR, cornerBL, cornerBR;
    
    Usage(int horizontal, int vertical, int cornerTL, int cornerTR, int cornerBL, int cornerBR) : horizontal(horizontal), vertical(vertical), cornerTL(cornerTL), cornerTR(cornerTR), cornerBL(cornerBL), cornerBR(cornerBR) {}
    int& corner(GRU::Corner c);
    Usage rotateRight();
    Usage mirrorOnVerticalAxis();
    bool isFeasible();
    void print();
    bool supportedByConfiguration(Config config);
    std::vector<Config> supportiveConfigurations();
    int arrayIndex() const;
    
    static constexpr int maxArrayIndexPlusOne = 2 * 2 * 4 * 4 * 4 * 4;
    static std::vector<Usage> generateAllFeasible();
    //static std::vector<Usage> generateAllFeasibleFilteredByEquivalentRotationsAndMirroring();
};

inline bool operator==(const Usage& lhs, const Usage& rhs) { return lhs.horizontal == rhs.horizontal && lhs.vertical == rhs.vertical && lhs.cornerTL == rhs.cornerTL && lhs.cornerTR == rhs.cornerTR && lhs.cornerBL == rhs.cornerBL && lhs.cornerBR == rhs.cornerBR; }
inline bool operator!=(const Usage& lhs, const Usage& rhs) { return !(lhs == rhs); }

void precalculateUsageToSupportiveConfigsMapping();
}

namespace Specialized {

struct Config {
    struct Corner {
        static Corner rawValue(int v) { return Corner(v); }
        static Corner MRR(ID::Message msgID) { return Corner(msgID); }
        static Corner bend() { return Corner(-1); }
        static Corner empty() { return Corner(-2); }
        
        inline bool hasMRR() const { return state >= 0; }
        inline bool hasBend() const { return state == -1; }
        inline bool isEmpty() const { return state == -2; }
        inline ID::Message MRRMessageID() const { return state; } // TODO: this should be referencing wavelength, not message ID? but then when the message changes wavelength, this would need to change too... maybe not a good idea after all
        inline int rawValue() const { return state; }
        
    private:
        Corner(int state) : state(state) {};
        int state;
    };
    
    bool centerCrossingH = false;
    bool centerCrossingV = false;
    Corner cornerTL = Corner::empty();
    Corner cornerTR = Corner::empty();
    Corner cornerBL = Corner::empty();
    Corner cornerBR = Corner::empty();
    
    static Config empty();
    Corner& corner(GRU::Corner c);
    bool hasCenterCrossingOnPort(GRU::Port port);
    int MRRCount();
    bool isEmpty();
};

struct Usage {
    my_set<ID::Message> horizontal = {}; // TODO: is there a way to use MessageRef ?
    my_set<ID::Message> vertical = {};
    my_set<ID::Message> cornerTL = {};
    my_set<ID::Message> cornerTR = {};
    my_set<ID::Message> cornerBL = {};
    my_set<ID::Message> cornerBR = {};
    
    my_set<ID::Message>& setForCorner(GRU::Corner c);
    my_set<ID::Message>& setForPortPair(GRU::Port p1, GRU::Port p2);
    Generic::Usage genericUsage();
    ID::Message firstMessageOnCorner(GRU::Corner corner);
    ID::Message secondMessageOnCorner(GRU::Corner corner);
    std::vector<Config> feasibleConfigurations();
};

}

}

namespace std {
template<>
struct hash<GRU::Port> {
    using argument_type = GRU::Port;
    using result_type = std::size_t;
    inline result_type operator()(const argument_type& v) const {
        return hash<int>()(v.rawValue());
    }
};
template<>
struct hash<GRU::Corner> {
    using argument_type = GRU::Corner;
    using result_type = std::size_t;
    inline result_type operator()(const argument_type& v) const {
        return hash<int>()(v.rawValue());
    }
};
}



#endif /* gru_hpp */
