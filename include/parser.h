#pragma once
#include <string>
#include <vector>
#include <unordered_map>

enum class CommandType { INSERT, SELECT, DELETE, UPDATE, CREATE, UNKNOWN };

struct Condition {
    std::string field;
    std::string op;
    std::string value;
    bool active = false;
};

struct ColumnDef {
    std::string name;
    std::string type; // "STRING", "INT", "FLOAT"
};

struct Command {
    CommandType type = CommandType::UNKNOWN;
    std::vector<std::string> fields;
    bool selectAll = false;
    std::unordered_map<std::string, std::string> data;
    std::unordered_map<std::string, std::string> setValues;
    std::vector<Condition> conditions;
    std::string tableName;           // for CREATE TABLE
    std::vector<ColumnDef> columnDefs; // for CREATE TABLE
};

Command parse(const std::string& input);