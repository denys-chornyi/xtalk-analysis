//
//  gru.cpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#include "gru.hpp"

using namespace std;

const array<GRU::Corner, 4> GRU::Corner::all = { Corner::TopLeft, Corner::TopRight, Corner::BottomLeft, Corner::BottomRight };
const array<pair<GRU::Corner, GRU::Corner>, 4> GRU::Corner::adjacentPairs = {
    pair(Corner::TopLeft, Corner::TopRight), pair(Corner::TopLeft, Corner::BottomLeft), pair(Corner::TopRight, Corner::BottomRight), pair(Corner::BottomLeft, Corner::BottomRight)
};

optional<GRU::Corner> GRU::Corner::betweenPorts(const Port p1, const Port p2) {
    if ((p1 == Port::Top && p2 == Port::Left) || (p1 == Port::Left && p2 == Port::Top)) {
        return Corner::TopLeft;
    }
    else if ((p1 == Port::Top && p2 == Port::Right) || (p1 == Port::Right && p2 == Port::Top)) {
        return Corner::TopRight;
    }
    else if ((p1 == Port::Bottom && p2 == Port::Left) || (p1 == Port::Left && p2 == Port::Bottom)) {
        return Corner::BottomLeft;
    }
    else if ((p1 == Port::Bottom && p2 == Port::Right) || (p1 == Port::Right && p2 == Port::Bottom)) {
        return Corner::BottomRight;
    }
    else {
        return nullopt;
    }
}

GRU::Corner GRU::Corner::opposite() const {
    switch (value) {
        case TopLeft: return Corner::BottomRight;
        case TopRight: return Corner::BottomLeft;
        case BottomLeft: return Corner::TopRight;
        case BottomRight: return Corner::TopLeft;
        default: FATAL("Switch statement reached impossible default option");
    }
}

pair<GRU::Port, GRU::Port> GRU::Corner::adjacentPorts() const {
    switch (value) {
        case Corner::TopLeft: return {Port::Top, Port::Left};
        case Corner::TopRight: return {Port::Top, Port::Right};
        case Corner::BottomLeft: return {Port::Bottom, Port::Left};
        case Corner::BottomRight: return {Port::Bottom, Port::Right};
        default: FATAL("Switch statement reached impossible default option");
    }
}

pair<GRU::Corner, GRU::Corner> GRU::Corner::adjacentCorners() const {
    switch (value) {
        case Corner::BottomLeft: return {Corner::BottomRight, Corner::TopLeft};
        case Corner::BottomRight: return {Corner::BottomLeft, Corner::TopRight};
        case Corner::TopLeft: return {Corner::BottomLeft, Corner::TopRight};
        case Corner::TopRight: return {Corner::TopLeft, Corner::BottomRight};
        default: FATAL("Switch statement reached impossible default option");
    }
}

int GRU::Corner::arrayIndex() const {
    return static_cast<int>(value) - 1;
}



