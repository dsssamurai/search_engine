#include "search/spellchecker.hpp"
#include <tuple>
#include <string_view>
#include <algorithm>
#include <rapidfuzz/distance/Levenshtein.hpp>
Spellchecker::Spellchecker(const std::unordered_map<std::string, int>& vocabulary){
    sorted_dictionary = std::vector<std::pair<std::string, int>>(vocabulary.begin(), vocabulary.end());
    std::sort(sorted_dictionary.begin(), sorted_dictionary.end(),
    [](const auto& left, const auto& right) {
        const auto leftLength = left.first.size();
        const auto rightLength = right.first.size();

        return std::tie(leftLength, right.second)
             < std::tie(rightLength, left.second);
    });
}
std::string Spellchecker::remove_mistakes(const std::string& token) const {
    std::size_t best_distance = 3;
    std::string_view best_word;
    int best_frequency = 0;

    for (const auto& [current_word, frequency] : sorted_dictionary) {
        const auto distance = rapidfuzz::levenshtein_distance(
            token, current_word, {1, 1, 1}, 2 //стоимость вставки, удаления и замены
        );

        if (distance > 2) {
            continue;
        }

        if (distance < best_distance ||
            (distance == best_distance && frequency > best_frequency)) {
            best_word = current_word;
            best_distance = distance;
            best_frequency = frequency;
        }
    }

    return std::string(best_word);
}
