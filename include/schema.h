#pragma once
#include <string>
#include <vector>
#include <unordered_map>

enum class DataType { STRING, INT, FLOAT };

struct Column {
    std::string name;
    DataType    type;
    bool        required = true;
};

struct Schema {
    std::string         tableName;
    std::vector<Column> columns;
    bool                defined = false; // false = no schema yet (free mode)

    // Returns empty string if valid, error message if not
    std::string validate(const std::unordered_map<std::string,
                         std::string>& row) const;

    // Convert type enum to string for display
    static std::string typeName(DataType t);
    static DataType    parseType(const std::string& s);
};