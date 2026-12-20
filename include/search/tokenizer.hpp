#pragma once

#include <string>
#include <string_view>
#include <vector>

class Tokenizer {
public:
    static std::vector<std::string> tokenize(std::string_view text) {
        std::string current_word;
        std::vector<std::string> tokenized;

        for (char symbol : text) {
            if (symbol == '\'') {
                continue;
            }

            if (symbol >= 'A' && symbol <= 'Z') {
                symbol += 'a' - 'A';
            }

            if ((symbol >= 'a' && symbol <= 'z') ||
                (symbol >= '0' && symbol <= '9')) {
                current_word += symbol;
            } else if (!current_word.empty()) {
                tokenized.push_back(current_word);
                current_word.clear();
            }
        }

        if (!current_word.empty()) {
            tokenized.push_back(current_word);
        }

        return tokenized; //NRVO
    }
};