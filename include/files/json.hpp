#include "FileReader.hpp"
class JSONReader : Reader{
    std::vector<Document*>& read(std::filesystem::path path, std::vector<Document*>& readstream) override;
};