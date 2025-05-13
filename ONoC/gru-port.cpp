//
//  gru.cpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#include "gru.hpp"

using namespace std;

const array<GRU::Port, 4> GRU::Port::all = { Port::Top, Port::Right, Port::Bottom, Port::Left };

GRU::Port GRU::Port::opposite() const {
    switch (value) {
        case Top: return Bottom;
        case Bottom: return Top;
        case Left: return Right;
        case Right: return Left;
        default: FATAL("Switch statement reached impossible default option");
    }
}

GRU::Port GRU::Port::turningAroundCorner(Corner c) const {
    if (value == Top && c == Corner::TopLeft) {
        return Left;
    }
    else if (value == Top && c == Corner::TopRight) {
        return Right;
    }
    else if (value == Bottom && c == Corner::BottomLeft) {
        return Left;
    }
    else if (value == Bottom && c == Corner::BottomRight) {
        return Right;
    }
    else if (value == Left && c == Corner::TopLeft) {
        return Top;
    }
    else if (value == Left && c == Corner::BottomLeft) {
        return Bottom;
    }
    else if (value == Right && c == Corner::TopRight) {
        return Top;
    }
    else if (value == Right && c == Corner::BottomRight) {
        return Bottom;
    }
    
    FATAL("Invalid arguments to turningAroundCorner");
}

pair<GRU::Port, GRU::Port> GRU::Port::adjacentPorts() const {
    switch (value) {
        case Top: return {Port::Left, Port::Right};
        case Bottom: return {Port::Left, Port::Right};
        case Left: return {Port::Top, Port::Bottom};
        case Right: return {Port::Top, Port::Bottom};
        default: FATAL("Switch statement reached impossible default option");
    }
}

pair<GRU::Corner, GRU::Corner> GRU::Port::adjacentCorners() const {
    switch (value) {
        case Top: return {Corner::TopLeft, Corner::TopRight};
        case Bottom: return {Corner::BottomLeft, Corner::BottomRight};
        case Left: return {Corner::TopLeft, Corner::BottomLeft};
        case Right: return {Corner::TopRight, Corner::BottomRight};
        default: FATAL("Switch statement reached impossible default option");
    }
}

std::string GRU::Port::name() const {
    switch (value) {
        case Top: return "Top";
        case Bottom: return "Bottom";
        case Left: return "Left";
        case Right: return "Right";
        default: FATAL("Switch statement reached impossible default option");
    }
}

int GRU::Port::arrayIndex() const {
    return static_cast<int>(value) - 1;
}

