//
//  symbolic.cpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 30/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#include "symbolic.hpp"
#include "extra.hpp"
#include <sstream>

using namespace std;

Symbolic::Constant::operator ExprPtr() const {
    return Expression::cons(*this);
}

Symbolic::Constant::operator double() const {
    return value;
}

Symbolic::Variable::operator ExprPtr() const {
    return Expression::var(*this);
}

Symbolic::Variable::operator string() const {
    return name;
}

Symbolic::Function::operator ExprPtr() const {
    return Expression::func(*this);
}


Symbolic::ExprPtr Symbolic::Expression::cons(Constant c) {
    ExprPtr ep = make_shared<Expression>();
    ep->type = Const;
    ep->c() = c;
    return ep;
}

Symbolic::ExprPtr Symbolic::Expression::var(Variable v) {
    ExprPtr ep = make_shared<Expression>();
    ep->type = Var;
    ep->v() = v;
    return ep;
}

Symbolic::ExprPtr Symbolic::Expression::func(Function f) {
    ExprPtr ep = make_shared<Expression>();
    ep->type = Func;
    ep->f() = f;
    return ep;
}

Symbolic::ExprPtr Symbolic::Expression::add(ExprPtr e1, ExprPtr e2) {
    // Two constants
    if (e1->constantValue().has_value() && e2->constantValue().has_value()) {
        return Expression::cons(e1->constantValue().value() + e2->constantValue().value());
    }
    
    // From this point on, at most one constant can be present
    
    // Make sure it is always on the left side
    if (e2->type == Const) {
        swap(e1, e2);
    }
    
    // 0 + x = x and x + 0 = x
    if (e1->constantValue().has_value() && e1->constantValue().value() == 0) {
        return e2;
    }
    
    ExprPtr ep = make_shared<Expression>();
    ep->type = ExprAdd;
    ep->e1() = e1;
    ep->e2() = e2;
    return ep;
}

Symbolic::ExprPtr Symbolic::Expression::sub(ExprPtr e1, ExprPtr e2) {
    // Two constants
    if (e1->constantValue().has_value() && e2->constantValue().has_value()) {
        return Expression::cons(e1->constantValue().value() - e2->constantValue().value());
    }
    
    // From this point on, at most one constant can be present
    
    // 0 - x cannot be simplified
    
    // x - 0 = x
    if (e2->constantValue().has_value() && e2->constantValue().value() == 0) {
        return e1;
    }

    ExprPtr ep = make_shared<Expression>();
    ep->type = ExprSub;
    ep->e1() = e1;
    ep->e2() = e2;
    return ep;
}

Symbolic::ExprPtr Symbolic::Expression::mult(ExprPtr e1, ExprPtr e2) {
    // Two constants
    if (e1->constantValue().has_value() && e2->constantValue().has_value()) {
        return Expression::cons(e1->constantValue().value() * e2->constantValue().value());
    }
    
    // From this point on, at most one constant can be present
    
    // Make sure it is always on the left side
    if (e2->type == Const) {
        swap(e1, e2);
    }
    
    // 1 * x = x and x * 1 = x
    if (e1->constantValue().has_value() && e1->constantValue().value() == 1) {
        return e2;
    }
    
    // 0 * x = 0 and x * 0 = 0
    if (e1->constantValue().has_value() && e1->constantValue().value() == 0) {
        return Expression::cons(Constant(0));
    }
    
    ExprPtr ep = make_shared<Expression>();
    ep->type = ExprMult;
    ep->e1() = e1;
    ep->e2() = e2;
    return ep;
}

Symbolic::ExprPtr Symbolic::Expression::div(ExprPtr e1, ExprPtr e2) {
    // Two constants
    if (e1->constantValue().has_value() && e2->constantValue().has_value()) {
        return Expression::cons(e1->constantValue().value() / e2->constantValue().value());
    }
    
    // From this point on, at most one constant can be present
    
    // 1 / x cannot be simplified
    
    // x / 1 = x
    if (e2->constantValue().has_value() && e2->constantValue().value() == 1) {
        return e1;
    }
    
    // 0 / x = 0
    if (e1->constantValue().has_value() && e1->constantValue().value() == 0) {
        return Expression::cons(Constant(0));
    }
    
    // x / 0 is an error
    if (e2->constantValue().has_value() && e2->constantValue().value() == 0) {
        FATAL("Encountered x/0 while simplifying symbolic expression")
    }
    
    ExprPtr ep = make_shared<Expression>();
    ep->type = ExprDiv;
    ep->e1() = e1;
    ep->e2() = e2;
    return ep;
}


void Symbolic::Expression::setFromExpr(Expression expr) {
    type = expr.type;
    content = expr.content;
}

void Symbolic::Expression::setFromExpr(ExprPtr expr) {
    type = expr->type;
    content = expr->content;
}


void Symbolic::Expression::simplify() {
    bool didSomething;
    do {
        flattenRecursive();
        didSomething = reduceRecursive();
        flattenRecursive();
    } while (didSomething);
}

bool Symbolic::Expression::reduceRecursive() {
    // Cannot reduce constants, variables or functions
    if (!hasSubExpressions()) { return false; }
    
    // Reduce sub-tree 1 until there is nothing more to simplify
    while (e1()->reduceRecursive()) {}
    
    // Reduce sub-tree 2 until there is nothing more to simplify
    while (e2()->reduceRecursive()) {}
    
    // Reduce root
    bool reducedRoot = false;
    
    // c * x1 + c * x2 = c * (x1 + x2)
    // c * x1 + (-c) * x2 = c * (x1 - x2)
    // c * x1 - c * x2 = c * (x1 - x2)
    // c * x1 - (-c) * x2 = c * (x1 + x2)
    if ((type == ExprAdd || type == ExprSub) &&
        e1()->type == ExprMult && e2()->type == ExprMult &&
        e1()->e1()->type == Const && e2()->e1()->type == Const)
    {
        double c1 = e1()->e1()->c();
        double c2 = e2()->e1()->c();
        
        if (c1 == c2 || c1 == -c2) {
            bool negative = false;
            if (c1 == -c2) { negative = !negative; }
            if (type == ExprSub) { negative = !negative; }
            
            auto expr1 = e1()->e2();
            auto expr2 = e2()->e2();
            
            if (negative) {
                setFromExpr(c1 * (expr1 - expr2));
            }
            else {
                setFromExpr(c1 * (expr1 + expr2));
            }
            
            reducedRoot = true;
        }
    }
    
    // x1 / c + x2 / c = (x1 + x2) / c
    // x1 / c + x2 / (-c) = (x1 - x2) / c
    // x1 / c - x2 / c = (x1 - x2) / c
    // x1 / c - x2 / (-c) = (x1 + x2) / c
    if ((type == ExprAdd || type == ExprSub) &&
        e1()->type == ExprDiv && e2()->type == ExprDiv &&
        e1()->e2()->type == Const && e2()->e2()->type == Const)
    {
        double c1 = e1()->e2()->c();
        double c2 = e2()->e2()->c();
        
        if (c1 == c2 || c1 == -c2) {
            bool negative = false;
            if (c1 == -c2) { negative = !negative; }
            if (type == ExprSub) { negative = !negative; }
            
            auto expr1 = e1()->e1();
            auto expr2 = e2()->e1();

            if (negative) {
                setFromExpr((expr1 - expr2) / c1);
            }
            else {
                setFromExpr((expr1 + expr2) / c1);
            }
            
            reducedRoot = true;
        }
    }
    
    // c0 * (c1 * x1 + c2 * x2) = c0.c1 * x1 + c0.c2 * x2
    // c0 * (c1 * x1 - c2 * x2) = c0.c1 * x1 - c0.c2 * x2
    // TODO: this list can be expanded with all combinations of divisions in place of multiplications
    if (type == ExprMult && e1()->type == Const &&
        (e2()->type == ExprAdd || e2()->type == ExprSub) &&
        e2()->e1()->type == ExprMult && e2()->e1()->e1()->type == Const &&
        e2()->e2()->type == ExprMult && e2()->e2()->e1()->type == Const)
    {
        
        double c0 = e1()->c();
        double c1 = e2()->e1()->e1()->c();
        double c2 = e2()->e2()->e1()->c();
        
        auto expr1 = e2()->e1()->e2();
        auto expr2 = e2()->e2()->e2();
        
        if (e2()->type == ExprAdd) {
            setFromExpr(((c0*c1) * expr1) + ((c0*c2) * expr2));
        }
        else if (e2()->type == ExprSub) {
            setFromExpr(((c0*c1) * expr1) - ((c0*c2) * expr2));
        }
        else {
            FATAL("")
        }
        
        reducedRoot = true;
    }
    
    return reducedRoot;
}

void Symbolic::Expression::flattenRecursive() {
    if (!hasSubExpressions()) { // Nothing to flatten with constants, variables or functions
        return;
    }
    
    e1()->flattenRecursive();
    e2()->flattenRecursive();
    
    if (type == ExprMult || type == ExprDiv) {
        vector<Expression> multipliers;
        vector<Expression> dividers;
        getFlattenedMultDivExprs(multipliers, dividers);
        
        double constant = 1;
        for (auto& mult : multipliers) {
            if (mult.type == Const) {
                constant *= mult.c();
            }
        }
        for (auto& div : dividers) {
            if (div.type == Const) {
                constant /= div.c();
            }
        }
        
        auto constantExpr = Expression::cons(constant);
        
        auto multiplierExpr = Expression::cons(1);
        for (auto& mult : multipliers) {
            if (mult.type != Const) {
                ExprPtr ep = make_shared<Expression>(mult);
                multiplierExpr = multiplierExpr * ep;
            }
        }
        
        auto dividerExpr = Expression::cons(1);
        for (auto& div : dividers) {
            if (div.type != Const) {
                ExprPtr ep = make_shared<Expression>(div);
                dividerExpr = dividerExpr * ep;
            }
        }
        
        setFromExpr(constantExpr * multiplierExpr / dividerExpr);
    }
}

void Symbolic::Expression::getFlattenedMultDivExprs(vector<Expression>& multipliers, vector<Expression>& dividers) {
    if (type == ExprMult) {
        e1()->getFlattenedMultDivExprs(multipliers, dividers);
        e2()->getFlattenedMultDivExprs(multipliers, dividers);
    }
    else if (type == ExprDiv) {
        e1()->getFlattenedMultDivExprs(multipliers, dividers);
        e2()->getFlattenedMultDivExprs(dividers, multipliers);
    }
    else {
        multipliers.push_back(*this);
    }
}


optional<double> Symbolic::Expression::constantValue() {
    if (type == Const) {
        return c().value;
    }
    
    return nullopt;
}

bool Symbolic::Expression::hasSubExpressions() {
    return type == ExprAdd || type == ExprSub || type == ExprMult || type == ExprDiv;
}


string Symbolic::Constant::print(string zeroValuePlaceholder, bool maxPrecision) {
    stringstream ss;
    if (value != 0) {
        if (maxPrecision) {
            ss.precision(numeric_limits<double>::max_digits10);
        }
        ss << value;
    }
    else {
        ss << zeroValuePlaceholder;
    }
    return ss.str();
}

string Symbolic::Variable::print() {
    return name;
}

string Symbolic::Function::print() {
    if (description.empty()) {
        return "f(?)";
    }
    else {
        return description;
    }
}

string Symbolic::Expression::print(bool simplifyParenthesis) {
    if (simplifyParenthesis) {
        switch (type) {
            case Const: return c().print();
            case Var: return v().print();
            case Func: return f().print();
            case ExprAdd: return e1()->print(simplifyParenthesis) + " + " + e2()->print(simplifyParenthesis);
            case ExprSub: return e1()->print(simplifyParenthesis) + " - " + e2()->print(simplifyParenthesis);
            case ExprMult:
            case ExprDiv: {
                string s1 = e1()->print(simplifyParenthesis);
                if (e1()->type == ExprAdd || e1()->type == ExprSub) {
                    s1 = "(" + s1 + ")";
                }
                
                string s2 = e2()->print(simplifyParenthesis);
                if (e2()->type == ExprAdd || e2()->type == ExprSub ||
                    (type == ExprDiv && e2()->hasSubExpressions())
                    ) {
                    s2 = "(" + s2 + ")";
                }
                
                if (type == ExprMult) {
                    return s1 + " * " + s2;
                }
                else {
                    return s1 + " / " + s2;
                }
            }
                
            default:
                FATAL("Switch statement reached impossible default option");
        }
    }
    else {
        switch (type) {
            case Const: return c().print();
            case Var: return v().print();
            case Func: return f().print();
            case ExprAdd: return "(" + e1()->print() + " + " + e2()->print() + ")";
            case ExprSub: return "(" + e1()->print() + " - " + e2()->print() + ")";
            case ExprMult: return "(" + e1()->print() + " * " + e2()->print() + ")";
            case ExprDiv: return "(" + e1()->print() + " / " + e2()->print() + ")";
                
            default:
                FATAL("Switch statement reached impossible default option");
        }
    }
}


double Symbolic::Constant::eval(const SubstitutionList& sl) {
    return value;
}

double Symbolic::Variable::eval(const SubstitutionList& sl) {
    return sl.at(name);
}

double Symbolic::Function::eval(const SubstitutionList& sl) {
    return function(sl);
}

double Symbolic::Expression::eval(const SubstitutionList& sl) {
    double value;
    
    switch (type) {
        case Const: return c().eval(sl);
        case Var: return v().eval(sl);
        case Func: return f().eval(sl);
        case ExprAdd: return e1()->eval(sl) + e2()->eval(sl);
        case ExprSub: return e1()->eval(sl) - e2()->eval(sl);
            
        case ExprMult:
            value = e1()->eval(sl);
            if (value == 0) { return 0; }
            return value * e2()->eval(sl);
            
        case ExprDiv:
            value = e1()->eval(sl);
            if (value == 0) { return 0; }
            return value / e2()->eval(sl);
            
        default:
            FATAL("Switch statement reached impossible default option");
    }
}




