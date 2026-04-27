#include "schema.h"
#include <sstream>
#include <stdexcept>

std::string Schema::typeName(DataType t) {
    switch (t) {
        case DataType::INT:   return "INT";
        case DataType::FLOAT: return "FLOAT";
        default:              return "STRING";
    }
}

DataType Schema::parseType(const std::string& s) {
    std::string upper = s;
    for (auto& c : upper) c = toupper(c);
    if (upper == "INT")   return DataType::INT;
    if (upper == "FLOAT") return DataType::FLOAT;
    return DataType::STRING;
}

std::string Schema::validate(
        const std::unordered_map<std::string, std::string>& row) const {

    if (!defined) return ""; // no schema = accept anything

    // Check for unknown fields
    for (const auto& [key, _] : row) {
        bool found = false;
        for (const auto& col : columns)
            if (col.name == key) { found = true; break; }
        if (!found)
            return "[ERROR] Unknown field '" + key + "' not in schema.";
    }

    // Check required fields + type validation
    for (const auto& col : columns) {
        auto it = row.find(col.name);

        if (it == row.end()) {
            if (col.required)
                return "[ERROR] Missing required field '" + col.name + "'.";
            continue;
        }

        const std::string& val = it->second;

        // Type check
        if (col.type == DataType::INT) {
            try { std::stoi(val); }
            catch (...) {
                return "[ERROR] Field '" + col.name + "' expects INT, got '" + val + "'.";
            }
        } else if (col.type == DataType::FLOAT) {
            try { std::stof(val); }
            catch (...) {
                return "[ERROR] Field '" + col.name + "' expects FLOAT, got '" + val + "'.";
            }
        }
    }
    return ""; // valid
}