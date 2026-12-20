#pragma once
#include "document/FileReader.hpp"
class CSVReader : public Reader {
public:
    std::vector<std::unique_ptr<Document>>& read(std::filesystem::path path, std::vector<std::unique_ptr<Document>>& readstream) override;
};
