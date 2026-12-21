#include "search/spellchecker.hpp"
#include "search/tokenizer.hpp"
#include <unordered_set>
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

        return std::tie(leftLength, right.second, left.first)
             < std::tie(rightLength, left.second, right.first);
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

std::vector<std::string> Spellchecker::prepareQuery(
    std::string_view query,
    const std::unordered_map<std::string, int>& vocabulary,
    std::vector<std::string>& spellingMessages
) const {
    const auto tokens = Tokenizer::tokenize(query);

    std::vector<std::string> queryTokens;
    std::unordered_set<std::string> seenInput;
    std::unordered_set<std::string> seen;

    for (const auto& token : tokens) {
        if (!seenInput.insert(token).second) {
            continue;
        }

        std::string corrected = token;
        if (vocabulary.find(token) == vocabulary.end()) {
            corrected = remove_mistakes(token);

            if (corrected.empty()) {
                spellingMessages.push_back("excluded: " + token);
                continue;
            }

            spellingMessages.push_back("corrected: " + token + " -> " + corrected);
        }

        if (seen.insert(corrected).second) {
            queryTokens.push_back(std::move(corrected));
        }
    }

    return queryTokens;
}
