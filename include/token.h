#pragma once
#include <string>

enum class TokenType {
    KEYWORD,     // SELECT, INSERT, WHERE, AND
    IDENTIFIER,  // field names
    OP,          // =, >, <, >=, <=
    VALUE,       // values after =
    COMMA,       // ,
    STAR,        // *
    END          // end of input
};

struct Token {
    TokenType type;
    std::string value;
};