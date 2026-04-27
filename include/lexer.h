#pragma once
#include "token.h"
#include <string>
#include <vector>

class Lexer {
public:
    explicit Lexer(const std::string& input);
    std::vector<Token> tokenize();

private:
    std::string input_;
    size_t pos_ = 0;

    char current() const;
    char peek() const;
    void advance();
    void skipWhitespace();
    Token readWord();
    Token readValue();
    Token readOperator();
    bool isKeyword(const std::string& word) const;
};