#include "search/searcher.hpp"

#include <algorithm>
#include <unordered_map>
#include <unordered_set>

#include "search/spellchecker.hpp"
#include "search/tokenizer.hpp"

namespace {

struct DocumentStatistics { //для хранения словарей документов
    const Document* document;
    std::unordered_map<std::string, std::size_t> frequencies;
    std::size_t tokenCount;
};

}

struct Searcher::Impl {
    std::vector<DocumentStatistics> documentStats;
    std::unordered_map<std::string, int> vocabulary; //для спеллчекера
    std::unique_ptr<Spellchecker> spellchecker;

    explicit Impl(const std::vector<std::unique_ptr<Document>>& readstream) {
        documentStats.reserve(readstream.size());

        for (const auto& document : readstream) {
            const auto tokens = Tokenizer::tokenize(document->GetContent());
            DocumentStatistics stats{document.get(), {}, tokens.size()};

            for (const auto& token : tokens) {
                ++stats.frequencies[token];
                ++vocabulary[token];
            }

            documentStats.push_back(std::move(stats));
        }

        spellchecker = std::make_unique<Spellchecker>(vocabulary);
    }

    SearchResponse search(std::string_view query, std::size_t top) const {
        SearchResponse response;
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
                corrected = spellchecker->remove_mistakes(token);

                if (corrected.empty()) {
                    response.spellingMessages.push_back("excluded: " + token);
                    continue;
                }

                response.spellingMessages.push_back("corrected: " + token + " -> " + corrected);
            }

            if (seen.insert(corrected).second) {
                queryTokens.push_back(std::move(corrected));
            }
        }

        auto& results = response.results;
        for (const auto& stats : documentStats) {
            SearchResult result{stats.document, {}, 0, stats.tokenCount};

            for (const auto& token : queryTokens) {
                std::size_t count = 0;
                const auto it = stats.frequencies.find(token);

                if (it != stats.frequencies.end()) {
                    count = it->second;
                }

                result.matches.emplace_back(token, count);
                result.score += count;
            }

            if (result.score > 0) {
                results.push_back(std::move(result));
            }
        }

        std::stable_sort( //сортировка с учетом уже имеющегося порядка
            results.begin(),
            results.end(),
            [](const SearchResult& left, const SearchResult& right) {
                return left.score > right.score;
            }
        );

        if (top > 0 && results.size() > top) {
            results.resize(top);
        }

        return response;
    }
};

Searcher::Searcher(const std::vector<std::unique_ptr<Document>>& readstream)
    : impl_(std::make_unique<Impl>(readstream)) {}

Searcher::~Searcher() = default;

SearchResponse Searcher::search(std::string_view query, std::size_t top) const {
    return impl_->search(query, top);
}