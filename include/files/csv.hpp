#include "FileReader.hpp"
class CSVReader : Reader{
    std::vector<Document*>& read(std::filesystem::path path, std::vector<Document*>& readstream) override;
};