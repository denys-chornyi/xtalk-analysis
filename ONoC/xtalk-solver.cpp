//
//  ONoC-Optimizer.cpp
//  psion-sa
//
//  Created by Alexandre on 31/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "xtalk.hpp"
#include "gru.hpp"
#include <queue>
#include <fstream>
#include <thread>
#include <poll.h>
#include <unistd.h>

using namespace std;
using namespace Eigen;


void Xtalk::Solver::SparseLU::prepare(Matrix& A) {
    // https://eigen.tuxfamily.org/dox/classEigen_1_1SparseLU.html
    // https://eigen.tuxfamily.org/dox/group__OrderingMethods__Module.html
    
    A.pruneZeroValues();
    A.m.makeCompressed(); // Recommendation is to compress input before calling sparse solvers (on release notes for Eigen 3.4.0)
    
    if (A.m.IsRowMajor) {
        cout << "An expensive copy is done with SparseLU when matrix is not in ColMajor format" << endl;
        FATAL("Also in RowMajor format factorization fails for some reason")
    }
    
    // Compute the ordering permutation vector from the structural pattern of A
    solver.analyzePattern(A.m);
    // Compute the numerical factorization
    solver.factorize(A.m);
    // Note: function "solver.compute(A.m);" performs these two steps together
    
    if (solver.info() != Success) { FATAL("Factorization failed"); }
}

Xtalk::Vector Xtalk::Solver::SparseLU::solve(Vector& b) {
    // Use the factors to solve the linear system
    SparseVec x = solver.solve(b.v).eval();
    if (solver.info() != Success) { FATAL("Solving failed"); }
    
    return Vector(x);
}

Xtalk::Vector Xtalk::Solver::SparseLU::prepareAndSolve(Matrix& A, Vector& b) {
    Xtalk::Solver::SparseLU solver;
    solver.prepare(A);
    return solver.solve(b);
}


void Xtalk::Solver::BiCGSTAB::prepare(Matrix& A) {
    A.pruneZeroValues();
    A.m.makeCompressed(); // Recommendation is to compress input before calling sparse solvers (on release notes for Eigen 3.4.0)
    
    if (!A.m.IsRowMajor) {
        cout << "BiCGSTAB parallelism requires RowMajor format" << endl;
    }
    
    solver.compute(A.m);
    if (solver.info() != Success) { FATAL("Decomposition failed"); }
}

Xtalk::Vector Xtalk::Solver::BiCGSTAB::solve(Vector& b, std::optional<Vector> initialGuess) {
    SparseVec x;
    if (initialGuess.has_value()) {
        
        // Should be < 1 for it to make sense
        //cout << "Using initial guess on BiCGSTAB may reduce effort to " << (b.v - solver.matrix() * initialGuess.value().v).norm() / b.v.norm() << endl;
        
        // Unfortunately solveWithGuess does not take sparse b vectors...
        auto denseVectorX = solver.solveWithGuess(DenseVec(b.v), initialGuess.value().v).eval();
        if (solver.info() != Success) { FATAL("Solving failed"); }
        
        // Convert result back to a sparse vector
        x = SparseVec(denseVectorX.size());
        x.reserve(denseVectorX.size());
        
        for (int i = 0; i < denseVectorX.size(); i++) {
            double value = denseVectorX[i];
            if (value != 0) {
                x.insert(i) = value; // Doing insertions in this order should be O(1)
            }
        }
    }
    else {
        x = solver.solve(b.v).eval();
        if (solver.info() != Success) { FATAL("Solving failed"); }
    }
    
    return Vector(x);
}

Xtalk::Vector Xtalk::Solver::BiCGSTAB::prepareAndSolve(Matrix& A, Vector& b, std::optional<Vector> initialGuess) {
    Xtalk::Solver::BiCGSTAB solver;
    solver.prepare(A);
    return solver.solve(b, initialGuess);
}


