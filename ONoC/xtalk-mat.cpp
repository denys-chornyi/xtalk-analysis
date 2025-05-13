//
//  ONoC-Optimizer.cpp
//  psion-sa
//
//  Created by Alexandre on 31/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#include "xtalk.hpp"
#include <fstream>

using namespace std;

void Xtalk::Matrix::eliminateRowCol(int indexToRemove) {
    if constexpr (SparseMat::IsRowMajor) {
        
        // Get loopback value
        double selfloopValue = getValue(indexToRemove, indexToRemove);

        // Get column and perform calculation
        for (int rowIndex = 0; rowIndex < m.outerSize(); rowIndex++) { // Matrix is in row order, loop over all rows
            if (rowIndex == indexToRemove) { continue; } // Ignore the row to remove
            
            for (SparseMat::InnerIterator colIterator(m, rowIndex); colIterator; ++colIterator) { // On each row, loop over all non-zero values in it
                if (colIterator.col() == indexToRemove) { // Only do the calculations for the chosen column
                    if (colIterator.value() != 0) { // The value may be zero if there are explicit zeros in the matrix
                        
                        // Perform reduction operation
                        m.row(rowIndex) += m.row(indexToRemove) * colIterator.value() / (1 - selfloopValue);
                        
                        // Zero-out the indexToRemove column
                        colIterator.valueRef() = 0;
                    }
                }
            }
        }
        
        // Zero-out indexToRemove row
        removeRowWithoutPruning(indexToRemove);
        
        // Probably can (should?) be done but after a batch of these eliminateRowCol calls
        //pruneZeroValues();
    }
    else {
        FATAL("To perform row/col elimination matrix must be in RowMajor format")
        // TODO: write same version of the code as above but for the ColMajor format
    }
}

void Xtalk::Matrix::saveToMatlab(string filePath) {
    ofstream f;
    f.open(filePath);
    
    if (!m.IsRowMajor) {
        FATAL("Can only save matrix to Matlab in RowMajor format");
    }
    
    int lastRow = (int)m.outerSize() - 1;
    int lastColumn = (int)m.innerSize() - 1;
    
    for (int printingRow = 0; printingRow <= lastRow; printingRow++) {
        int lastPrintedColumn = -1;
        for (SparseMat::InnerIterator colIt(m, printingRow); colIt; ++colIt) {
            
            for (int printingColumn = lastPrintedColumn + 1; printingColumn < colIt.col(); printingColumn++) {
                f << "0";
                f << ",";
            }
            
            f << setprecision(numeric_limits<double>::max_digits10 - 1) << scientific << static_cast<double>(colIt.value());
            if (colIt.col() < lastColumn) {
                f << ",";
            }
            
            lastPrintedColumn = (int)colIt.col();
        }
        
        for (int printingColumn = lastPrintedColumn + 1; printingColumn <= lastColumn; printingColumn++) {
            f << "0";
            if (printingColumn < lastColumn) {
                f << ",";
            }
        }
        
        if (printingRow < lastRow) {
            f << endl;
        }
    }
    
    f.close();
}

void Xtalk::Matrix::setTriplets(TripletList triplets) {
    // Removes everything that was previously in the matrix
    m.setFromTriplets(triplets.begin(), triplets.end());
}

bool Xtalk::Matrix::hasValue(int row, int col) {
    if constexpr (SparseMat::IsRowMajor) {
        for (SparseMat::InnerIterator colIt(m, row); colIt; ++colIt) {
            if (colIt.col() == col) {
                return true;
            }
        }
        
        return false;
    }
    else {
        for (SparseMat::InnerIterator rowIt(m, col); rowIt; ++rowIt) {
            if (rowIt.row() == row) {
                return true;
            }
        }
        
        return false;
    }
}

double Xtalk::Matrix::getValue(int row, int col) {
    return m.coeff(row, col);
}

//void Xtalk::Matrix::setNonZeroValue(int row, int col, double val) {
//    matrix.coeffRef(row, col) = val;
//}

void Xtalk::Matrix::removeColWithPruning(int col) {
    m.prune([&] (int i, int j, float v) { return j != col; } );
}

// TODO: since matrix is row major, is prune or *= 0 better? Prune frees memory but the other doesn't. Freeing memory is probably not necessary
void Xtalk::Matrix::removeRowWithoutPruning(int row) {
    if constexpr (SparseMat::IsRowMajor) {
        m.row(row) *= 0;
    }
    else {
        FATAL("removeRowWithoutPruning requires sparse matrix to be in RowMajor format");
    }
}

void Xtalk::Matrix::removeRowWithPruning(int row) {
    m.prune([&] (int i, int j, float v) { return i != row; } );
}

void Xtalk::Matrix::removeValueWithoutPruning(int row, int col) {
    if (hasValue(row, col)) {
        m.coeffRef(row, col) = 0;
    }
}

void Xtalk::Matrix::removeValueWithPruning(int row, int col) {
    m.prune([&] (int i, int j, float v) { return i != row || j != col; } );
}

void Xtalk::Matrix::pruneZeroValues() {
    m.prune(0, 0);
}


