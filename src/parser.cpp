#include "parser.h"
#include <stdexcept>

Parser::Parser(const std::vector<Token>& tokens) : tokens_(tokens) {}

const Token& Parser::peek() const {
    return tokens_[pos_];
}

const Token& Parser::advance() {
    return tokens_[pos_++];
}

bool Parser::match(Token::Type type) {
    if (peek().type == type) {
        advance();
        return true;
    }
    return false;
}

Program Parser::parse() {
    Program prog;
    while (peek().type != Token::END) {
        if (match(Token::NEWLINE)) continue;
        prog.push_back(parseStatement());
    }
    return prog;
}

Stmt Parser::parseStatement() {
    if (peek().type == Token::PRINT) {
        advance();
        auto expr = parseExpr();
        return PrintStmt{std::move(expr)};
    }
    if (peek().type == Token::IDENT) {
        std::string name = advance().lexeme;
        if (peek().type == Token::EQUALS) {
            advance();
            auto expr = parseExpr();
            return AssignStmt{name, std::move(expr)};
        }
        throw std::runtime_error("expected '=' after variable name");
    }
    throw std::runtime_error("unexpected token: " + peek().lexeme);
}

std::unique_ptr<Expr> Parser::parseExpr() {
    auto left = parseTerm();
    while (peek().type == Token::PLUS || peek().type == Token::MINUS) {
        BinOp op;
        if (match(Token::PLUS)) {
            op = BinOp::Add;
        } else {
            advance();
            op = BinOp::Sub;
        }
        auto right = parseTerm();
        left = std::make_unique<BinaryExpr>(std::move(left), op, std::move(right));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseTerm() {
    auto left = parseFactor();
    while (peek().type == Token::STAR || peek().type == Token::SLASH) {
        BinOp op;
        if (match(Token::STAR)) {
            op = BinOp::Mul;
        } else {
            advance();
            op = BinOp::Div;
        }
        auto right = parseFactor();
        left = std::make_unique<BinaryExpr>(std::move(left), op, std::move(right));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseFactor() {
    if (peek().type == Token::PLUS || peek().type == Token::MINUS) {
        char op = advance().lexeme[0];
        auto operand = parseFactor();
        return std::make_unique<UnaryExpr>(op, std::move(operand));
    }
    if (peek().type == Token::NUMBER) {
        auto tok = advance();
        return std::make_unique<NumberExpr>(tok.value);
    }
    if (peek().type == Token::IDENT) {
        auto tok = advance();
        return std::make_unique<VarExpr>(tok.lexeme);
    }
    if (match(Token::LPAREN)) {
        auto expr = parseExpr();
        if (!match(Token::RPAREN))
            throw std::runtime_error("expected ')'");
        return expr;
    }
    throw std::runtime_error("unexpected token: " + peek().lexeme);
}
