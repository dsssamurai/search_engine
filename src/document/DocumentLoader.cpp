#include "DocumentLoader.hpp"
explicit DocumentLoader::DocumentLoader(std::unordered_map<std::string, Reader*> dictionary) : preparedDictionary(dictionary){};
const std::unordered_map<std::string, Reader*>& DocumentLoader::GetPreparedDictionary() const{
    return preparedDictionary;
}
void DocumentLoader::LoadDocuments(std::vector<std::filesystem::path>& pathes){
    std::size_t n = pathes.size();
    std::vector<Document*> DocumentVector;
    for (int i = 0; i < n; ++i){
        auto current_path = pathes[i];
        if(preparedDictionary.find(current_path.extension()) != preparedDictionary.end()){
            preparedDictionary[current_path.extension()]->read(current_path, DocumentVector);
        }
        else{
            throw std::runtime_error("Unknown type of file");
        }
    };

}