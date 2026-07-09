#pragma once

#include "ast.h"
#include "lexer.h"
#include <vector>

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens);
    Program parse();

private:
    Stmt parseStatement();
    std::unique_ptr<Expr> parseExpr();
    std::unique_ptr<Expr> parseTerm();
    std::unique_ptr<Expr> parseFactor();

    const Token& peek() const;
    const Token& advance();
    bool match(Token::Type type);

    const std::vector<Token>& tokens_;
    size_t pos_ = 0;
};
