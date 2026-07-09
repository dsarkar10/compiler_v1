#pragma once

#include "ast.h"
#include <set>
#include <string>

class Codegen {
public:
    std::string generate(const Program& prog);

private:
    void genStmt(const Stmt& stmt);
    void genExpr(const Expr& expr);
    void emitMov(long long value);
    void emit(const std::string& line);

    std::string output_;
    std::set<std::string> usedVars_;
};
