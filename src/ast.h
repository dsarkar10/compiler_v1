#pragma once

#include <memory>
#include <string>
#include <variant>
#include <vector>

enum class BinOp { Add, Sub, Mul, Div };

struct Expr {
    virtual ~Expr() = default;
};

struct NumberExpr : Expr {
    long long value;
    explicit NumberExpr(long long v) : value(v) {}
};

struct VarExpr : Expr {
    std::string name;
    explicit VarExpr(std::string n) : name(std::move(n)) {}
};

struct UnaryExpr : Expr {
    char op;
    std::unique_ptr<Expr> operand;
    UnaryExpr(char o, std::unique_ptr<Expr> e) : op(o), operand(std::move(e)) {}
};

struct BinaryExpr : Expr {
    std::unique_ptr<Expr> left;
    BinOp op;
    std::unique_ptr<Expr> right;
    BinaryExpr(std::unique_ptr<Expr> l, BinOp o, std::unique_ptr<Expr> r)
        : left(std::move(l)), op(o), right(std::move(r)) {}
};

struct AssignStmt {
    std::string var;
    std::unique_ptr<Expr> expr;
};

struct PrintStmt {
    std::unique_ptr<Expr> expr;
};

using Stmt = std::variant<AssignStmt, PrintStmt>;
using Program = std::vector<Stmt>;
