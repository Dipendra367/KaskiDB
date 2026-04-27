#pragma once
#include <string>

class TestRunner {
public:
    void runFile(const std::string& filepath);
    void runAll(const std::string& testDir);

private:
    int passed_ = 0;
    int failed_ = 0;
    int total_  = 0;

    void printSummary() const;
};