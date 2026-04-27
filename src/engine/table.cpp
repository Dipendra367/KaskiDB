#include "table.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <chrono>

using Clock = std::chrono::high_resolution_clock;

void Table::insert(const Row& row) {
    int pos = (int)rows_.size();
    rows_.push_back(row);
    for (const auto& [field, value] : row)
        index_.add(field, value, pos);
    std::cout << "[OK] Row inserted at position " << pos
              << ". Total rows: " << rows_.size() << "\n";
}

void Table::loadRows(const std::vector<Row>& rows) {
    rows_ = rows;
    rebuildIndex();
    std::cout << "[INFO] Index built for " << rows_.size() << " row(s).\n";
}

void Table::rebuildIndex() {
    index_.clear();
    for (int i = 0; i < (int)rows_.size(); i++)
        for (const auto& [field, value] : rows_[i])
            index_.add(field, value, i);
}

std::vector<Row> Table::selectAll() const { return rows_; }

bool Table::matchCondition(const Row& row, const Condition& cond) const {
    auto it = row.find(cond.field);
    if (it == row.end()) return false;
    const std::string& rowVal = it->second;
    try {
        double rv = std::stod(rowVal);
        double cv = std::stod(cond.value);
        if (cond.op == "=")  return rv == cv;
        if (cond.op == ">")  return rv > cv;
        if (cond.op == "<")  return rv < cv;
        if (cond.op == ">=") return rv >= cv;
        if (cond.op == "<=") return rv <= cv;
    } catch (...) {
        if (cond.op == "=")  return rowVal == cond.value;
        if (cond.op == ">")  return rowVal > cond.value;
        if (cond.op == "<")  return rowVal < cond.value;
    }
    return false;
}

// NEW: all conditions must match (AND logic)
bool Table::matchAllConditions(const Row& row,
                                const std::vector<Condition>& conds) const {
    for (const auto& cond : conds)
        if (!matchCondition(row, cond)) return false;
    return true;
}

std::vector<Row> Table::selectWhere(const Condition& cond) const {
    auto start = Clock::now();
    std::vector<Row> results;

    if (cond.op == "=" && index_.hasIndex(cond.field)) {
        auto positions = index_.lookup(cond.field, cond.value);
        for (int pos : positions)
            if (pos < (int)rows_.size())
                results.push_back(rows_[pos]);
        auto end = Clock::now();
        double ms = std::chrono::duration<double, std::milli>(end - start).count();
        std::cout << "[INDEX] Used index on '" << cond.field
                  << "'. Query executed in " << ms << " ms.\n";
    } else {
        for (const auto& row : rows_)
            if (matchCondition(row, cond))
                results.push_back(row);
        auto end = Clock::now();
        double ms = std::chrono::duration<double, std::milli>(end - start).count();
        std::cout << "[SCAN] Linear scan on '" << cond.field
                  << "'. Query executed in " << ms << " ms.\n";
    }
    return results;
}

// NEW: multi-condition select
std::vector<Row> Table::selectWhereAll(const std::vector<Condition>& conds) const {
    auto start = Clock::now();
    std::vector<Row> results;

    if (conds.empty()) return selectAll();

    // If only one condition, use existing optimized path
    if (conds.size() == 1) return selectWhere(conds[0]);

    // For AND: use index on first equality condition to narrow candidates
    // then filter the rest with linear check
    int indexCond = -1;
    for (int i = 0; i < (int)conds.size(); i++) {
        if (conds[i].op == "=" && index_.hasIndex(conds[i].field)) {
            indexCond = i; break;
        }
    }

    if (indexCond >= 0) {
        // Start from index candidates
        auto positions = index_.lookup(conds[indexCond].field,
                                       conds[indexCond].value);
        for (int pos : positions) {
            if (pos >= (int)rows_.size()) continue;
            if (matchAllConditions(rows_[pos], conds))
                results.push_back(rows_[pos]);
        }
        auto end = Clock::now();
        double ms = std::chrono::duration<double, std::milli>(end - start).count();
        std::cout << "[INDEX+AND] Used index on '" << conds[indexCond].field
                  << "' + " << conds.size() - 1 << " filter(s). "
                  << "Query executed in " << ms << " ms.\n";
    } else {
        // Full scan, check all conditions
        for (const auto& row : rows_)
            if (matchAllConditions(row, conds))
                results.push_back(row);
        auto end = Clock::now();
        double ms = std::chrono::duration<double, std::milli>(end - start).count();
        std::cout << "[SCAN+AND] Linear scan with " << conds.size()
                  << " condition(s). Query executed in " << ms << " ms.\n";
    }
    return results;
}

int Table::deleteWhere(const Condition& cond) {
    int deleted = 0;
    std::vector<Row> remaining;
    for (const auto& row : rows_) {
        if (matchCondition(row, cond)) deleted++;
        else remaining.push_back(row);
    }
    if (deleted > 0) { rows_ = remaining; rebuildIndex(); }
    return deleted;
}

int Table::updateWhere(const Condition& cond, const Row& newValues) {
    int updated = 0;
    for (auto& row : rows_) {
        if (matchCondition(row, cond)) {
            int pos = (int)(&row - &rows_[0]);
            for (const auto& [field, value] : row)
                index_.remove(field, value, pos);
            for (const auto& [field, value] : newValues)
                row[field] = value;
            for (const auto& [field, value] : row)
                index_.add(field, value, pos);
            updated++;
        }
    }
    return updated;
}

std::vector<std::string> Table::getColumnOrder(const Row& row) const {
    std::vector<std::string> keys;
    for (const auto& [k, v] : row) keys.push_back(k);
    std::sort(keys.begin(), keys.end());
    return keys;
}

void Table::printRow(const Row& row) const {
    auto cols = getColumnOrder(row);
    for (const auto& col : cols)
        std::cout << std::setw(14) << std::left << col << " : " << row.at(col) << "\n";
    std::cout << std::string(30, '-') << "\n";
}

void Table::printResults(const std::vector<Row>& results) const {
    if (results.empty()) { std::cout << "[INFO] No rows matched.\n"; return; }
    std::cout << "\n" << std::string(30, '=') << "\n";
    std::cout << "  " << results.size() << " row(s) found\n";
    std::cout << std::string(30, '=') << "\n";
    for (const auto& row : results) printRow(row);
}
void Table::benchmark(int numRows) {
    std::cout << "\n[BENCHMARK] Inserting " << numRows << " rows...\n";

    // Clear existing data
    rows_.clear();
    index_.clear();

    // Insert rows silently
    auto insertStart = Clock::now();
    for (int i = 0; i < numRows; i++) {
        Row row;
        row["id"]   = std::to_string(i);
        row["name"] = "user_" + std::to_string(i);
        row["age"]  = std::to_string(18 + (i % 50));
        int pos = (int)rows_.size();
        rows_.push_back(row);
        for (const auto& [field, value] : row)
            index_.add(field, value, pos);
    }
    auto insertEnd = Clock::now();
    double insertMs = std::chrono::duration<double, std::milli>
                      (insertEnd - insertStart).count();
    std::cout << "[BENCHMARK] Inserted " << numRows
              << " rows in " << insertMs << " ms.\n\n";

    // --- Index lookup (equality) ---
    std::string targetName = "user_" + std::to_string(numRows / 2);
    Condition condIndex;
    condIndex.field  = "name";
    condIndex.op     = "=";
    condIndex.value  = targetName;
    condIndex.active = true;

    auto t1 = Clock::now();
    auto idxResults = selectWhere(condIndex);
    auto t2 = Clock::now();
    double idxMs = std::chrono::duration<double, std::milli>(t2 - t1).count();

    // --- Linear scan (range) ---
    Condition condScan;
    condScan.field  = "age";
    condScan.op     = ">";
    condScan.value  = "40";
    condScan.active = true;

    auto t3 = Clock::now();
    auto scanResults = selectWhere(condScan);
    auto t4 = Clock::now();
    double scanMs = std::chrono::duration<double, std::milli>(t4 - t3).count();

    // --- Manual linear scan (no index) for comparison ---
    auto t5 = Clock::now();
    std::vector<Row> manualResults;
    for (const auto& row : rows_) {
        auto it = row.find("name");
        if (it != row.end() && it->second == targetName)
            manualResults.push_back(row);
    }
    auto t6 = Clock::now();
    double manualMs = std::chrono::duration<double, std::milli>(t6 - t5).count();

    // --- Results ---
    std::cout << std::string(40, '=') << "\n";
    std::cout << "  BENCHMARK RESULTS (" << numRows << " rows)\n";
    std::cout << std::string(40, '=') << "\n";
    std::cout << std::left
              << std::setw(28) << "Index lookup (name=X)"
              << idxMs << " ms"
              << "  [" << idxResults.size() << " row(s)]\n";
    std::cout << std::setw(28) << "Linear scan (age>40)"
              << scanMs << " ms"
              << "  [" << scanResults.size() << " row(s)]\n";
    std::cout << std::setw(28) << "Manual scan (no index)"
              << manualMs << " ms"
              << "  [" << manualResults.size() << " row(s)]\n";
    std::cout << std::string(40, '-') << "\n";

    double speedup = (manualMs > 0) ? (manualMs / idxMs) : 0;
    std::cout << "Index is " << speedup << "x faster than linear scan\n";
    std::cout << std::string(40, '=') << "\n\n";

    // Restore clean state
    rows_.clear();
    index_.clear();
    std::cout << "[BENCHMARK] Table cleared. Ready for normal use.\n";
}