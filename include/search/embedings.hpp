#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
class Embedding{
    public:
    static std::array<float, 512> make_embeddings(const std::vector<std::string>& tokens);
    private:
    static std::uint64_t Hash(std::string_view feature);

    static void AddFeature(
        std::array<float, 512>& embedding,
        std::string_view feature
    );

    static void Normalize(
        std::array<float, 512>& embedding
    );
};