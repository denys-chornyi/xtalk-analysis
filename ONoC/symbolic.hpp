//
//  symbolic.hpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 30/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#ifndef symbolic_hpp
#define symbolic_hpp

#include <functional>
#include <iostream>
#include <optional>
#include <string>
#include <map>
#include <memory>

// TODO: instead of using shared_ptr for expresions how about using a global vector<unique_ptr> ?

namespace Symbolic {

using SubstitutionList = std::map<std::string, double>;

struct Expression;
using ExprPtr = std::shared_ptr<Expression>;

struct Constant {
    double value;
    
    Constant() : value(0) {}
    Constant(double value) : value(value) {}
    
    std::string print(std::string zeroValuePlaceholder = " ", bool maxPrecision = false);
    double eval(const SubstitutionList &sl);
    
    operator ExprPtr() const;
    operator double() const;
};

struct Variable {
    std::string name;
    
    Variable() : name("<unnamed>") {}
    Variable(std::string name) : name(name) {}
    
    std::string print();
    double eval(const SubstitutionList &sl);
    
    operator ExprPtr() const;
    operator std::string() const;
};

struct Function {
    using Type = std::function<double(const SubstitutionList& sl)>;
    Type function;
    std::string description;

    Function() { function = [](auto& sl) { return 0; }; description = "f()=0"; }
    Function(Type function, std::string description = "") : function(function), description(description) {}
    
    std::string print();
    double eval(const SubstitutionList &sl);
    
    operator ExprPtr() const;
};

struct Expression {
    static ExprPtr cons(Constant c);
    static ExprPtr var(Variable v);
    static ExprPtr func(Function f);
    
    static ExprPtr add(ExprPtr e1, ExprPtr e2);
    static ExprPtr sub(ExprPtr e1, ExprPtr e2);
    static ExprPtr mult(ExprPtr e1, ExprPtr e2);
    static ExprPtr div(ExprPtr e1, ExprPtr e2);
    
    void simplify();
    std::string print(bool simplifyParenthesis = true);
    double eval(const SubstitutionList &sl); // For compound expressions (add, sub, etc), left side gets evaluated first and right side may not be evaluated if possible
    
    void setFromExpr(Expression expr);
    void setFromExpr(ExprPtr expr);
        
    Expression() {} // TODO: dunno why but this should be private and it can't be private
    
private:
    enum Type { Const, Var, Func, ExprAdd, ExprSub, ExprMult, ExprDiv };
    Type type;
    
    struct Content {
        Constant c;
        Variable v;
        Function f;
        ExprPtr e1, e2;
        
        Content() {}
    };
    Content content;
    
    Constant& c() { return content.c; }
    Variable& v() { return content.v; }
    Function& f() { return content.f; }
    ExprPtr& e1() { return content.e1; }
    ExprPtr& e2() { return content.e2; }

    bool hasSubExpressions();
    std::optional<double> constantValue();

    bool reduceRecursive(); // Returns whether reductions were performed in this expression tree
    void flattenRecursive();
    void getFlattenedMultDivExprs(std::vector<Expression>& multipliers, std::vector<Expression>& dividers);
};

inline ExprPtr z() { return Expression::cons(Constant(0)); };
inline ExprPtr c(double c) { return Expression::cons(Constant(c)); };
inline ExprPtr v(std::string v) { return Expression::var(Variable(v)); };
inline ExprPtr f(Function::Type f, std::string d = "") { return Expression::func(Function(f, d)); };

inline ExprPtr operator+(ExprPtr lhs, const ExprPtr& rhs) { return Expression::add(lhs, rhs); }
inline ExprPtr operator-(ExprPtr lhs, const ExprPtr& rhs) { return Expression::sub(lhs, rhs); }
inline ExprPtr operator*(ExprPtr lhs, const ExprPtr& rhs) { return Expression::mult(lhs, rhs); }
inline ExprPtr operator/(ExprPtr lhs, const ExprPtr& rhs) { return Expression::div(lhs, rhs); }

inline ExprPtr operator+(ExprPtr lhs, const double rhs) { return Expression::add(lhs, Constant(rhs)); }
inline ExprPtr operator-(ExprPtr lhs, const double rhs) { return Expression::sub(lhs, Constant(rhs)); }
inline ExprPtr operator*(ExprPtr lhs, const double rhs) { return Expression::mult(lhs, Constant(rhs)); }
inline ExprPtr operator/(ExprPtr lhs, const double rhs) { return Expression::div(lhs, Constant(rhs)); }

inline ExprPtr operator+(double lhs, const ExprPtr& rhs) { return Expression::add(Constant(lhs), rhs); }
inline ExprPtr operator-(double lhs, const ExprPtr& rhs) { return Expression::sub(Constant(lhs), rhs); }
inline ExprPtr operator*(double lhs, const ExprPtr& rhs) { return Expression::mult(Constant(lhs), rhs); }
inline ExprPtr operator/(double lhs, const ExprPtr& rhs) { return Expression::div(Constant(lhs), rhs); }

inline ExprPtr operator+(ExprPtr lhs, const std::string rhs) { return Expression::add(lhs, Variable(rhs)); }
inline ExprPtr operator-(ExprPtr lhs, const std::string rhs) { return Expression::sub(lhs, Variable(rhs)); }
inline ExprPtr operator*(ExprPtr lhs, const std::string rhs) { return Expression::mult(lhs, Variable(rhs)); }
inline ExprPtr operator/(ExprPtr lhs, const std::string rhs) { return Expression::div(lhs, Variable(rhs)); }

inline ExprPtr operator+(std::string lhs, const ExprPtr& rhs) { return Expression::add(Variable(lhs), rhs); }
inline ExprPtr operator-(std::string lhs, const ExprPtr& rhs) { return Expression::sub(Variable(lhs), rhs); }
inline ExprPtr operator*(std::string lhs, const ExprPtr& rhs) { return Expression::mult(Variable(lhs), rhs); }
inline ExprPtr operator/(std::string lhs, const ExprPtr& rhs) { return Expression::div(Variable(lhs), rhs); }

template<double(*func)(double)>
inline ExprPtr f(ExprPtr e1) {
    return f([=] (auto& sl) -> double {
        return func(e1->eval(sl));
    }, std::string(typeid(func).name()) + "(" + e1->print() + ")");
}
template<double(*func)(double, double)>
inline ExprPtr f(ExprPtr e1, ExprPtr e2) {
    return f([=] (auto& sl) -> double {
        return func(e1->eval(sl), e2->eval(sl));
    }, std::string(typeid(func).name()) + "(" + e1->print() + ", " + e2->print() + ")");
}

/*
template<double(*func)(const SubstitutionList&, double)>
inline ExprPtr f(ExprPtr e1) {
    return f([=] (auto& sl) -> double {
        return func(sl, e1->eval(sl));
    });
}
inline ExprPtr f(std::function<double(const SubstitutionList& sl, double d1)> func, ExprPtr e1) {
    return f([=] (auto& sl) -> double {
        return func(sl, e1->eval(sl));
    });
}
template<typename ...ExprPtrs, typename ...doubles>
ExprPtr fe(std::function<double(const SubstitutionList& sl, doubles... values)> f, ExprPtrs... exprs) {
    return f([=] (auto& sl) -> double {
        return f(sl, exprs->eval(sl)...);
    });
}*/

template<int NRows, int NCols>
struct Matrix {
    ExprPtr& v(int row, int col) { return data[row * NCols + col]; }
    
    void print(bool simplifyParenthesis = true, std::string separator = ";") {
        for (int i = 0; i < NRows; i++) {
            for (int j = 0; j < NCols; j++) {
                std::cout << v(i,j)->print(simplifyParenthesis);
                if (j < NCols - 1) { std::cout << separator; }
            }
            std::cout << std::endl;
        }
    }
    
private:
    std::array<ExprPtr, NRows * NCols> data = {};
};

}

#endif /* symbolic_hpp */
