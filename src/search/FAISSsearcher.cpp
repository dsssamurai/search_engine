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

struct FAISSSearcher::Impl {
    struct DocumentStatistics { //как в Searcher, но документ храним сами: его нет в readstream
        Document document;
        std::unordered_map<std::string, std::size_t> frequencies;
        std::size_t tokenCount;
    };

    std::unique_ptr<faiss::Index> index;
    std::unordered_map<faiss::idx_t, DocumentStatistics> documentStats; //faiss возвращает id, по нему и ищем
    std::vector<faiss::idx_t> order; //unordered_map порядок не хранит, а для dump он нужен
    std::unordered_map<std::string, int> vocabulary; //для спеллчекера
    std::unique_ptr<Spellchecker> spellchecker;

    explicit Impl(const std::filesystem::path& directory) {
        LoadIndex(directory / "index.faiss");
        LoadDocuments(directory / "documents.json");
        spellchecker = std::make_unique<Spellchecker>(vocabulary);
    }

    void LoadIndex(const std::filesystem::path& path) {
        try { //read_index кидает свое исключение, переделываю в понятное
            index.reset(faiss::read_index(path.string().c_str()));
        } catch (const std::exception&) {
            throw std::runtime_error("Не удалось загрузить индекс FAISS: " + path.string());
        }
        if (index->d != 512) { //у Embedding размер 512, с другим индексом поиск не имеет смысла
            throw std::runtime_error("Некорректная размерность индекса");
        }
    }

    void LoadDocuments(const std::filesystem::path& path) {
        std::ifstream input(path);
        if (!input) {
            throw std::runtime_error("Не удалось открыть файл: " + path.string());
        }
        try {
            const auto data = nlohmann::json::parse(input);
            if (!data.is_array()) {
                throw std::runtime_error("Ожидался JSON-массив документов");
            }
            std::unordered_map<std::string, std::shared_ptr<std::filesystem::path>> paths; //один путь на файл, а не на каждый документ
            for (const auto& item : data) {
                auto id = item.at("id").get<faiss::idx_t>();
                auto file = item.at("file").get<std::string>();
                auto& source = paths[file];
                if (!source) {
                    source = std::make_shared<std::filesystem::path>(file);
                }
                Document document(source, item.at("title").get<std::string>(), item.at("content").get<std::string>());
                const auto tokens = Tokenizer::tokenize(document.GetContent());
                DocumentStatistics stats{std::move(document), {}, tokens.size()};
                for (const auto& token : tokens) {
                    ++stats.frequencies[token];
                    ++vocabulary[token];
                }
                if (documentStats.emplace(id, std::move(stats)).second) { //повторный id пропускаем
                    order.push_back(id);
                }
            }
        } catch (const nlohmann::json::exception&) { //нет поля или не тот тип
            throw std::runtime_error("Ошибка разбора JSON-файла: " + path.string());
        }
    }

    void Dump(const std::filesystem::path& path) const {
        std::ofstream output(path);
        if (!output) {
            throw std::runtime_error("Не удалось открыть файл для записи: " + path.string());
        }
        for (const auto id : order) {
            const auto& document = documentStats.at(id).document;
            output << "file: " << document.GetPath().string() << '\n';
            output << "content: " << document.GetContent() << "\n\n";
        }
        output.flush();
        if (!output) { //например, кончилось место на диске
            throw std::runtime_error("Ошибка записи файла: " + path.string());
        }
    }

    SearchResponse search(std::string_view query, std::size_t top) const {
        SearchResponse response;
        const auto queryTokens = spellchecker->prepareQuery(query, vocabulary, response.spellingMessages);
        if (queryTokens.empty() || index->ntotal == 0) {
            return response;
        }

        const auto embedding = Embedding::make_embeddings(queryTokens);
        const auto total = static_cast<std::size_t>(index->ntotal);
        const auto k = (top == 0) ? total : std::min(top, total); //top = 0 значит выдать все
        std::vector<float> similarities(k);
        std::vector<faiss::idx_t> ids(k);
        index->search(1, embedding.data(), k, similarities.data(), ids.data()); //1 - один запрос

        for (std::size_t i = 0; i < k; ++i) {
            if (ids[i] == -1) { //faiss так помечает пустые места, если нашел меньше k
                continue;
            }
            const auto it = documentStats.find(ids[i]);
            if (it == documentStats.end()) {
                throw std::runtime_error("Не найден документ с ID " + std::to_string(ids[i]));
            }
            const auto& stats = it->second;
            SearchResult result{&stats.document, {}, 0, stats.tokenCount, similarities[i]};
            for (const auto& token : queryTokens) {
                std::size_t count = 0;
                const auto word = stats.frequencies.find(token);
                if (word != stats.frequencies.end()) {
                    count = word->second;
                }
                result.matches.emplace_back(token, count);
                result.score += count;
            }
            response.results.push_back(std::move(result));
        }
        return response;
    }
};

FAISSSearcher::FAISSSearcher(const std::filesystem::path& directory)
    : impl_(std::make_unique<Impl>(directory)) {}

FAISSSearcher::~FAISSSearcher() = default;

void FAISSSearcher::Dump(const std::filesystem::path& output) const {
    impl_->Dump(output);
}

SearchResponse FAISSSearcher::search(std::string_view query, std::size_t top) const {
    return impl_->search(query, top);
}
