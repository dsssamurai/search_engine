#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "document/document.hpp"

struct SearchResult { //для передачи уже после поиска, ранжирования
    const Document* document;
    std::vector<std::pair<std::string, std::size_t>> matches;
    std::size_t score;
    std::size_t tokenCount;
    std::optional<float> similarity = std::nullopt;
};
struct SearchResponse {
    std::vector<SearchResult> results; //надо возвращать еще сообщение об изменениях
    std::vector<std::string> spellingMessages;
};
class Searcher {
public:
    explicit Searcher(
        const std::vector<std::unique_ptr<Document>>& readstream
    );

    ~Searcher();

    SearchResponse search(
        std::string_view query,
        std::size_t top = 0
    ) const;

private:
    struct Impl;

    std::unique_ptr<Impl> impl_;
};