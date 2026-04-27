#include "index.h"
#include <algorithm>

void Index::add(const std::string& field, const std::string& value, int rowPos) {
    index_[field][value].push_back(rowPos);
}

void Index::remove(const std::string& field, const std::string& value, int rowPos) {
    auto fit = index_.find(field);
    if (fit == index_.end()) return;
    auto vit = fit->second.find(value);
    if (vit == fit->second.end()) return;

    auto& vec = vit->second;
    vec.erase(std::remove(vec.begin(), vec.end(), rowPos), vec.end());
}

std::vector<int> Index::lookup(const std::string& field, const std::string& value) const {
    auto fit = index_.find(field);
    if (fit == index_.end()) return {};
    auto vit = fit->second.find(value);
    if (vit == fit->second.end()) return {};
    return vit->second;
}

void Index::clear() {
    index_.clear();
}

bool Index::hasIndex(const std::string& field) const {
    return index_.find(field) != index_.end();
}