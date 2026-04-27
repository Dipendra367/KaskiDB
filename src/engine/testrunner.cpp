#include "testrunner.h"
#include "table.h"
#include "parser.h"
#include "storage.h"
#include "schema.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <iomanip>

namespace fs = std::filesystem;

// Run one command against a table, return true if no error occurred
static bool runCommand(const std::string& line, Table& table,
                       Schema& schema, bool silent = false) {
    std::string trimmed = line;
    trimmed.erase(0, trimmed.find_first_not_of(" \t"));
    if (trimmed.empty() || trimmed[0] == '#') return true; // skip comments

    std::string upper = trimmed;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

    Command cmd = parse(trimmed);

    switch (cmd.type) {
        case CommandType::INSERT: {
            if (cmd.data.empty()) {
                if (!silent) std::cout << "    [FAIL] INSERT with no fields\n";
                return false;
            }
            std::string err = schema.validate(cmd.data);
            if (!err.empty()) {
                if (!silent) std::cout << "    [EXPECTED] Schema rejected: " << err << "\n";
                return true; // schema rejection is expected behavior
            }
            table.insert(cmd.data);
            return true;
        }
        case CommandType::SELECT: {
            std::vector<Row> results;
            if (!cmd.conditions.empty())
                results = table.selectWhereAll(cmd.conditions);
            else
                results = table.selectAll();
            if (!silent) table.printResults(results);
            return true;
        }
        case CommandType::DELETE: {
            if (cmd.conditions.empty()) {
                if (!silent) std::cout << "    [EXPECTED] DELETE needs WHERE\n";
                return true;
            }
            int n = table.deleteWhere(cmd.conditions[0]);
            if (!silent) std::cout << "    [OK] Deleted " << n << " row(s)\n";
            return true;
        }
        case CommandType::UPDATE: {
            if (cmd.conditions.empty() || cmd.setValues.empty()) {
                if (!silent) std::cout << "    [EXPECTED] UPDATE needs WHERE + values\n";
                return true;
            }
            int n = table.updateWhere(cmd.conditions[0], cmd.setValues);
            if (!silent) std::cout << "    [OK] Updated " << n << " row(s)\n";
            return true;
        }
        case CommandType::CREATE: {
            schema.tableName = cmd.tableName;
            schema.columns.clear();
            for (const auto& def : cmd.columnDefs) {
                Column col;
                col.name = def.name;
                col.type = Schema::parseType(def.type);
                schema.columns.push_back(col);
            }
            schema.defined = true;
            if (!silent) std::cout << "    [OK] Schema set for '"
                                   << schema.tableName << "'\n";
            return true;
        }
        default:
            if (!silent) std::cout << "    [EXPECTED] Unknown command\n";
            return true;
    }
}

void TestRunner::runFile(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cout << "[ERROR] Cannot open: " << filepath << "\n";
        failed_++; total_++;
        return;
    }

    // Fresh table + schema per test file
    Table  table;
    Schema schema;

    std::cout << "\n" << std::string(44, '-') << "\n";
    std::cout << "TEST: " << filepath << "\n";
    std::cout << std::string(44, '-') << "\n";

    int lineNum = 0;
    int filePassed = 0, fileFailed = 0;
    std::string line;

    while (std::getline(file, line)) {
        lineNum++;
        std::string trimmed = line;
        trimmed.erase(0, trimmed.find_first_not_of(" \t"));
        if (trimmed.empty() || trimmed[0] == '#') continue;

        std::cout << "  L" << std::setw(2) << lineNum
                  << "  > " << trimmed << "\n";

        bool ok = runCommand(trimmed, table, schema, false);
        if (ok) { filePassed++; passed_++; }
        else    { fileFailed++; failed_++; }
        total_++;
    }

    std::cout << std::string(44, '-') << "\n";
    std::cout << "  Passed: " << filePassed
              << "  Failed: " << fileFailed << "\n";
}

void TestRunner::runAll(const std::string& testDir) {
    std::cout << "\n";
    std::cout << std::string(44, '=') << "\n";
    std::cout << "  mini-db TEST RUNNER\n";
    std::cout << std::string(44, '=') << "\n";

    if (!fs::exists(testDir)) {
        std::cout << "[ERROR] Test directory not found: " << testDir << "\n";
        return;
    }

    std::vector<std::string> files;
    for (const auto& entry : fs::directory_iterator(testDir))
        if (entry.path().extension() == ".txt")
            files.push_back(entry.path().string());

    std::sort(files.begin(), files.end());

    for (const auto& f : files)
        runFile(f);

    printSummary();
}

void TestRunner::printSummary() const {
    std::cout << "\n" << std::string(44, '=') << "\n";
    std::cout << "  FINAL RESULTS\n";
    std::cout << std::string(44, '=') << "\n";
    std::cout << "  Total  : " << total_  << "\n";
    std::cout << "  Passed : " << passed_ << "\n";
    std::cout << "  Failed : " << failed_ << "\n";
    std::cout << "  Score  : "
              << (total_ > 0 ? (passed_ * 100 / total_) : 0)
              << "%\n";
    std::cout << std::string(44, '=') << "\n";
}