#include "httplib.h"
#include "table.h"
#include "storage.h"
#include "schema.h"
#include <iostream>

// Forward declarations from server.cpp
extern Table   g_table;
extern Schema  g_schema;
extern Storage* g_storage;
void startServer();

int main() {
    const std::string DB_FILE = "../data/database.db";
    static Storage storage(DB_FILE);
    g_storage = &storage;

    auto saved = storage.loadAll();
    g_table.loadRows(saved);
    std::cout << "[INFO] Loaded " << saved.size() << " row(s) from disk.\n";

    startServer();
    return 0;
}