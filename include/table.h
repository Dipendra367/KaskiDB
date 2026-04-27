#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include "parser.h"
#include "index.h"

using Row = std::unordered_map<std::string, std::string>;

class Table {
public:
    void insert(const Row& row);
    void loadRows(const std::vector<Row>& rows);
    std::vector<Row> selectAll() const;
    std::vector<Row> selectWhere(const Condition& cond) const;
    std::vector<Row> selectWhereAll(const std::vector<Condition>& conds) const;
    int deleteWhere(const Condition& cond);
    int updateWhere(const Condition& cond, const Row& newValues);
    void benchmark(int numRows);  // ← new
    void printRow(const Row& row) const;
    void printResults(const std::vector<Row>& results) const;
    size_t rowCount() const { return rows_.size(); }
    const std::vector<Row>& getAllRows() const { return rows_; }

private:
    std::vector<Row> rows_;
    Index index_;

    void rebuildIndex();
    std::vector<std::string> getColumnOrder(const Row& row) const;
    bool matchCondition(const Row& row, const Condition& cond) const;
    bool matchAllConditions(const Row& row,
                            const std::vector<Condition>& conds) const;
};