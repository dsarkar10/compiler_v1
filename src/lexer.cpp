#include "lexer.h"
#include <cctype>
#include <stdexcept>

Lexer::Lexer(std::string source) : source_(std::move(source)) {}

char Lexer::peek() const {
    if (pos_ >= source_.size()) return '\0';
    return source_[pos_];
}

char Lexer::advance() {
    if (pos_ >= source_.size()) return '\0';
    return source_[pos_++];
}

void Lexer::skipWhitespace() {
    while (peek() == ' ' || peek() == '\t') advance();
}

Token Lexer::readNumber() {
    size_t start = pos_;
    while (std::isdigit(peek())) advance();
    std::string lexeme = source_.substr(start, pos_ - start);
    return {Token::NUMBER, lexeme, std::stoll(lexeme)};
}

Token Lexer::readIdent() {
    size_t start = pos_;
    while (std::isalnum(peek()) || peek() == '_') advance();
    std::string lexeme = source_.substr(start, pos_ - start);
    if (lexeme == "print") return {Token::PRINT, lexeme};
    return {Token::IDENT, lexeme};
}

void Lexer::tokenize() {
    tokens_.clear();
    while (pos_ < source_.size()) {
        skipWhitespace();
        char c = peek();
        if (c == '\0') break;

        if (c == '\n') {
            advance();
            tokens_.push_back({Token::NEWLINE, "\\n"});
            continue;
        }

        if (c == '/' && pos_ + 1 < source_.size() && source_[pos_ + 1] == '/') {
            while (peek() != '\n' && peek() != '\0') advance();
            continue;
        }

        switch (c) {
            case '+': advance(); tokens_.push_back({Token::PLUS, "+"}); break;
            case '-': advance(); tokens_.push_back({Token::MINUS, "-"}); break;
            case '*': advance(); tokens_.push_back({Token::STAR, "*"}); break;
            case '/': advance(); tokens_.push_back({Token::SLASH, "/"}); break;
            case '=': advance(); tokens_.push_back({Token::EQUALS, "="}); break;
            case '(': advance(); tokens_.push_back({Token::LPAREN, "("}); break;
            case ')': advance(); tokens_.push_back({Token::RPAREN, ")"}); break;
            default:
                if (std::isdigit(c)) {
                    tokens_.push_back(readNumber());
                } else if (std::isalpha(c) || c == '_') {
                    tokens_.push_back(readIdent());
                } else {
                    advance();
                }
        }
    }
    tokens_.push_back({Token::END, ""});
}
