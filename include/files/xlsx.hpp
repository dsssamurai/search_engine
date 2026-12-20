#include "FileReader.hpp"
class XLSXReader : Reader{
    std::vector<Document*>& read(std::filesystem::path path, std::vector<Document*>& readstream) override;
};