#pragma once
#include <string>
#include <vector>
#include <unordered_map>

class Index {
public:
    // Add a row's field value → row position mapping
    void add(const std::string& field, const std::string& value, int rowPos);

    // Remove all entries for a given row position
    void remove(const std::string& field, const std::string& value, int rowPos);

    // Lookup row positions for field=value
    std::vector<int> lookup(const std::string& field, const std::string& value) const;

    // Rebuild index from scratch
    void clear();

    bool hasIndex(const std::string& field) const;

private:
    // field → value → list of row positions
    std::unordered_map<std::string,
        std::unordered_map<std::string, std::vector<int>>> index_;
};