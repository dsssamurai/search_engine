#include "document/DocumentLoader.hpp"

#include <stdexcept>
#include <utility>

DocumentLoader::DocumentLoader(std::unordered_map<std::string, Reader*> dictionary)
    : preparedDictionary(std::move(dictionary)) {}

const std::unordered_map<std::string, Reader*>& DocumentLoader::GetPreparedDictionary() const {
    return preparedDictionary;
}

std::vector<std::unique_ptr<Document>> DocumentLoader::LoadDocuments(
    const std::vector<std::filesystem::path>& paths
) {
    std::vector<std::unique_ptr<Document>> documents;
    for (const auto& path : paths) {
        const auto reader = preparedDictionary.find(path.extension().string());
        if (reader == preparedDictionary.end() || !reader->second) {
            throw std::runtime_error("Неизвестный тип файла: " + path.string());
        }
        if (!std::filesystem::is_regular_file(path)) {
            throw std::runtime_error("Обычный файл не найден: " + path.string());
        }
        reader->second->read(path, documents);
    }
    return documents;
}
