#pragma once

#include <string>
#include <vector>

struct Token {
    enum Type {
        NUMBER,
        IDENT,
        PLUS,
        MINUS,
        STAR,
        SLASH,
        EQUALS,
        LPAREN,
        RPAREN,
        PRINT,
        NEWLINE,
        END
    };
    Type type;
    std::string lexeme;
    long long value = 0;
};

class Lexer {
public:
    explicit Lexer(std::string source);
    void tokenize();

    std::vector<Token> tokens_;

private:
    char peek() const;
    char advance();
    void skipWhitespace();
    Token readNumber();
    Token readIdent();

    std::string source_;
    size_t pos_ = 0;
};
