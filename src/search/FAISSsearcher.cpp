#include "search/FAISSsearcher.hpp"
#include "search/embedings.hpp"
#include "search/spellchecker.hpp"
#include "search/tokenizer.hpp"
#include "document/document.hpp"
#include <faiss/Index.h>
#include <faiss/index_io.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

struct DocumentInfo { //документ + его словарь, как в Searcher
    Document document;
    std::unordered_map<std::string, std::size_t> frequencies;
    std::size_t tokenCount;
};

struct FAISSSearcher::Impl {
    std::unique_ptr<faiss::Index> index;
    std::unordered_map<faiss::idx_t, DocumentInfo> documents; //faiss возвращает id
    std::vector<faiss::idx_t> order; //unordered_map порядок не хранит, а для dump он нужен
    std::unordered_map<std::string, int> vocabulary;
    std::unique_ptr<Spellchecker> spellchecker;
};

static std::unique_ptr<faiss::Index> LoadIndex(const std::filesystem::path& path) {
    std::unique_ptr<faiss::Index> index;
    try { //также свое исключение
        index.reset(faiss::read_index(path.string().c_str()));
    } catch (const std::exception&) {
        throw std::runtime_error("Не удалось загрузить индекс FAISS: " + path.string());
    }
    if (index->d != 512) { //проверка длины
        throw std::runtime_error("Некорректная размерность индекса");
    }
    return index;
}

static void LoadDocuments(const std::filesystem::path& path, std::unordered_map<faiss::idx_t, DocumentInfo>& documents,
                          std::vector<faiss::idx_t>& order, std::unordered_map<std::string, int>& vocabulary) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Не удалось открыть файл: " + path.string());
    }
    try {
        const auto data = nlohmann::json::parse(input);
        if (!data.is_array()) {
            throw std::runtime_error("Ожидался JSON-массив документов");
        }
        std::unordered_map<std::string, std::shared_ptr<std::filesystem::path>> paths; 
        for (const auto& item : data) {
            auto id = item.at("id").get<faiss::idx_t>();
            auto file = item.at("file").get<std::string>();
            auto& source = paths[file];
            if (!source) {
                source = std::make_shared<std::filesystem::path>(file);
            }
            Document document(source, item.at("title").get<std::string>(), item.at("content").get<std::string>());
            const auto tokens = Tokenizer::tokenize(document.GetContent());
            DocumentInfo info{std::move(document), {}, tokens.size()};
            for (const auto& token : tokens) {
                ++info.frequencies[token];
            }
            const auto [it, inserted] = documents.emplace(id, std::move(info));
            if (!inserted) { //повторный id пропускаем
                continue;
            }
            order.push_back(id);
            for (const auto& [token, count] : it->second.frequencies) { //в словарь только принятые документы
                vocabulary[token] += static_cast<int>(count);
            }
        }
    } catch (const nlohmann::json::exception&) { //нет поля или не тот тип
        throw std::runtime_error("Ошибка разбора JSON-файла: " + path.string());
    }
}

FAISSSearcher::FAISSSearcher(const std::filesystem::path& directory) : impl_(std::make_unique<Impl>()) {
    impl_->index = LoadIndex(directory / "index.faiss");
    LoadDocuments(directory / "documents.json", impl_->documents, impl_->order, impl_->vocabulary);
    impl_->spellchecker = std::make_unique<Spellchecker>(impl_->vocabulary);
}

FAISSSearcher::~FAISSSearcher() = default;

void FAISSSearcher::Dump(const std::filesystem::path& path) const {
    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("Не удалось открыть файл для записи: " + path.string());
    }
    for (const auto id : impl_->order) {
        const auto& document = impl_->documents.at(id).document;
        output << "file: " << document.GetPath().string() << '\n';
        output << "content: " << document.GetContent() << "\n\n";
    }
    output.flush();
    if (!output) { //например, кончилось место на диске
        throw std::runtime_error("Ошибка записи файла: " + path.string());
    }
}

SearchResponse FAISSSearcher::search(std::string_view query, std::size_t top) const {
    SearchResponse response;
    const auto queryTokens = impl_->spellchecker->prepareQuery(query, impl_->vocabulary, response.spellingMessages);
    if (queryTokens.empty() || impl_->index->ntotal == 0) {
        return response;
    }

    const auto embedding = Embedding::make_embeddings(queryTokens);
    const auto total = static_cast<std::size_t>(impl_->index->ntotal);
    const auto k = (top == 0) ? total : std::min(top, total); //top = 0 значит выдать все
    std::vector<float> similarities(k);
    std::vector<faiss::idx_t> ids(k);
    impl_->index->search(1, embedding.data(), k, similarities.data(), ids.data()); //1 - один запрос

    for (std::size_t i = 0; i < k; ++i) {
        if (ids[i] == -1) { //faiss так помечает пустые места, если нашел меньше k
            continue;
        }
        const auto it = impl_->documents.find(ids[i]);
        if (it == impl_->documents.end()) {
            throw std::runtime_error("Не найден документ с ID " + std::to_string(ids[i]));
        }
        const auto& info = it->second;
        SearchResult result{&info.document, {}, 0, info.tokenCount, similarities[i]};
        for (const auto& token : queryTokens) {
            std::size_t count = 0;
            const auto word = info.frequencies.find(token);
            if (word != info.frequencies.end()) {
                count = word->second;
            }
            result.matches.emplace_back(token, count);
            result.score += count;
        }
        response.results.push_back(std::move(result));
    }
    return response;
}
