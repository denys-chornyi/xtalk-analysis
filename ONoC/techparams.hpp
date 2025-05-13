//
//  techparams.hpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#ifndef tech_params_hpp
#define tech_params_hpp

struct TechParams {
    struct Loss {
        double propagationPerUnitLength, crossing, drop, bending, through, splitter, modulator, demodulator;
    };
    
    struct Xtalk {
        double crossingSideSpill, crossingBackReflection, ringOnStateSpill, ringOffStateDrop, opticalTerminatorBackReflection;
    };
    
    struct Other {
        double laserEfficiency, couplingEfficiency, receiverSensitivity, thermalTuningPowerPerMRR, modulatorPowerPerWavelength, demodulatorPowerPerWavelength;
    };
    
    Loss loss;
    Xtalk xtalk;
    Other other;
};

#endif /* tech_params_hpp */
