//
//  ONoC-Optimizer.hpp
//  psion-sa
//
//  Created by Alexandre on 31/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#ifndef ONoC_Optimizer_hpp
#define ONoC_Optimizer_hpp

#include "structure.hpp"
#include "solution.hpp"
#include "gru.hpp"
#include "extra.hpp"
#include "../libs/Eigen/Sparse"

namespace Xtalk {

using DenseMat = Eigen::MatrixXd;
using DenseVec = Eigen::VectorXd;

using SparseVec = Eigen::SparseVector<double>;
using SparseMat = Eigen::SparseMatrix<double, Eigen::RowMajor>; // Use RowMajor for BiCGSTAB parallelism and printing to Matlab, but ColMajor for SparseLU

using ResultsMat = DenseMat;
using ResultsVec = DenseVec;

using Triplet = Eigen::Triplet<double>;
using TripletList = std::vector<Triplet>;

enum class PowerType { Signal = 1, Noise = 2 };

static inline double dbToFactor(double db) {
    return pow(10, db / 10);
}
static inline double factorTodB(double factor) {
    return 10 * log10(factor);
}

struct Matrix {
    SparseMat m;
    
    Matrix() {}
    Matrix(SparseMat m) : m(m) {}
    Matrix(int size, std::optional<int> averageNonZeroCountPerRowOrCol = std::nullopt) { // Row or Col because it depends on RowMajor or ColMajor format of the matrix
        m = SparseMat(size, size);
        if (averageNonZeroCountPerRowOrCol.has_value()) {
            m.reserve(Eigen::VectorXi::Constant(size, averageNonZeroCountPerRowOrCol.value()));
        }
    }
    
    void setTriplets(TripletList triplets);
    bool hasValue(int row, int col);
    double getValue(int row, int col);
    void removeColWithPruning(int col);
    void removeRowWithoutPruning(int row);
    void removeRowWithPruning(int row);
    void removeValueWithoutPruning(int row, int col);
    void removeValueWithPruning(int row, int col);
    void pruneZeroValues();
    void eliminateRowCol(int indexToRemove);
    void saveToMatlab(std::string filePath);
};

struct Vector {
    SparseVec v;
    
    Vector(SparseVec v) : v(v) {}
    Vector(int size, int averageNNZs = 10) {
        v = SparseVec(size);
        v.reserve(averageNNZs);
    }
    
    double getValue(int row) {
        return v.coeff(row);
    }
    void setValue(int row, double value) {
        v.coeffRef(row) = value;
    }
    double maxCoeff() {
        double max = std::numeric_limits<double>::lowest();
        for (int i = 0; i < v.innerSize(); i++) {
            double value = getValue(i);
            if (value > max) {
                max = value;
            }
        }
        return max;
    }
    void saveToMatlab(std::string filePath) {
        Matrix(SparseMat(v)).saveToMatlab(filePath);
    }
};

struct VertexOrdering;

struct TransferMatrix {
    
    struct Type {
        enum Enum { SignalOnly = 1, FirstOrderNoise = 2, InfiniteOrderNoise = 3 };
        constexpr Type() : value(Enum(0)) {};
        constexpr Type(Enum v) : value(v) {};
        operator Enum() const { return value; }
        static Type rawValue(int v) { return Type(v); }
        inline int rawValue() const { return value; }
        
        int vertexCountPerCompoundVertex() {
            return value == SignalOnly ? 2 : 4;
        }
        
        bool hasNoise() {
            return value == FirstOrderNoise || value == InfiniteOrderNoise;
        }
        
    private:
        friend std::hash<Xtalk::TransferMatrix::Type>;
        Type(int v) : value(Enum(v)) {};
        Enum value;
    };
    
    StructurePtr structure;
    VertexOrdering& ordering;
    TechParams techParams;
    Type type;
    Matrix matrix;
    Wavelength wl;
    
    TransferMatrix(Type type, StructurePtr structure, TechParams techParams, VertexOrdering& ordering, Wavelength wl) : type(type), structure(structure), ordering(ordering), wl(wl), techParams(techParams) {}
    
    int size() { return (int)structure->routerWaveguides.size() * type.vertexCountPerCompoundVertex(); }
    void build(SolutionPtr solution);
    void update(SolutionPtr newSolution, std::vector<Structure::GRURef> changedGRUs);
    
private:
    void appendValuesForGRU(SolutionPtr solution, TripletList& triplets, Structure::GRURef gru);
    void eliminateRouterWaveguide(Structure::RouterWaveguideRef rwg);
};

struct VertexOrdering {
    static VertexOrdering identity();
    static VertexOrdering CuthillMcKee(StructurePtr structure);
    
    int rwgIndex(Structure::RouterWaveguideRef rwg, TransferMatrix::Type matrixType, PowerType powerType, bool direction_powerGoingInToConn1GRU);
    int modulatorIndex(Structure::ModulatorArrayRef ma, TransferMatrix::Type matrixType, PowerType powerType);
    int demodulatorIndex(Structure::DemodulatorArrayRef dma, TransferMatrix::Type matrixType, PowerType powerType);
    
private:
    std::optional<fixed_size_map<Structure::RouterWaveguideRef, int>> map = std::nullopt;
    int vertexIndex(Structure::RouterWaveguideRef rwg, TransferMatrix::Type mType, PowerType powerType, bool direction);
};
}

namespace std {
template<>
struct hash<Xtalk::TransferMatrix::Type> {
    using argument_type = Xtalk::TransferMatrix::Type;
    using result_type = std::size_t;
    inline result_type operator()(const argument_type& v) const {
        return hash<int>()(v.value);
    }
};
}

namespace Xtalk {

struct GRUReducer {
    
    // TODO: better name. THREE separate config types?? organize this
    struct GRUConfigBasic {
        bool horizontal = false;
        bool vertical = false;
        static_size_set<GRU::Corner, 4> rings = {};
        static_size_set<GRU::Corner, 4> bends = {};
        
        
        static GRUConfigBasic from(GRU::Generic::Config config);
        static GRUConfigBasic from(GRU::Specialized::Config config);
        void print();
        bool hasOuterConnection(GRU::Port port);
        bool hasCenterConnection(GRU::Port port);
        bool hasCenterCrossing(GRU::Port port);
        bool hasWaveguideTerminator(GRU::Port port);
        static std::vector<GRUConfigBasic> allFeasible();
        int hash() const;
    };
    
    struct Vertex {
        GRU::Port gruPort;
        bool locationIsInner; // Can be outer or inner
        PowerType powerType;
        bool directionIsTowardsCenter; // Can be towards center, or away from center
        
        static Vertex fullMatrix(GRU::Port gruPort, bool locationIsInner, PowerType powerType, bool directionIsTowardsCenter) {
            return Vertex(gruPort, locationIsInner, powerType, directionIsTowardsCenter);
        }
        static Vertex simplifiedMatrix(GRU::Port gruPort, PowerType powerType, bool directionIsTowardsCenter) {
            return Vertex(gruPort, false, powerType, directionIsTowardsCenter);
        }
        int fullMatrixIndex();
        int simplifiedMatrixIndex();
        
    private:
        Vertex(GRU::Port gruPort, bool locationIsInner, PowerType powerType, bool directionIsTowardsCenter) : gruPort(gruPort), locationIsInner(locationIsInner), powerType(powerType), directionIsTowardsCenter(directionIsTowardsCenter) {}
    };
    
    static void precalculateReducedGRUMatrices(TechParams techParams, bool useLongFunctionNames = false);
    static Symbolic::SubstitutionList wavelengthSubList(Wavelength matrixWl, std::optional<Wavelength> topLeftWl, std::optional<Wavelength> topRightWl, std::optional<Wavelength> bottomLeftWl, std::optional<Wavelength> bottomRightWl);
    static double evaluateFactor(GRUConfigBasic& config, TransferMatrix::Type matrixType, Vertex from, Vertex to, Symbolic::SubstitutionList& wlValues);
    
private:
    static constexpr int fullMatrixSize = 8*4;
    static constexpr int simplifiedMatrixSize = 4*4;
    
    using FullSymbMatrix = Symbolic::Matrix<fullMatrixSize, fullMatrixSize>;
    using SimplifiedSymbMatrix = Symbolic::Matrix<simplifiedMatrixSize, simplifiedMatrixSize>;
    
    static const std::string varName_matrix;
    static const std::string varName_ringWl_TL;
    static const std::string varName_ringWl_TR;
    static const std::string varName_ringWl_BL;
    static const std::string varName_ringWl_BR;
    
    static my_map<TransferMatrix::Type, my_map<GRUConfigBasic, SimplifiedSymbMatrix>> precalculatedMatrices;
    
    static FullSymbMatrix fullSymbolicMatrixForConfig(GRUConfigBasic config, TransferMatrix::Type matrixType, TechParams techParams, bool useLongFunctionNames);
    static SimplifiedSymbMatrix simplifyFullSymbolicMatrix(FullSymbMatrix fullMatrix);
};

inline bool operator==(const Xtalk::GRUReducer::GRUConfigBasic& lhs, const Xtalk::GRUReducer::GRUConfigBasic& rhs) { return lhs.hash() == rhs.hash(); }
inline bool operator!=(const Xtalk::GRUReducer::GRUConfigBasic& lhs, const Xtalk::GRUReducer::GRUConfigBasic& rhs) { return !(lhs == rhs); }
inline bool operator< (const Xtalk::GRUReducer::GRUConfigBasic& lhs, const Xtalk::GRUReducer::GRUConfigBasic& rhs) { return lhs.hash() < rhs.hash(); }
inline bool operator> (const Xtalk::GRUReducer::GRUConfigBasic& lhs, const Xtalk::GRUReducer::GRUConfigBasic& rhs) { return rhs < lhs; }
inline bool operator<=(const Xtalk::GRUReducer::GRUConfigBasic& lhs, const Xtalk::GRUReducer::GRUConfigBasic& rhs) { return !(lhs > rhs); }
inline bool operator>=(const Xtalk::GRUReducer::GRUConfigBasic& lhs, const Xtalk::GRUReducer::GRUConfigBasic& rhs) { return !(lhs < rhs); }


void calculate(StructurePtr structure, SolutionPtr solution, TechParams techParams, TransferMatrix::Type matrixType, std::string totalsResultFile, std::string resultsFile);

}

namespace std {
template<>
struct hash<Xtalk::GRUReducer::GRUConfigBasic> {
    using argument_type = Xtalk::GRUReducer::GRUConfigBasic;
    using result_type = std::size_t;
    inline result_type operator()(const argument_type& v) const {
        return hash<int>()(v.hash());
    }
};
}

namespace Xtalk {

namespace Solver {

// TODO: verify if using sparse vectors is faster or slower than dense vectors

struct SparseLU {
    void prepare(Matrix& A);
    Vector solve(Vector& b);
    static Vector prepareAndSolve(Matrix& A, Vector& b);
    
private:
    Eigen::SparseLU<SparseMat, Eigen::COLAMDOrdering<int>> solver; // TODO: test orderings (and use of Cuthill-McKee)
};

struct BiCGSTAB {
    void prepare(Matrix& A);
    Vector solve(Vector& b, std::optional<Vector> initialGuess = std::nullopt); // TODO: this copies the initial guess, use & or pointer
    static Vector prepareAndSolve(Matrix& A, Vector& b, std::optional<Vector> initialGuess = std::nullopt); // TODO: this copies the initial guess, use & or pointer

private:
    Eigen::BiCGSTAB<SparseMat, Eigen::IncompleteLUT<double>> solver;
};

// TODO: test other solvers
struct IDRS {
    // #include <unsupported/Eigen/IterativeSolvers>
    // A.makeCompressed();   // Recommendation is to compress input before calling sparse solvers.
    // IDRS<SparseMatrix<float>, DiagonalPreconditioner<float> > idrs(A);
    // VectorXf x = idrs.solve(b);
    // bool success = (idrs.info() == ComputationInfo::Success);
};

}
}

#endif /* ONoC_Optimizer_hpp */


