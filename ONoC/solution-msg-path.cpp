//
//  ONoC-Solution.cpp
//  psion-sa
//
//  Created by Alexandre on 31/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "solution.hpp"

using namespace std;

Solution::Message::Path::Path(int GRUCount, int rwgCount) {

}

void Solution::Message::Path::clear() {
    setGRUs.clear();
    setRwgs.clear();
}



