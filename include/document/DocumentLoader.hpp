#pragma once
#include "FileReader.hpp"
#include <unordered_map>
class DocumentLoader{
    private:
    std::unordered_map<std::string, Reader*> preparedDictionary;
    public:
    explicit DocumentLoader(std::unordered_map<std::string, Reader*> dictionary);
    const std::unordered_map<std::string, Reader*>& GetPreparedDictionary() const;
    std::vector<std::unique_ptr<Document>> LoadDocuments(const std::vector<std::filesystem::path>& paths);
};
