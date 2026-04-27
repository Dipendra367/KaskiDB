#include "storage.h"
#include <fstream>
#include <sstream>
#include <iostream>

Storage::Storage(const std::string& filepath) : filepath_(filepath) {}

std::string Storage::serializeRow(const Row& row) const {
    std::string result;
    for (const auto& [k, v] : row) {
        if (!result.empty()) result += ",";
        result += k + "=" + v;
    }
    return result;
}

Row Storage::deserializeRow(const std::string& line) const {
    Row row;
    std::istringstream ss(line);
    std::string token;
    while (std::getline(ss, token, ',')) {
        size_t eq = token.find('=');
        if (eq == std::string::npos) continue;
        std::string key = token.substr(0, eq);
        std::string val = token.substr(eq + 1);
        if (!key.empty() && !val.empty())
            row[key] = val;
    }
    return row;
}

void Storage::save(const Row& row) {
    std::ofstream file(filepath_, std::ios::app);
    if (!file.is_open()) {
        std::cerr << "[ERROR] Could not open file: " << filepath_ << "\n";
        return;
    }
    file << serializeRow(row) << "\n";
}

void Storage::rewriteAll(const std::vector<Row>& rows) {
    std::ofstream file(filepath_, std::ios::trunc); // overwrite
    if (!file.is_open()) {
        std::cerr << "[ERROR] Could not open file for rewrite.\n";
        return;
    }
    for (const auto& row : rows)
        file << serializeRow(row) << "\n";
    std::cout << "[OK] Database file rewritten with "
              << rows.size() << " row(s).\n";
}

std::vector<Row> Storage::loadAll() const {
    std::vector<Row> rows;
    std::ifstream file(filepath_);
    if (!file.is_open()) return rows;
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        Row row = deserializeRow(line);
        if (!row.empty()) rows.push_back(row);
    }
    return rows;
}