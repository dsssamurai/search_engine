#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include <cmath>

#include "search/embedings.hpp"

std::uint64_t Embedding::Hash(std::string_view feature) {
    std::uint64_t hash = 0xcbf29ce484222325ULL;

    for (unsigned char elem : feature) {
        hash ^= elem;
        hash *= 1099511628211ULL;
    }

    return hash;
}

void Embedding::AddFeature(
    std::array<float, 512>& embedding,
    std::string_view feature
) {
    auto hashed = Hash(feature);
    std::size_t index = hashed % 512;

    if (hashed >> 63) {
        embedding[index] -= 1;
    } else {
        embedding[index] += 1;
    }
}

void Embedding::Normalize(std::array<float, 512>& embedding) {
    double size = 0;

    for (int i = 0; i < 512; ++i) {
        size += embedding[i] * embedding[i];
    }

    size = std::sqrt(size);

    if (size == 0) {
        return;
    }

    for (int i = 0; i < 512; ++i) {
        embedding[i] /= size;
    }
}

std::array<float, 512> Embedding::make_embeddings(
    const std::vector<std::string>& tokens
) {
    std::array<float, 512> embedding{};

    for (const auto& token : tokens) {
        if (token.empty()) {
            continue;
        }

        AddFeature(embedding, "w:" + token);

        std::string with_cages = '<' + token + '>';
        std::string_view view = with_cages;

        for (std::size_t i = 0; i + 3 <= view.size(); ++i) {
            std::string_view window = view.substr(i, 3);

            AddFeature(embedding, "g:" + std::string(window));
        }
    }

    Normalize(embedding);

    return embedding;
}