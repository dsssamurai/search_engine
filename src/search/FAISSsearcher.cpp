#include "search/FAISSsearcher.hpp"

#include <faiss/Index.h>
#include <faiss/index_io.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

#include "document/document.hpp"
#include "search/embedings.hpp"
#include "search/spellchecker.hpp"
#include "search/tokenizer.hpp"

namespace fs = std::filesystem;

struct FAISSSearcher::Impl {
    struct DocumentStatistics {
        Document document;
        std::unordered_map<std::string, std::size_t> frequencies;
        std::size_t tokenCount;
    };

    std::unique_ptr<faiss::Index> index;
    std::unordered_map<faiss::idx_t, DocumentStatistics> documentStats;
    std::vector<faiss::idx_t> order; // порядок документов в documents.json
    std::unordered_map<std::string, int> vocabulary;
    std::unique_ptr<Spellchecker> spellchecker;

    explicit Impl(const fs::path& directory) {
        LoadIndex(directory / "index.faiss");
        LoadDocuments(directory / "documents.json");

        spellchecker = std::make_unique<Spellchecker>(vocabulary);
    }

    void LoadIndex(const fs::path& path) {
        try {
            index.reset(faiss::read_index(path.string().c_str()));
        }
        catch (const std::exception&) {
            throw std::runtime_error(
                "Не удалось загрузить индекс FAISS: " + path.string()
            );
        }

        if (index->d != 512) {
            throw std::runtime_error(
                "Некорректная размерность индекса"
            );
        }
    }

    void LoadDocuments(const fs::path& path) {
        std::ifstream input(path);

        if (!input) {
            throw std::runtime_error(
                "Не удалось открыть файл: " + path.string()
            );
        }

        try {
            const auto data = nlohmann::json::parse(input);

            if (!data.is_array()) {
                throw std::runtime_error(
                    "Ожидался JSON-массив документов"
                );
            }

            std::unordered_map<
                std::string, std::shared_ptr<fs::path>
            > paths;

            for (const auto& item : data) {
                auto id = item.at("id").get<faiss::idx_t>();
                auto file = item.at("file").get<std::string>();
                auto title = item.at("title").get<std::string>();
                auto content = item.at("content").get<std::string>();

                auto& source = paths[file];

                if (!source) {
                    source = std::make_shared<fs::path>(file);
                }

                Document document(
                    source, std::move(title), std::move(content)
                );

                const auto tokens =
                    Tokenizer::tokenize(document.GetContent());

                DocumentStatistics stats{
                    std::move(document), {}, tokens.size()
                };

                for (const auto& token : tokens) {
                    ++stats.frequencies[token];
                    ++vocabulary[token];
                }

                if (documentStats.emplace(id, std::move(stats)).second) {
                    order.push_back(id);
                }
            }
        }
        catch (const nlohmann::json::exception&) {
            throw std::runtime_error(
                "Ошибка разбора JSON-файла: " + path.string()
            );
        }
    }

    void Dump(const fs::path& path) const {
        std::ofstream output(path);

        if (!output) {
            throw std::runtime_error(
                "Не удалось открыть файл для записи: " + path.string()
            );
        }

        for (const auto id : order) {
            const auto& document = documentStats.at(id).document;
            output << "file: " << document.GetPath().string() << '\n'
                   << "content: " << document.GetContent() << "\n\n";
        }

        output.flush();

        if (!output) {
            throw std::runtime_error("Ошибка записи файла: " + path.string());
        }
    }

    SearchResponse search(std::string_view query, std::size_t top) const {
        SearchResponse response;
        const auto queryTokens = spellchecker->prepareQuery(
            query, vocabulary, response.spellingMessages
        );

        if (queryTokens.empty() || index->ntotal == 0) {
            return response;
        }

        const auto embedding = Embedding::make_embeddings(queryTokens);
        const auto count = static_cast<std::size_t>(index->ntotal);
        const auto k = top == 0 ? count : std::min(top, count);

        std::vector<float> similarities(k);
        std::vector<faiss::idx_t> ids(k);
        index->search(1, embedding.data(), k, similarities.data(), ids.data());

        for (std::size_t i = 0; i < k; ++i) {
            if (ids[i] == -1) {
                continue;
            }

            const auto it = documentStats.find(ids[i]);
            if (it == documentStats.end()) {
                throw std::runtime_error("Не найден документ с ID " + std::to_string(ids[i]));
            }

            const auto& stats = it->second;
            SearchResult result{&stats.document, {}, 0, stats.tokenCount, similarities[i]};
            for (const auto& token : queryTokens) {
                const auto word = stats.frequencies.find(token);
                std::size_t frequency = 0;
                if (word != stats.frequencies.end()) {
                    frequency = word->second;
                }
                result.matches.emplace_back(token, frequency);
                result.score += frequency;
            }
            response.results.push_back(std::move(result));
        }
        return response;
    }
};

FAISSSearcher::FAISSSearcher(const fs::path& directory)
    : impl_(std::make_unique<Impl>(directory)) {}

FAISSSearcher::~FAISSSearcher() = default;

void FAISSSearcher::Dump(const fs::path& output) const {
    impl_->Dump(output);
}

SearchResponse FAISSSearcher::search(std::string_view query, std::size_t top) const {
    return impl_->search(query, top);
}
