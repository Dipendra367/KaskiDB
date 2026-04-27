#include "lexer.h"
#include <cctype>
#include <algorithm>


Lexer::Lexer(const std::string& input) : input_(input) {}

char Lexer::current() const {
    return pos_ < input_.size() ? input_[pos_] : '\0';
}

char Lexer::peek() const {
    return (pos_ + 1) < input_.size() ? input_[pos_ + 1] : '\0';
}

void Lexer::advance() { if (pos_ < input_.size()) pos_++; }

void Lexer::skipWhitespace() {
    while (pos_ < input_.size() && std::isspace(current())) advance();
}

bool Lexer::isKeyword(const std::string& word) const {
    static const std::vector<std::string> keywords = {
        "SELECT", "INSERT", "DELETE", "UPDATE", "WHERE",
        "AND", "CREATE", "TABLE"
        // INT, STRING, FLOAT removed — treated as identifiers
    };
    std::string upper = word;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
    for (const auto& kw : keywords)
        if (kw == upper) return true;
    return false;
}
Token Lexer::readWord() {
    std::string word;
    while (pos_ < input_.size() && (std::isalnum(current()) || current() == '_'))
        word += current(), advance();

    std::string upper = word;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

    if (isKeyword(word))
        return { TokenType::KEYWORD, upper };
    return { TokenType::IDENTIFIER, word };
}
Token Lexer::readValue() {
    // Read until whitespace or comma
    std::string val;
    while (pos_ < input_.size() && !std::isspace(current()) && current() != ',')
        val += current(), advance();
    return { TokenType::VALUE, val };
}

Token Lexer::readOperator() {
    std::string op;
    op += current(); advance();
    if ((op == ">" || op == "<" || op == "!") && current() == '=')
        op += current(), advance();
    return { TokenType::OP, op };
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;

    while (pos_ < input_.size()) {
        skipWhitespace();
        if (pos_ >= input_.size()) break;

        char c = current();

        if (c == '*') {
            tokens.push_back({ TokenType::STAR, "*" });
            advance();
        } else if (c == ',') {
            tokens.push_back({ TokenType::COMMA, "," });
            advance();
        } else if (c == '(' || c == ')') {
            advance(); // skip parens
        } else if (c == '=' || c == '>' || c == '<' || c == '!') {
            tokens.push_back(readOperator());
            skipWhitespace();
            // value always follows an operator
            if (pos_ < input_.size() && !std::isspace(current()))
                tokens.push_back(readValue());
        } else if (std::isalpha(c) || c == '_') {
            tokens.push_back(readWord());
        } else if (std::isdigit(c)) {
            tokens.push_back(readValue());
        } else {
            advance();
        }
    }

    tokens.push_back({ TokenType::END, "" });
    return tokens;
}