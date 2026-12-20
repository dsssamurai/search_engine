#pragma once
#include <unordered_map>
#include <string>
#include <vector>
#include <utility>
class Spellchecker{
    private:
    std::vector<std::pair<std::string, int>> sorted_dictionary;
public:
    explicit Spellchecker(const std::unordered_map<std::string, int>& vocabulary);
    std::string remove_mistakes(const std::string& word) const;
};
