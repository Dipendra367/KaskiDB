#pragma once
#include <string>
#include <vector>
#include "table.h"

class Storage {
public:
    explicit Storage(const std::string& filepath);
    void save(const Row& row);
    void rewriteAll(const std::vector<Row>& rows); // ← new
    std::vector<Row> loadAll() const;

private:
    std::string filepath_;
    std::string serializeRow(const Row& row) const;
    Row deserializeRow(const std::string& line) const;
};