#include "httplib.h"
#include "table.h"
#include "parser.h"
#include "storage.h"
#include "schema.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <algorithm>
#include <chrono>

using Clock = std::chrono::high_resolution_clock;

Table    g_table;
Schema   g_schema;
Storage* g_storage = nullptr;

std::string executeCommand(const std::string& raw) {
    std::ostringstream out;
    std::string trimmed = raw;
    trimmed.erase(0, trimmed.find_first_not_of(" \t"));
    trimmed.erase(trimmed.find_last_not_of(" \t\r\n") + 1);
    if (trimmed.empty()) return "";

    std::string upper = trimmed;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

    // --- CLEAR ---
    if (upper == "CLEAR" || upper == "CLS") {
        return "__CLEAR__\n";
    }

    // --- HELP ---
    if (upper == "HELP") {
        out << "Commands:\n";
        out << "  INSERT field=val ...\n";
        out << "  SELECT * [WHERE field op val [AND ...]]\n";
        out << "  DELETE WHERE field op val\n";
        out << "  UPDATE field=val WHERE field op val\n";
        out << "  CREATE TABLE name col TYPE ...\n";
        out << "  SCHEMA\n";
        out << "  BENCHMARK [n]\n";
        out << "  Operators: =  >  <  >=  <=\n";
        return out.str();
    }

    // --- SCHEMA ---
    if (upper == "SCHEMA") {
        if (!g_schema.defined) {
            out << "[INFO] No schema defined. Free mode.\n";
        } else {
            out << "Table: " << g_schema.tableName << "\n";
            out << std::string(28, '-') << "\n";
            for (const auto& col : g_schema.columns)
                out << col.name << " : " << Schema::typeName(col.type) << "\n";
        }
        return out.str();
    }

    // --- BENCHMARK ---
    if (upper.substr(0, 9) == "BENCHMARK") {
        int n = 10000;
        std::string rest = trimmed.size() > 9 ? trimmed.substr(9) : "";
        rest.erase(0, rest.find_first_not_of(" \t"));
        if (!rest.empty()) try { n = std::stoi(rest); } catch (...) {}

        Table tmp;
        auto t0 = Clock::now();
        for (int i = 0; i < n; i++) {
            Row row;
            row["id"]   = std::to_string(i);
            row["name"] = "user_" + std::to_string(i);
            row["age"]  = std::to_string(18 + i % 50);
            tmp.insert(row);
        }
        double insertMs = std::chrono::duration<double,std::milli>(Clock::now()-t0).count();

        Condition c; c.field="name"; c.op="=";
        c.value="user_"+std::to_string(n/2); c.active=true;
        auto t2 = Clock::now();
        auto idxRes = tmp.selectWhere(c);
        double idxMs = std::chrono::duration<double,std::milli>(Clock::now()-t2).count();

        Condition c2; c2.field="age"; c2.op=">"; c2.value="40"; c2.active=true;
        auto t4 = Clock::now();
        auto scanRes = tmp.selectWhere(c2);
        double scanMs = std::chrono::duration<double,std::milli>(Clock::now()-t4).count();

        double speedup = idxMs > 0 ? scanMs / idxMs : 0;
        out << "BENCHMARK (" << n << " rows)\n";
        out << std::string(32, '-') << "\n";
        out << "Insert time     : " << insertMs << " ms\n";
        out << "Index lookup    : " << idxMs << " ms\n";
        out << "Linear scan     : " << scanMs << " ms\n";
        out << "Speedup         : " << speedup << "x\n";
        return out.str();
    }

    // --- Parse commands ---
    Command cmd = parse(trimmed);

    switch (cmd.type) {
        case CommandType::CREATE: {
            if (cmd.tableName.empty()) {
                out << "[ERROR] Usage: CREATE TABLE name col TYPE\n"; break;
            }
            g_schema.tableName = cmd.tableName;
            g_schema.columns.clear();
            for (const auto& def : cmd.columnDefs) {
                Column col;
                col.name = def.name;
                col.type = Schema::parseType(def.type);
                g_schema.columns.push_back(col);
            }
            g_schema.defined = true;
            out << "[OK] Schema created for '" << g_schema.tableName
                << "' with " << g_schema.columns.size() << " column(s).\n";
            break;
        }
        case CommandType::INSERT: {
            if (cmd.data.empty()) { out << "[ERROR] No fields.\n"; break; }
            std::string err = g_schema.validate(cmd.data);
            if (!err.empty()) { out << err << "\n"; break; }
            g_table.insert(cmd.data);
            if (g_storage) g_storage->save(cmd.data);
            out << "[OK] Inserted. Total rows: " << g_table.rowCount() << "\n";
            break;
        }
        case CommandType::SELECT: {
            auto t0 = Clock::now();
            std::vector<Row> results;
            if (!cmd.conditions.empty())
                results = g_table.selectWhereAll(cmd.conditions);
            else
                results = g_table.selectAll();
            double ms = std::chrono::duration<double,std::milli>(Clock::now()-t0).count();
            out << results.size() << " row(s) found  [" << ms << " ms]\n";
            out << std::string(28, '-') << "\n";
            for (const auto& row : results) {
                std::vector<std::string> keys;
                for (const auto& [k,v] : row) keys.push_back(k);
                std::sort(keys.begin(), keys.end());
                for (const auto& k : keys)
                    out << k << " : " << row.at(k) << "\n";
                out << std::string(28, '-') << "\n";
            }
            break;
        }
        case CommandType::DELETE: {
            if (cmd.conditions.empty()) { out << "[ERROR] Need WHERE.\n"; break; }
            int n = g_table.deleteWhere(cmd.conditions[0]);
            if (g_storage) g_storage->rewriteAll(g_table.getAllRows());
            out << "[OK] Deleted " << n << " row(s).\n";
            break;
        }
        case CommandType::UPDATE: {
            if (cmd.conditions.empty() || cmd.setValues.empty()) {
                out << "[ERROR] Need WHERE and values.\n"; break;
            }
            int n = g_table.updateWhere(cmd.conditions[0], cmd.setValues);
            if (g_storage) g_storage->rewriteAll(g_table.getAllRows());
            out << "[OK] Updated " << n << " row(s).\n";
            break;
        }
        default:
            out << "[ERROR] Unknown command. Type HELP.\n";
    }
    return out.str();
}

void startServer() {
    httplib::Server svr;

    svr.Get("/", [](const httplib::Request&, httplib::Response& res) {
        std::ifstream f("../src/dashboard.html");
        if (!f.is_open()) {
            res.set_content("dashboard.html not found", "text/plain");
            return;
        }
        std::ostringstream ss;
        ss << f.rdbuf();
        res.set_content(ss.str(), "text/html");
    });

    svr.Post("/query", [](const httplib::Request& req, httplib::Response& res) {
        std::string result = executeCommand(req.body);
        res.set_content(result, "text/plain");
        res.set_header("Access-Control-Allow-Origin", "*");
    });

    svr.Get("/stats", [](const httplib::Request&, httplib::Response& res) {
        std::string json = "{\"rows\":" + std::to_string(g_table.rowCount()) + "}";
        res.set_content(json, "application/json");
        res.set_header("Access-Control-Allow-Origin", "*");
    });

    std::cout << "\n================================\n";
    std::cout << "  mini-db server starting...\n";
    std::cout << "  Open: http://localhost:8080\n";
    std::cout << "================================\n\n";

    svr.listen("0.0.0.0", 8080);
}