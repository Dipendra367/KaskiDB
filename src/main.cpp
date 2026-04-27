#include <iostream>
#include <string>
#include <algorithm>
#include <iomanip>
#include <readline/readline.h>
#include <readline/history.h>
#include "table.h"
#include "parser.h"
#include "storage.h"
#include "schema.h"
#include "testrunner.h"

void printHelp() {
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════╗\n";
    std::cout << "║           mini-db  COMMAND REFERENCE         ║\n";
    std::cout << "╠══════════════════════════════════════════════╣\n";
    std::cout << "║  DATA COMMANDS                               ║\n";
    std::cout << "║  INSERT field=val field=val ...              ║\n";
    std::cout << "║  SELECT *                                    ║\n";
    std::cout << "║  SELECT * WHERE field=val                    ║\n";
    std::cout << "║  SELECT * WHERE f1>v1 AND f2=v2              ║\n";
    std::cout << "║  DELETE WHERE field=val                      ║\n";
    std::cout << "║  UPDATE field=val WHERE field=val            ║\n";
    std::cout << "╠══════════════════════════════════════════════╣\n";
    std::cout << "║  SCHEMA COMMANDS                             ║\n";
    std::cout << "║  CREATE TABLE name col TYPE col TYPE ...     ║\n";
    std::cout << "║  SCHEMA                                      ║\n";
    std::cout << "╠══════════════════════════════════════════════╣\n";
    std::cout << "║  SYSTEM COMMANDS                             ║\n";
    std::cout << "║  BENCHMARK [n]   run perf test (default 10k)║\n";
    std::cout << "║  TEST            run all test files          ║\n";
    std::cout << "║  TEST file.txt   run single test file        ║\n";
    std::cout << "║  CLEAR           clear the screen            ║\n";
    std::cout << "║  HELP            show this menu              ║\n";
    std::cout << "║  EXIT            quit mini-db                ║\n";
    std::cout << "╠══════════════════════════════════════════════╣\n";
    std::cout << "║  OPERATORS:  =  >  <  >=  <=                 ║\n";
    std::cout << "║  TYPES:      STRING  INT  FLOAT              ║\n";
    std::cout << "║  TIP: Use ↑↓ arrows for command history      ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n";
    std::cout << "\n";
}

void printBanner(size_t loadedRows) {
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════╗\n";
    std::cout << "║         mini-db v1.0  — final release        ║\n";
    std::cout << "║   parser · engine · index · storage · cli   ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n";
    if (loadedRows > 0)
        std::cout << "  [INFO] Loaded " << loadedRows << " row(s) from disk.\n";
    std::cout << "  Type HELP for commands, EXIT to quit.\n\n";
}

int main() {
    const std::string DB_FILE = "../data/database.db";

    Storage storage(DB_FILE);
    Table   table;
    Schema  schema;

    auto saved = storage.loadAll();
    table.loadRows(saved);

    printBanner(saved.size());

    // readline history setup
    using_history();

    while (true) {
        // readline gives us free line editing + history
        char* raw = readline("db> ");
        if (!raw) { std::cout << "\nBye!\n"; break; }

        std::string line(raw);
        free(raw);

        // trim
        line.erase(0, line.find_first_not_of(" \t"));
        line.erase(line.find_last_not_of(" \t\r\n") + 1);
        if (line.empty()) continue;

        // add to history (↑↓ navigation)
        add_history(line.c_str());

        std::string upperLine = line;
        std::transform(upperLine.begin(), upperLine.end(),
                       upperLine.begin(), ::toupper);

        // --- EXIT ---
        if (upperLine == "EXIT" || upperLine == "QUIT") {
            std::cout << "Bye!\n";
            break;
        }

        // --- CLEAR ---
        if (upperLine == "CLEAR" || upperLine == "CLS") {
            system("clear");
            printBanner(table.rowCount());
            continue;
        }

        // --- HELP ---
        if (upperLine == "HELP") {
            printHelp();
            continue;
        }

        // --- SCHEMA display ---
        if (upperLine == "SCHEMA") {
            if (!schema.defined) {
                std::cout << "[INFO] No schema defined. Running in free mode.\n";
            } else {
                std::cout << "\nTable: " << schema.tableName << "\n";
                std::cout << std::string(30, '-') << "\n";
                for (const auto& col : schema.columns)
                    std::cout << std::setw(14) << std::left << col.name
                              << " : " << Schema::typeName(col.type) << "\n";
                std::cout << std::string(30, '-') << "\n";
            }
            continue;
        }

        // --- BENCHMARK ---
        if (upperLine.substr(0, 9) == "BENCHMARK") {
            int n = 10000;
            std::string rest = line.size() > 9 ? line.substr(9) : "";
            rest.erase(0, rest.find_first_not_of(" \t"));
            if (!rest.empty()) {
                try { n = std::stoi(rest); } catch (...) {}
            }
            table.benchmark(n);
            continue;
        }

        // --- TEST ---
        if (upperLine.substr(0, 4) == "TEST") {
            std::string arg = line.size() > 4 ? line.substr(4) : "";
            arg.erase(0, arg.find_first_not_of(" \t"));
            TestRunner runner;
            if (arg.empty())
                runner.runAll("../tests");
            else
                runner.runFile("../tests/" + arg);
            continue;
        }

        // --- Parse and execute ---
        Command cmd = parse(line);

        switch (cmd.type) {

            case CommandType::CREATE: {
                if (cmd.tableName.empty()) {
                    std::cout << "[ERROR] Usage: CREATE TABLE name col TYPE\n";
                    break;
                }
                schema.tableName = cmd.tableName;
                schema.columns.clear();
                for (const auto& def : cmd.columnDefs) {
                    Column col;
                    col.name = def.name;
                    col.type = Schema::parseType(def.type);
                    schema.columns.push_back(col);
                }
                schema.defined = true;
                std::cout << "[OK] Schema created for table '"
                          << schema.tableName << "' with "
                          << schema.columns.size() << " column(s).\n";
                break;
            }

            case CommandType::INSERT: {
                if (cmd.data.empty()) {
                    std::cout << "[ERROR] No fields provided.\n";
                    break;
                }
                std::string err = schema.validate(cmd.data);
                if (!err.empty()) { std::cout << err << "\n"; break; }
                table.insert(cmd.data);
                storage.save(cmd.data);
                break;
            }

            case CommandType::SELECT: {
                std::vector<Row> results;
                if (!cmd.conditions.empty())
                    results = table.selectWhereAll(cmd.conditions);
                else
                    results = table.selectAll();
                table.printResults(results);
                break;
            }

            case CommandType::DELETE: {
                if (cmd.conditions.empty()) {
                    std::cout << "[ERROR] DELETE requires WHERE clause.\n";
                    break;
                }
                int n = table.deleteWhere(cmd.conditions[0]);
                std::cout << "[OK] Deleted " << n << " row(s).\n";
                storage.rewriteAll(table.getAllRows());
                break;
            }

            case CommandType::UPDATE: {
                if (cmd.conditions.empty()) {
                    std::cout << "[ERROR] UPDATE requires WHERE clause.\n";
                    break;
                }
                if (cmd.setValues.empty()) {
                    std::cout << "[ERROR] No values to update.\n";
                    break;
                }
                int n = table.updateWhere(cmd.conditions[0], cmd.setValues);
                std::cout << "[OK] Updated " << n << " row(s).\n";
                storage.rewriteAll(table.getAllRows());
                break;
            }

            default:
                std::cout << "[ERROR] Unknown command. Type HELP for reference.\n";
        }
    }

    return 0;
}