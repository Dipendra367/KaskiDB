#include "parser.h"
#include "lexer.h"
#include "token.h"
#include <algorithm>

Command parse(const std::string& raw) {
    Command cmd;
    Lexer lexer(raw);
    auto tokens = lexer.tokenize();
    size_t i = 0;

    auto peek = [&]() -> Token {
        return i < tokens.size() ? tokens[i] : Token{TokenType::END, ""};
    };
    auto consume = [&]() -> Token {
        return i < tokens.size() ? tokens[i++] : Token{TokenType::END, ""};
    };

    if (peek().type != TokenType::KEYWORD) return cmd;
    std::string keyword = consume().value;

    // --- SELECT ---
    if (keyword == "SELECT") {
        cmd.type = CommandType::SELECT;
        while (peek().type != TokenType::KEYWORD && peek().type != TokenType::END) {
            Token t = consume();
            if (t.type == TokenType::STAR) cmd.selectAll = true;
            else if (t.type == TokenType::IDENTIFIER) cmd.fields.push_back(t.value);
            if (peek().type == TokenType::COMMA) consume();
        }
        if (cmd.fields.empty()) cmd.selectAll = true;
        if (peek().type == TokenType::KEYWORD && peek().value == "WHERE") {
            consume();
            while (peek().type != TokenType::END) {
                if (peek().type == TokenType::KEYWORD && peek().value == "AND") {
                    consume(); continue;
                }
                Condition cond;
                if (peek().type == TokenType::IDENTIFIER) cond.field = consume().value;
                if (peek().type == TokenType::OP)         cond.op    = consume().value;
                if (peek().type == TokenType::VALUE)      cond.value = consume().value;
                if (!cond.field.empty() && !cond.op.empty() && !cond.value.empty()) {
                    cond.active = true;
                    cmd.conditions.push_back(cond);
                }
            }
        }
    }

    // --- INSERT ---
    else if (keyword == "INSERT") {
        cmd.type = CommandType::INSERT;
        while (peek().type != TokenType::END) {
            if (peek().type == TokenType::IDENTIFIER) {
                std::string key = consume().value;
                if (peek().type == TokenType::OP && peek().value == "=") {
                    consume();
                    if (peek().type == TokenType::VALUE ||
                        peek().type == TokenType::IDENTIFIER)
                        cmd.data[key] = consume().value;
                }
            } else { consume(); }
        }
    }

    // --- DELETE ---
    else if (keyword == "DELETE") {
        cmd.type = CommandType::DELETE;
        if (peek().type == TokenType::KEYWORD && peek().value == "WHERE") {
            consume();
            Condition cond;
            if (peek().type == TokenType::IDENTIFIER) cond.field = consume().value;
            if (peek().type == TokenType::OP)         cond.op    = consume().value;
            if (peek().type == TokenType::VALUE)      cond.value = consume().value;
            if (!cond.field.empty()) { cond.active = true; cmd.conditions.push_back(cond); }
        }
    }

    // --- UPDATE ---
    else if (keyword == "UPDATE") {
        cmd.type = CommandType::UPDATE;
        while (peek().type != TokenType::END) {
            if (peek().type == TokenType::KEYWORD && peek().value == "WHERE") break;
            if (peek().type == TokenType::IDENTIFIER) {
                std::string key = consume().value;
                if (peek().type == TokenType::OP && peek().value == "=") {
                    consume();
                    if (peek().type == TokenType::VALUE ||
                        peek().type == TokenType::IDENTIFIER)
                        cmd.setValues[key] = consume().value;
                }
            } else { consume(); }
        }
        if (peek().type == TokenType::KEYWORD && peek().value == "WHERE") {
            consume();
            Condition cond;
            if (peek().type == TokenType::IDENTIFIER) cond.field = consume().value;
            if (peek().type == TokenType::OP)         cond.op    = consume().value;
            if (peek().type == TokenType::VALUE)      cond.value = consume().value;
            if (!cond.field.empty()) { cond.active = true; cmd.conditions.push_back(cond); }
        }
    }

    // --- CREATE TABLE ---
    // Input: CREATE TABLE users name STRING age INT
    // Tokens: KEYWORD(CREATE) KEYWORD(TABLE) IDENT(users) IDENT(name) IDENT(STRING) IDENT(age) IDENT(INT)
    else if (keyword == "CREATE") {
        if (peek().type == TokenType::KEYWORD && peek().value == "TABLE") {
            consume(); // eat TABLE
            cmd.type = CommandType::CREATE;

            // table name
            if (peek().type == TokenType::IDENTIFIER)
                cmd.tableName = consume().value;

            // column pairs: IDENT(colName) IDENT(colType) ...
            while (peek().type != TokenType::END) {
                std::string colName, colType = "STRING";

                // expect identifier for column name
                if (peek().type != TokenType::IDENTIFIER) { consume(); continue; }
                colName = consume().value;

                // expect identifier for column type
                if (peek().type == TokenType::IDENTIFIER)
                    colType = consume().value;

                if (!colName.empty())
                    cmd.columnDefs.push_back({colName, colType});

                // skip optional comma
                if (peek().type == TokenType::COMMA) consume();
            }
        }
    }

    return cmd;
}