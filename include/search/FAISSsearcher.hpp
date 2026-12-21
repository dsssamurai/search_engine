#pragma once

#include <filesystem>
#include <memory>

#include "search/searcher.hpp"

class FAISSSearcher {
public:
    explicit FAISSSearcher(const std::filesystem::path& directory);

    ~FAISSSearcher();

    SearchResponse search(
        std::string_view query,
        std::size_t top = 0
    ) const;

private:
    struct Impl;

    std::unique_ptr<Impl> impl_;
};
